#include "PatchSlots.h"

#include "ParameterIds.h"

#include <bit>
#include <cmath>
#include <optional>

namespace gp2
{
namespace
{
constexpr auto patchSlot = "slot";
constexpr auto slotIndex = "index";
constexpr auto slotActive = "active";
constexpr auto slotSource = "source";
constexpr auto slotDestination = "destination";
constexpr auto slotAmount = "amount";
constexpr auto slotMode = "mode";

const char* modeToString(PatchConnectionMode mode) noexcept
{
    return mode == PatchConnectionMode::replaceNormal ? "replace" : "add";
}

bool readMode(const juce::var& value, PatchConnectionMode& mode) noexcept
{
    const auto text = value.toString();

    if (text == "add")
    {
        mode = PatchConnectionMode::additive;
        return true;
    }

    if (text == "replace")
    {
        mode = PatchConnectionMode::replaceNormal;
        return true;
    }

    return false;
}

bool isInputModeCompatible(const PatchSlot& slot) noexcept
{
    const auto* destination = findPatchPort(slot.destination);

    if (destination == nullptr)
        return false;

    if (slot.mode == PatchConnectionMode::additive)
        return destination->inputMode != PatchInputMode::replaceNormal;

    return destination->inputMode != PatchInputMode::additiveOnly;
}

std::optional<PatchNode> getSourceNode(PatchPortId port) noexcept
{
    switch (port)
    {
        case PatchPortId::oscillator2Audio: return PatchNode::oscillator2;
        case PatchPortId::filterEnvelope: return PatchNode::filterEnvelope;
        case PatchPortId::amplifierEnvelope: return PatchNode::amplifierEnvelope;
        case PatchPortId::auxiliaryEnvelope: return PatchNode::auxiliaryEnvelope;
        case PatchPortId::voiceLfo: return PatchNode::voiceLfo;
        case PatchPortId::globalLfo: return PatchNode::globalLfo;
        case PatchPortId::notePitch:
        case PatchPortId::velocity:
        case PatchPortId::modWheel:
        case PatchPortId::noteGate: return PatchNode::performance;
        default: return std::nullopt;
    }
}

std::optional<PatchNode> getDestinationNode(PatchPortId port) noexcept
{
    switch (port)
    {
        case PatchPortId::oscillator1Pitch:
        case PatchPortId::oscillator1PulseWidth:
        case PatchPortId::oscillator1Shape: return PatchNode::oscillator1;
        case PatchPortId::oscillator2Pitch:
        case PatchPortId::oscillator2SyncGate: return PatchNode::oscillator2;
        case PatchPortId::filterCutoff:
        case PatchPortId::highPassCutoff:
        case PatchPortId::filterResonance: return PatchNode::filter;
        case PatchPortId::amplifierLevel:
        case PatchPortId::voicePan: return PatchNode::amplifier;
        case PatchPortId::chorusMix:
        case PatchPortId::chorusRate:
        case PatchPortId::chorusDepth:
        case PatchPortId::delayMix:
        case PatchPortId::delayTime:
        case PatchPortId::delayFeedback:
        case PatchPortId::delayTone:
        case PatchPortId::reverbMix:
        case PatchPortId::reverbTime:
        case PatchPortId::reverbTone:
        case PatchPortId::outputDrive: return PatchNode::effects;
        default: return std::nullopt;
    }
}

std::uint64_t packSnapshot(PatchRouteSnapshot snapshot) noexcept
{
    const auto additive = std::bit_cast<std::uint32_t>(snapshot.filterEnvelopeCutoffAdditiveAmount);
    const auto replacement = std::bit_cast<std::uint32_t>(snapshot.filterEnvelopeCutoffReplaceAmount);
    return static_cast<std::uint64_t>(additive) | (static_cast<std::uint64_t>(replacement) << 32u);
}

PatchRouteSnapshot unpackSnapshot(std::uint64_t packedSnapshot) noexcept
{
    PatchRouteSnapshot snapshot;
    snapshot.filterEnvelopeCutoffAdditiveAmount = std::bit_cast<float>(
        static_cast<std::uint32_t>(packedSnapshot));
    snapshot.filterEnvelopeCutoffReplaceAmount = std::bit_cast<float>(
        static_cast<std::uint32_t>(packedSnapshot >> 32u));
    return snapshot;
}

std::uint32_t packSlotConfiguration(const PatchSlot& slot) noexcept
{
    constexpr auto sourceShift = 1u;
    constexpr auto destinationShift = 6u;
    constexpr auto modeShift = 11u;
    return (slot.active ? 1u : 0u)
           | (static_cast<std::uint32_t>(slot.source) << sourceShift)
           | (static_cast<std::uint32_t>(slot.destination) << destinationShift)
           | (static_cast<std::uint32_t>(slot.mode) << modeShift);
}

PatchSlot unpackSlotConfiguration(std::uint32_t packedSlot) noexcept
{
    constexpr auto portMask = 0x1fu;
    constexpr auto sourceShift = 1u;
    constexpr auto destinationShift = 6u;
    constexpr auto modeShift = 11u;
    PatchSlot slot;
    slot.active = (packedSlot & 1u) != 0;
    slot.source = static_cast<PatchPortId>((packedSlot >> sourceShift) & portMask);
    slot.destination = static_cast<PatchPortId>((packedSlot >> destinationShift) & portMask);
    slot.mode = static_cast<PatchConnectionMode>((packedSlot >> modeShift) & 1u);
    return slot;
}
} // namespace

bool hasPatchDependencyCycle(std::span<const PatchDependencyEdge> edges) noexcept
{
    constexpr auto nodeCount = static_cast<size_t>(PatchNode::count);
    std::array<std::array<bool, nodeCount>, nodeCount> adjacency {};

    for (const auto edge : edges)
    {
        const auto source = static_cast<size_t>(edge.source);
        const auto destination = static_cast<size_t>(edge.destination);

        if (source >= nodeCount || destination >= nodeCount)
            return true;

        adjacency[source][destination] = true;
    }

    std::array<bool, nodeCount> visiting {};
    std::array<bool, nodeCount> visited {};
    const auto visitsCycle = [&adjacency, &visiting, &visited](auto&& self, size_t node) noexcept -> bool
    {
        if (visiting[node])
            return true;

        if (visited[node])
            return false;

        visiting[node] = true;

        for (size_t destination = 0; destination < nodeCount; ++destination)
            if (adjacency[node][destination] && self(self, destination))
                return true;

        visiting[node] = false;
        visited[node] = true;
        return false;
    };

    for (size_t node = 0; node < nodeCount; ++node)
        if (visitsCycle(visitsCycle, node))
            return true;

    return false;
}

std::span<const PatchSlot, PatchSlotBank::maximumSlots> PatchSlotBank::getSlots() const noexcept
{
    return slots;
}

bool PatchSlotBank::setSlot(int index, const PatchSlot& slot) noexcept
{
    if (index < 0 || index >= maximumSlots)
        return false;

    auto proposedSlots = slots;
    proposedSlots[static_cast<size_t>(index)] = slot;

    if (validateSlotSet(proposedSlots) != PatchSlotValidation::valid)
        return false;

    slots = proposedSlots;
    return true;
}

bool PatchSlotBank::setSlotAmount(int index, float amount) noexcept
{
    if (index < 0 || index >= maximumSlots || ! std::isfinite(amount)
        || amount < -1.0f || amount > 1.0f)
        return false;

    slots[static_cast<size_t>(index)].amount = amount;
    return true;
}

bool PatchSlotBank::restore(const juce::ValueTree& state) noexcept
{
    if (! state.isValid() || ! state.hasType(parameter::patchSlots))
        return false;

    std::array<PatchSlot, maximumSlots> restoredSlots {};
    std::array<bool, maximumSlots> foundSlots {};

    if (state.getNumChildren() != maximumSlots)
        return false;

    for (const auto child : state)
    {
        if (! child.hasType(patchSlot) || ! child.hasProperty(slotIndex)
            || ! child.hasProperty(slotActive) || ! child.hasProperty(slotSource)
            || ! child.hasProperty(slotDestination) || ! child.hasProperty(slotAmount)
            || ! child.hasProperty(slotMode))
            return false;

        const auto index = static_cast<int>(child.getProperty(slotIndex));

        if (index < 0 || index >= maximumSlots || foundSlots[static_cast<size_t>(index)])
            return false;

        PatchSlot slot;
        slot.active = static_cast<bool>(child.getProperty(slotActive));
        const auto* source = findPatchPort(child.getProperty(slotSource).toString().toStdString());
        const auto* destination = findPatchPort(child.getProperty(slotDestination).toString().toStdString());

        if (source == nullptr || destination == nullptr)
            return false;

        slot.source = source->id;
        slot.destination = destination->id;
        slot.amount = static_cast<float>(child.getProperty(slotAmount));

        if (! readMode(child.getProperty(slotMode), slot.mode) || ! isValid(slot))
            return false;

        restoredSlots[static_cast<size_t>(index)] = slot;
        foundSlots[static_cast<size_t>(index)] = true;
    }

    for (const auto found : foundSlots)
        if (! found)
            return false;

    if (validateSlotSet(restoredSlots) != PatchSlotValidation::valid)
        return false;

    slots = restoredSlots;
    return true;
}

juce::ValueTree PatchSlotBank::createState() const
{
    juce::ValueTree state(parameter::patchSlots);

    for (int index = 0; index < maximumSlots; ++index)
    {
        const auto& slot = slots[static_cast<size_t>(index)];
        const auto* source = findPatchPort(slot.source);
        const auto* destination = findPatchPort(slot.destination);
        jassert(source != nullptr && destination != nullptr);

        juce::ValueTree child(patchSlot);
        child.setProperty(slotIndex, index, nullptr);
        child.setProperty(slotActive, slot.active, nullptr);
        child.setProperty(slotSource,
                          juce::String(source->stableId.data(), source->stableId.size()),
                          nullptr);
        child.setProperty(slotDestination,
                          juce::String(destination->stableId.data(), destination->stableId.size()),
                          nullptr);
        child.setProperty(slotAmount, slot.amount, nullptr);
        child.setProperty(slotMode, modeToString(slot.mode), nullptr);
        state.addChild(child, -1, nullptr);
    }

    return state;
}

bool PatchSlotBank::isValid(const PatchSlot& slot) noexcept
{
    if (! std::isfinite(slot.amount) || slot.amount < -1.0f || slot.amount > 1.0f)
        return false;

    if (! slot.active)
        return true;

    return validatePatchConnection(slot.source, slot.destination) == PatchConnectionValidity::valid
        && isInputModeCompatible(slot);
}

PatchSlotValidation PatchSlotBank::validateSlotSet(
    std::span<const PatchSlot, maximumSlots> slots) noexcept
{
    std::array<PatchDependencyEdge, maximumSlots> edges {};
    auto edgeCount = size_t {};

    for (const auto& slot : slots)
    {
        if (! isValid(slot))
            return PatchSlotValidation::invalidSlot;

        if (! slot.active)
            continue;

        const auto source = getSourceNode(slot.source);
        const auto destination = getDestinationNode(slot.destination);

        if (! source.has_value() || ! destination.has_value())
            return PatchSlotValidation::invalidSlot;

        edges[edgeCount++] = { *source, *destination };
    }

    return hasPatchDependencyCycle({ edges.data(), edgeCount })
        ? PatchSlotValidation::cycleDetected
        : PatchSlotValidation::valid;
}

PatchRouteSnapshot compilePatchRouteSnapshot(
    std::span<const PatchSlot, PatchSlotBank::maximumSlots> slots) noexcept
{
    PatchRouteSnapshot snapshot;

    for (const auto& slot : slots)
    {
        if (! slot.active || slot.source != PatchPortId::filterEnvelope
            || slot.destination != PatchPortId::filterCutoff)
            continue;

        if (slot.mode == PatchConnectionMode::additive)
            snapshot.filterEnvelopeCutoffAdditiveAmount += slot.amount;
        else
        {
            if (! std::isfinite(snapshot.filterEnvelopeCutoffReplaceAmount))
                snapshot.filterEnvelopeCutoffReplaceAmount = 0.0f;

            snapshot.filterEnvelopeCutoffReplaceAmount += slot.amount;
        }
    }

    return snapshot;
}

float compileModWheelCutoffAmount(
    std::span<const PatchSlot, PatchSlotBank::maximumSlots> slots) noexcept
{
    auto amount = 0.0f;

    for (const auto& slot : slots)
        if (slot.active && slot.source == PatchPortId::modWheel
            && slot.destination == PatchPortId::filterCutoff)
            amount += slot.amount;

    return amount;
}

float compileVelocityAmpAmount(
    std::span<const PatchSlot, PatchSlotBank::maximumSlots> slots) noexcept
{
    auto amount = std::numeric_limits<float>::quiet_NaN();

    for (const auto& slot : slots)
        if (slot.active && slot.source == PatchPortId::velocity
            && slot.destination == PatchPortId::amplifierLevel)
        {
            if (! std::isfinite(amount))
                amount = 0.0f;

            amount += slot.amount;
        }

    return amount;
}

float compileOscillator2AudioCutoffAmount(
    std::span<const PatchSlot, PatchSlotBank::maximumSlots> slots) noexcept
{
    auto amount = 0.0f;

    for (const auto& slot : slots)
        if (slot.active && slot.source == PatchPortId::oscillator2Audio
            && slot.destination == PatchPortId::filterCutoff)
            amount += slot.amount;

    return juce::jlimit(-1.0f, 1.0f, amount);
}

float compilePatchAmount(std::span<const PatchSlot, PatchSlotBank::maximumSlots> slots,
                         PatchPortId source,
                         PatchPortId destination) noexcept
{
    auto amount = 0.0f;

    for (const auto& slot : slots)
        if (slot.active && slot.source == source && slot.destination == destination)
            amount += slot.amount;

    return juce::jlimit(-1.0f, 1.0f, amount);
}

AtomicPatchRouteSnapshot::AtomicPatchRouteSnapshot() noexcept
{
    static_assert(std::atomic<std::uint64_t>::is_always_lock_free,
                  "Patch route snapshot must be lock-free on supported targets");
    publish({});
}

void AtomicPatchRouteSnapshot::publish(PatchRouteSnapshot snapshot) noexcept
{
    packedSnapshot.store(packSnapshot(snapshot), std::memory_order_release);
}

PatchRouteSnapshot AtomicPatchRouteSnapshot::load() const noexcept
{
    return unpackSnapshot(packedSnapshot.load(std::memory_order_acquire));
}

AtomicPatchSlotConfiguration::AtomicPatchSlotConfiguration() noexcept
{
    std::array<PatchSlot, PatchSlotBank::maximumSlots> emptySlots {};
    publish(emptySlots);
}

void AtomicPatchSlotConfiguration::publish(
    std::span<const PatchSlot, PatchSlotBank::maximumSlots> slots) noexcept
{
    for (size_t index = 0; index < slots.size(); ++index)
        packedSlots[index].store(packSlotConfiguration(slots[index]), std::memory_order_release);
}

std::array<PatchSlot, PatchSlotBank::maximumSlots> AtomicPatchSlotConfiguration::load() const noexcept
{
    std::array<PatchSlot, PatchSlotBank::maximumSlots> slots {};

    for (size_t index = 0; index < slots.size(); ++index)
        slots[index] = unpackSlotConfiguration(packedSlots[index].load(std::memory_order_acquire));

    return slots;
}
} // namespace gp2

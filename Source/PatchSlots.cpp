#include "PatchSlots.h"

#include "ParameterIds.h"

#include <bit>
#include <cmath>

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
} // namespace

std::span<const PatchSlot, PatchSlotBank::maximumSlots> PatchSlotBank::getSlots() const noexcept
{
    return slots;
}

bool PatchSlotBank::setSlot(int index, const PatchSlot& slot) noexcept
{
    if (index < 0 || index >= maximumSlots || ! isValid(slot))
        return false;

    slots[static_cast<size_t>(index)] = slot;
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
} // namespace gp2

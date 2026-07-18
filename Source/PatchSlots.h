#pragma once

#include "PatchPort.h"

#include <juce_data_structures/juce_data_structures.h>

#include <array>
#include <atomic>
#include <limits>
#include <span>

namespace gp2
{
enum class PatchConnectionMode : std::uint8_t
{
    additive,
    replaceNormal
};

struct PatchSlot
{
    bool active = false;
    PatchPortId source = PatchPortId::oscillator2Audio;
    PatchPortId destination = PatchPortId::oscillator1Pitch;
    float amount = 0.0f;
    PatchConnectionMode mode = PatchConnectionMode::additive;
};

enum class PatchNode : std::uint8_t
{
    oscillator1,
    oscillator2,
    filter,
    amplifier,
    filterEnvelope,
    amplifierEnvelope,
    auxiliaryEnvelope,
    voiceLfo,
    globalLfo,
    performance,
    effects,
    count
};

struct PatchDependencyEdge
{
    PatchNode source;
    PatchNode destination;
};

enum class PatchSlotValidation : std::uint8_t
{
    valid,
    invalidSlot,
    cycleDetected
};

bool hasPatchDependencyCycle(std::span<const PatchDependencyEdge> edges) noexcept;

class PatchSlotBank
{
public:
    static constexpr int maximumSlots = 16;

    std::span<const PatchSlot, maximumSlots> getSlots() const noexcept;
    bool setSlot(int index, const PatchSlot& slot) noexcept;
    bool setSlotAmount(int index, float amount) noexcept;
    bool restore(const juce::ValueTree& state) noexcept;
    juce::ValueTree createState() const;

    static bool isValid(const PatchSlot& slot) noexcept;
    static PatchSlotValidation validateSlotSet(
        std::span<const PatchSlot, maximumSlots> slots) noexcept;

private:
    std::array<PatchSlot, maximumSlots> slots {};
};

struct PatchRouteSnapshot
{
    float filterEnvelopeCutoffAdditiveAmount = 0.0f;
    float filterEnvelopeCutoffReplaceAmount = std::numeric_limits<float>::quiet_NaN();
};

PatchRouteSnapshot compilePatchRouteSnapshot(
    std::span<const PatchSlot, PatchSlotBank::maximumSlots> slots) noexcept;
float compileModWheelCutoffAmount(
    std::span<const PatchSlot, PatchSlotBank::maximumSlots> slots) noexcept;
float compileVelocityAmpAmount(
    std::span<const PatchSlot, PatchSlotBank::maximumSlots> slots) noexcept;
float compileOscillator2AudioCutoffAmount(
    std::span<const PatchSlot, PatchSlotBank::maximumSlots> slots) noexcept;
float compilePatchAmount(std::span<const PatchSlot, PatchSlotBank::maximumSlots> slots,
                         PatchPortId source,
                         PatchPortId destination) noexcept;

class AtomicPatchRouteSnapshot
{
public:
    AtomicPatchRouteSnapshot() noexcept;

    void publish(PatchRouteSnapshot snapshot) noexcept;
    PatchRouteSnapshot load() const noexcept;

private:
    std::atomic<std::uint64_t> packedSnapshot {};
};

class AtomicPatchSlotConfiguration
{
public:
    AtomicPatchSlotConfiguration() noexcept;

    void publish(std::span<const PatchSlot, PatchSlotBank::maximumSlots> slots) noexcept;
    std::array<PatchSlot, PatchSlotBank::maximumSlots> load() const noexcept;

private:
    std::array<std::atomic<std::uint32_t>, PatchSlotBank::maximumSlots> packedSlots {};
};
} // namespace gp2

#pragma once

#include "PatchPort.h"

#include <juce_data_structures/juce_data_structures.h>

#include <array>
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

class PatchSlotBank
{
public:
    static constexpr int maximumSlots = 16;

    std::span<const PatchSlot, maximumSlots> getSlots() const noexcept;
    bool setSlot(int index, const PatchSlot& slot) noexcept;
    bool restore(const juce::ValueTree& state) noexcept;
    juce::ValueTree createState() const;

    static bool isValid(const PatchSlot& slot) noexcept;

private:
    std::array<PatchSlot, maximumSlots> slots {};
};
} // namespace gp2

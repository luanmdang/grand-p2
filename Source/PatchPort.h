#pragma once

#include <cstddef>
#include <cstdint>
#include <span>
#include <string_view>

namespace gp2
{
enum class PatchPortId : std::uint8_t
{
    oscillator2Audio = 0,
    filterEnvelope = 1,
    amplifierEnvelope = 2,
    notePitch = 3,
    velocity = 4,
    modWheel = 5,
    noteGate = 6,
    oscillator1Pitch = 7,
    oscillator1PulseWidth = 8,
    oscillator2Pitch = 9,
    filterCutoff = 10,
    filterResonance = 11,
    amplifierLevel = 12,
    voicePan = 13,
    oscillator2SyncGate = 14,
    auxiliaryEnvelope = 15,
    voiceLfo = 16,
    globalLfo = 17,
    highPassCutoff = 18,
    oscillator1Shape = 19,
    chorusMix = 20,
    chorusRate = 21,
    chorusDepth = 22,
    delayMix = 23,
    delayTime = 24,
    delayFeedback = 25,
    delayTone = 26,
    reverbMix = 27,
    reverbTime = 28,
    reverbTone = 29,
    outputDrive = 30,
    count
};

constexpr std::size_t getPatchPortCount() noexcept
{
    return static_cast<std::size_t>(PatchPortId::count);
}

enum class PatchPortDirection : std::uint8_t
{
    source,
    destination
};

enum class PatchSignalDomain : std::uint8_t
{
    audioPerVoice,
    controlPerVoice,
    controlGlobal,
    gatePerVoice,
    gateGlobal
};

enum class PatchRate : std::uint8_t
{
    audio,
    fastControl,
    slowControl,
    event
};

enum class PatchInputMode : std::uint8_t
{
    notApplicable,
    additiveOnly,
    replaceNormal,
    addOrReplace
};

enum class PatchConnectionValidity : std::uint8_t
{
    valid,
    unknownPort,
    wrongDirection,
    domainMismatch,
    unsupportedRoute
};

struct PatchPortDescriptor
{
    PatchPortId id;
    std::string_view stableId;
    std::string_view displayName;
    PatchPortDirection direction;
    PatchSignalDomain domain;
    PatchRate rate;
    PatchInputMode inputMode;
};

std::span<const PatchPortDescriptor> getPatchPortDescriptors() noexcept;
const PatchPortDescriptor* findPatchPort(PatchPortId id) noexcept;
const PatchPortDescriptor* findPatchPort(std::string_view stableId) noexcept;
PatchConnectionValidity validatePatchConnection(PatchPortId source, PatchPortId destination) noexcept;
} // namespace gp2

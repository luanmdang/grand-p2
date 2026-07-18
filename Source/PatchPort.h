#pragma once

#include <cstdint>
#include <span>
#include <string_view>

namespace gp2
{
enum class PatchPortId : std::uint8_t
{
    oscillator2Audio,
    filterEnvelope,
    amplifierEnvelope,
    notePitch,
    velocity,
    modWheel,
    noteGate,
    oscillator1Pitch,
    oscillator1PulseWidth,
    oscillator2Pitch,
    filterCutoff,
    filterResonance,
    amplifierLevel,
    voicePan,
    oscillator2SyncGate
};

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

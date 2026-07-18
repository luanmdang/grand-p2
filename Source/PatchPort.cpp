#include "PatchPort.h"

#include <array>

namespace gp2
{
namespace
{
constexpr std::array patchPorts {
    PatchPortDescriptor { PatchPortId::oscillator2Audio, "source.oscillator2.audio", "Oscillator 2", PatchPortDirection::source, PatchSignalDomain::audioPerVoice, PatchRate::audio, PatchInputMode::notApplicable },
    PatchPortDescriptor { PatchPortId::filterEnvelope, "source.envelope.filter", "Filter Envelope", PatchPortDirection::source, PatchSignalDomain::controlPerVoice, PatchRate::fastControl, PatchInputMode::notApplicable },
    PatchPortDescriptor { PatchPortId::amplifierEnvelope, "source.envelope.amplifier", "Amplifier Envelope", PatchPortDirection::source, PatchSignalDomain::controlPerVoice, PatchRate::fastControl, PatchInputMode::notApplicable },
    PatchPortDescriptor { PatchPortId::notePitch, "source.performance.notePitch", "Note Pitch", PatchPortDirection::source, PatchSignalDomain::controlPerVoice, PatchRate::fastControl, PatchInputMode::notApplicable },
    PatchPortDescriptor { PatchPortId::velocity, "source.performance.velocity", "Velocity", PatchPortDirection::source, PatchSignalDomain::controlPerVoice, PatchRate::fastControl, PatchInputMode::notApplicable },
    PatchPortDescriptor { PatchPortId::modWheel, "source.performance.modWheel", "Mod Wheel", PatchPortDirection::source, PatchSignalDomain::controlGlobal, PatchRate::slowControl, PatchInputMode::notApplicable },
    PatchPortDescriptor { PatchPortId::noteGate, "source.performance.noteGate", "Note Gate", PatchPortDirection::source, PatchSignalDomain::gatePerVoice, PatchRate::event, PatchInputMode::notApplicable },
    PatchPortDescriptor { PatchPortId::oscillator1Pitch, "destination.oscillator1.pitch", "Oscillator 1 Pitch", PatchPortDirection::destination, PatchSignalDomain::controlPerVoice, PatchRate::fastControl, PatchInputMode::addOrReplace },
    PatchPortDescriptor { PatchPortId::oscillator1PulseWidth, "destination.oscillator1.pulseWidth", "Oscillator 1 Pulse Width", PatchPortDirection::destination, PatchSignalDomain::controlPerVoice, PatchRate::fastControl, PatchInputMode::additiveOnly },
    PatchPortDescriptor { PatchPortId::oscillator2Pitch, "destination.oscillator2.pitch", "Oscillator 2 Pitch", PatchPortDirection::destination, PatchSignalDomain::controlPerVoice, PatchRate::fastControl, PatchInputMode::addOrReplace },
    PatchPortDescriptor { PatchPortId::filterCutoff, "destination.filter.cutoff", "Filter Cutoff", PatchPortDirection::destination, PatchSignalDomain::controlPerVoice, PatchRate::fastControl, PatchInputMode::addOrReplace },
    PatchPortDescriptor { PatchPortId::filterResonance, "destination.filter.resonance", "Filter Resonance", PatchPortDirection::destination, PatchSignalDomain::controlPerVoice, PatchRate::fastControl, PatchInputMode::additiveOnly },
    PatchPortDescriptor { PatchPortId::amplifierLevel, "destination.amplifier.level", "Amplifier Level", PatchPortDirection::destination, PatchSignalDomain::controlPerVoice, PatchRate::fastControl, PatchInputMode::replaceNormal },
    PatchPortDescriptor { PatchPortId::voicePan, "destination.voice.pan", "Voice Pan", PatchPortDirection::destination, PatchSignalDomain::controlPerVoice, PatchRate::fastControl, PatchInputMode::additiveOnly },
    PatchPortDescriptor { PatchPortId::oscillator2SyncGate, "destination.oscillator2.syncGate", "Oscillator 2 Sync", PatchPortDirection::destination, PatchSignalDomain::gatePerVoice, PatchRate::event, PatchInputMode::replaceNormal },
};

struct PatchRoute
{
    PatchPortId source;
    PatchPortId destination;
};

constexpr std::array supportedRoutes {
    PatchRoute { PatchPortId::oscillator2Audio, PatchPortId::oscillator1Pitch },
    PatchRoute { PatchPortId::oscillator2Audio, PatchPortId::oscillator1PulseWidth },
    PatchRoute { PatchPortId::oscillator2Audio, PatchPortId::filterCutoff },
    PatchRoute { PatchPortId::filterEnvelope, PatchPortId::oscillator1Pitch },
    PatchRoute { PatchPortId::filterEnvelope, PatchPortId::oscillator1PulseWidth },
    PatchRoute { PatchPortId::filterEnvelope, PatchPortId::oscillator2Pitch },
    PatchRoute { PatchPortId::filterEnvelope, PatchPortId::filterCutoff },
    PatchRoute { PatchPortId::filterEnvelope, PatchPortId::filterResonance },
    PatchRoute { PatchPortId::amplifierEnvelope, PatchPortId::amplifierLevel },
    PatchRoute { PatchPortId::notePitch, PatchPortId::oscillator1Pitch },
    PatchRoute { PatchPortId::notePitch, PatchPortId::oscillator2Pitch },
    PatchRoute { PatchPortId::velocity, PatchPortId::filterCutoff },
    PatchRoute { PatchPortId::velocity, PatchPortId::amplifierLevel },
    PatchRoute { PatchPortId::modWheel, PatchPortId::filterCutoff },
    PatchRoute { PatchPortId::modWheel, PatchPortId::filterResonance },
    PatchRoute { PatchPortId::modWheel, PatchPortId::voicePan },
    PatchRoute { PatchPortId::noteGate, PatchPortId::oscillator2SyncGate },
};

bool hasCompatibleDomains(const PatchPortDescriptor& source,
                          const PatchPortDescriptor& destination) noexcept
{
    if (source.domain == destination.domain)
        return true;

    if (destination.domain != PatchSignalDomain::controlPerVoice)
        return false;

    return source.domain == PatchSignalDomain::controlGlobal
        || source.domain == PatchSignalDomain::audioPerVoice;
}
} // namespace

std::span<const PatchPortDescriptor> getPatchPortDescriptors() noexcept
{
    return patchPorts;
}

const PatchPortDescriptor* findPatchPort(PatchPortId id) noexcept
{
    for (const auto& port : patchPorts)
        if (port.id == id)
            return &port;

    return nullptr;
}

const PatchPortDescriptor* findPatchPort(std::string_view stableId) noexcept
{
    for (const auto& port : patchPorts)
        if (port.stableId == stableId)
            return &port;

    return nullptr;
}

PatchConnectionValidity validatePatchConnection(PatchPortId sourceId,
                                                PatchPortId destinationId) noexcept
{
    const auto* source = findPatchPort(sourceId);
    const auto* destination = findPatchPort(destinationId);

    if (source == nullptr || destination == nullptr)
        return PatchConnectionValidity::unknownPort;

    if (source->direction != PatchPortDirection::source
        || destination->direction != PatchPortDirection::destination)
        return PatchConnectionValidity::wrongDirection;

    if (! hasCompatibleDomains(*source, *destination))
        return PatchConnectionValidity::domainMismatch;

    for (const auto& route : supportedRoutes)
        if (route.source == sourceId && route.destination == destinationId)
            return PatchConnectionValidity::valid;

    return PatchConnectionValidity::unsupportedRoute;
}
} // namespace gp2

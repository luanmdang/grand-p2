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
    PatchPortDescriptor { PatchPortId::oscillator1Pitch, "destination.oscillator1.pitch", "Oscillator 1 Pitch", PatchPortDirection::destination, PatchSignalDomain::controlPerVoice, PatchRate::fastControl, PatchInputMode::additiveOnly },
    PatchPortDescriptor { PatchPortId::oscillator1PulseWidth, "destination.oscillator1.pulseWidth", "Oscillator 1 Pulse Width", PatchPortDirection::destination, PatchSignalDomain::controlPerVoice, PatchRate::fastControl, PatchInputMode::additiveOnly },
    PatchPortDescriptor { PatchPortId::oscillator2Pitch, "destination.oscillator2.pitch", "Oscillator 2 Pitch", PatchPortDirection::destination, PatchSignalDomain::controlPerVoice, PatchRate::fastControl, PatchInputMode::additiveOnly },
    PatchPortDescriptor { PatchPortId::filterCutoff, "destination.filter.cutoff", "Filter Cutoff", PatchPortDirection::destination, PatchSignalDomain::controlPerVoice, PatchRate::fastControl, PatchInputMode::addOrReplace },
    PatchPortDescriptor { PatchPortId::filterResonance, "destination.filter.resonance", "Filter Resonance", PatchPortDirection::destination, PatchSignalDomain::controlPerVoice, PatchRate::fastControl, PatchInputMode::additiveOnly },
    PatchPortDescriptor { PatchPortId::amplifierLevel, "destination.amplifier.level", "Amplifier Level", PatchPortDirection::destination, PatchSignalDomain::controlPerVoice, PatchRate::fastControl, PatchInputMode::replaceNormal },
    PatchPortDescriptor { PatchPortId::voicePan, "destination.voice.pan", "Voice Pan", PatchPortDirection::destination, PatchSignalDomain::controlPerVoice, PatchRate::fastControl, PatchInputMode::additiveOnly },
    PatchPortDescriptor { PatchPortId::oscillator2SyncGate, "destination.oscillator2.syncGate", "Oscillator 2 Sync", PatchPortDirection::destination, PatchSignalDomain::gatePerVoice, PatchRate::event, PatchInputMode::replaceNormal },
    PatchPortDescriptor { PatchPortId::auxiliaryEnvelope, "source.envelope.auxiliary", "Auxiliary Envelope", PatchPortDirection::source, PatchSignalDomain::controlPerVoice, PatchRate::fastControl, PatchInputMode::notApplicable },
    PatchPortDescriptor { PatchPortId::voiceLfo, "source.lfo.voice", "Voice LFO", PatchPortDirection::source, PatchSignalDomain::controlPerVoice, PatchRate::fastControl, PatchInputMode::notApplicable },
    PatchPortDescriptor { PatchPortId::globalLfo, "source.lfo.global", "Global LFO", PatchPortDirection::source, PatchSignalDomain::controlGlobal, PatchRate::fastControl, PatchInputMode::notApplicable },
    PatchPortDescriptor { PatchPortId::highPassCutoff, "destination.filter.highPassCutoff", "High-Pass Cutoff", PatchPortDirection::destination, PatchSignalDomain::controlPerVoice, PatchRate::fastControl, PatchInputMode::additiveOnly },
    PatchPortDescriptor { PatchPortId::oscillator1Shape, "destination.oscillator1.shape", "Oscillator 1 Shape", PatchPortDirection::destination, PatchSignalDomain::controlPerVoice, PatchRate::fastControl, PatchInputMode::additiveOnly },
    PatchPortDescriptor { PatchPortId::chorusMix, "destination.effects.chorus.mix", "Chorus Mix", PatchPortDirection::destination, PatchSignalDomain::controlGlobal, PatchRate::slowControl, PatchInputMode::additiveOnly },
    PatchPortDescriptor { PatchPortId::chorusRate, "destination.effects.chorus.rate", "Chorus Rate", PatchPortDirection::destination, PatchSignalDomain::controlGlobal, PatchRate::slowControl, PatchInputMode::additiveOnly },
    PatchPortDescriptor { PatchPortId::chorusDepth, "destination.effects.chorus.depth", "Chorus Depth", PatchPortDirection::destination, PatchSignalDomain::controlGlobal, PatchRate::slowControl, PatchInputMode::additiveOnly },
    PatchPortDescriptor { PatchPortId::delayMix, "destination.effects.delay.mix", "Delay Mix", PatchPortDirection::destination, PatchSignalDomain::controlGlobal, PatchRate::slowControl, PatchInputMode::additiveOnly },
    PatchPortDescriptor { PatchPortId::delayTime, "destination.effects.delay.time", "Delay Time", PatchPortDirection::destination, PatchSignalDomain::controlGlobal, PatchRate::slowControl, PatchInputMode::additiveOnly },
    PatchPortDescriptor { PatchPortId::delayFeedback, "destination.effects.delay.feedback", "Delay Feedback", PatchPortDirection::destination, PatchSignalDomain::controlGlobal, PatchRate::slowControl, PatchInputMode::additiveOnly },
    PatchPortDescriptor { PatchPortId::delayTone, "destination.effects.delay.tone", "Delay Tone", PatchPortDirection::destination, PatchSignalDomain::controlGlobal, PatchRate::slowControl, PatchInputMode::additiveOnly },
    PatchPortDescriptor { PatchPortId::reverbMix, "destination.effects.spring.mix", "Spring Mix", PatchPortDirection::destination, PatchSignalDomain::controlGlobal, PatchRate::slowControl, PatchInputMode::additiveOnly },
    PatchPortDescriptor { PatchPortId::reverbTime, "destination.effects.spring.time", "Spring Time", PatchPortDirection::destination, PatchSignalDomain::controlGlobal, PatchRate::slowControl, PatchInputMode::additiveOnly },
    PatchPortDescriptor { PatchPortId::reverbTone, "destination.effects.spring.tone", "Spring Tone", PatchPortDirection::destination, PatchSignalDomain::controlGlobal, PatchRate::slowControl, PatchInputMode::additiveOnly },
    PatchPortDescriptor { PatchPortId::outputDrive, "destination.output.drive", "Output Drive", PatchPortDirection::destination, PatchSignalDomain::controlGlobal, PatchRate::slowControl, PatchInputMode::additiveOnly },
};

static_assert(patchPorts.size() == getPatchPortCount(),
              "Every stable patch-port ID must have exactly one descriptor");

struct PatchRoute
{
    PatchPortId source;
    PatchPortId destination;
};

constexpr std::array supportedRoutes {
    PatchRoute { PatchPortId::oscillator2Audio, PatchPortId::oscillator1Pitch },
    PatchRoute { PatchPortId::oscillator2Audio, PatchPortId::oscillator1PulseWidth },
    PatchRoute { PatchPortId::oscillator2Audio, PatchPortId::oscillator1Shape },
    PatchRoute { PatchPortId::oscillator2Audio, PatchPortId::filterCutoff },
    PatchRoute { PatchPortId::oscillator2Audio, PatchPortId::highPassCutoff },
    PatchRoute { PatchPortId::filterEnvelope, PatchPortId::oscillator1Pitch },
    PatchRoute { PatchPortId::filterEnvelope, PatchPortId::oscillator1PulseWidth },
    PatchRoute { PatchPortId::filterEnvelope, PatchPortId::oscillator1Shape },
    PatchRoute { PatchPortId::filterEnvelope, PatchPortId::filterCutoff },
    PatchRoute { PatchPortId::filterEnvelope, PatchPortId::highPassCutoff },
    PatchRoute { PatchPortId::auxiliaryEnvelope, PatchPortId::oscillator1Pitch },
    PatchRoute { PatchPortId::auxiliaryEnvelope, PatchPortId::oscillator1PulseWidth },
    PatchRoute { PatchPortId::auxiliaryEnvelope, PatchPortId::oscillator1Shape },
    PatchRoute { PatchPortId::auxiliaryEnvelope, PatchPortId::filterCutoff },
    PatchRoute { PatchPortId::auxiliaryEnvelope, PatchPortId::highPassCutoff },
    PatchRoute { PatchPortId::voiceLfo, PatchPortId::oscillator1Pitch },
    PatchRoute { PatchPortId::voiceLfo, PatchPortId::oscillator1PulseWidth },
    PatchRoute { PatchPortId::voiceLfo, PatchPortId::oscillator1Shape },
    PatchRoute { PatchPortId::voiceLfo, PatchPortId::filterCutoff },
    PatchRoute { PatchPortId::voiceLfo, PatchPortId::highPassCutoff },
    PatchRoute { PatchPortId::globalLfo, PatchPortId::oscillator1Pitch },
    PatchRoute { PatchPortId::globalLfo, PatchPortId::oscillator1PulseWidth },
    PatchRoute { PatchPortId::globalLfo, PatchPortId::oscillator1Shape },
    PatchRoute { PatchPortId::globalLfo, PatchPortId::filterCutoff },
    PatchRoute { PatchPortId::globalLfo, PatchPortId::highPassCutoff },
    PatchRoute { PatchPortId::velocity, PatchPortId::amplifierLevel },
    PatchRoute { PatchPortId::modWheel, PatchPortId::filterCutoff },
    PatchRoute { PatchPortId::globalLfo, PatchPortId::chorusMix },
    PatchRoute { PatchPortId::globalLfo, PatchPortId::chorusRate },
    PatchRoute { PatchPortId::globalLfo, PatchPortId::chorusDepth },
    PatchRoute { PatchPortId::globalLfo, PatchPortId::delayMix },
    PatchRoute { PatchPortId::globalLfo, PatchPortId::delayTime },
    PatchRoute { PatchPortId::globalLfo, PatchPortId::delayFeedback },
    PatchRoute { PatchPortId::globalLfo, PatchPortId::delayTone },
    PatchRoute { PatchPortId::globalLfo, PatchPortId::reverbMix },
    PatchRoute { PatchPortId::globalLfo, PatchPortId::reverbTime },
    PatchRoute { PatchPortId::globalLfo, PatchPortId::reverbTone },
    PatchRoute { PatchPortId::globalLfo, PatchPortId::outputDrive },
    PatchRoute { PatchPortId::modWheel, PatchPortId::chorusMix },
    PatchRoute { PatchPortId::modWheel, PatchPortId::chorusRate },
    PatchRoute { PatchPortId::modWheel, PatchPortId::chorusDepth },
    PatchRoute { PatchPortId::modWheel, PatchPortId::delayMix },
    PatchRoute { PatchPortId::modWheel, PatchPortId::delayTime },
    PatchRoute { PatchPortId::modWheel, PatchPortId::delayFeedback },
    PatchRoute { PatchPortId::modWheel, PatchPortId::delayTone },
    PatchRoute { PatchPortId::modWheel, PatchPortId::reverbMix },
    PatchRoute { PatchPortId::modWheel, PatchPortId::reverbTime },
    PatchRoute { PatchPortId::modWheel, PatchPortId::reverbTone },
    PatchRoute { PatchPortId::modWheel, PatchPortId::outputDrive },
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

#include "ParameterIds.h"
#include "PatchPort.h"
#include "PerformanceTools.h"
#include "DesignLookAndFeel.h"
#include "PluginProcessor.h"
#include "UiMotion.h"

#include <array>
#include <cstddef>
#include <cmath>
#include <iostream>
#include <memory>
#include <set>
#include <stdexcept>
#include <utility>
#include <vector>

namespace
{
void require(bool condition, const char* message)
{
    if (! condition)
        throw std::runtime_error(message);
}

float getPeak(const juce::AudioBuffer<float>& buffer)
{
    auto peak = 0.0f;

    for (int channel = 0; channel < buffer.getNumChannels(); ++channel)
        peak = juce::jmax(peak, buffer.getMagnitude(channel, 0, buffer.getNumSamples()));

    return peak;
}

float getRms(const std::vector<float>& samples)
{
    if (samples.empty())
        return 0.0f;

    auto sum = 0.0;

    for (const auto sample : samples)
        sum += static_cast<double>(sample) * sample;

    return static_cast<float>(std::sqrt(sum / static_cast<double>(samples.size())));
}

void setParameter(gp2::PluginProcessor& processor, const char* id, float value)
{
    auto* parameter = processor.getParameters().getParameter(id);
    require(parameter != nullptr, "Parameter is missing");
    parameter->setValueNotifyingHost(parameter->convertTo0to1(value));
}

void render(gp2::PluginProcessor& processor,
            int blockSize,
            int totalSamples,
            juce::MidiBuffer& midi,
            std::vector<float>* collectedSamples = nullptr)
{
    int rendered = 0;
    auto firstBlock = true;

    while (rendered < totalSamples)
    {
        const auto samplesThisBlock = juce::jmin(blockSize, totalSamples - rendered);
        juce::AudioBuffer<float> buffer(2, samplesThisBlock);
        processor.processBlock(buffer, midi);

        if (collectedSamples != nullptr)
        {
            const auto* channel = buffer.getReadPointer(0);
            collectedSamples->insert(collectedSamples->end(), channel, channel + samplesThisBlock);
        }

        rendered += samplesThisBlock;

        if (firstBlock)
        {
            midi.clear();
            firstBlock = false;
        }
    }
}

void testParameterLayout()
{
    gp2::PluginProcessor processor;
    const auto* parameter = dynamic_cast<const juce::AudioParameterFloat*>(
        processor.getParameters().getParameter(gp2::parameter::outputGainDb));

    require(parameter != nullptr, "Output gain parameter is missing or has the wrong type");
    require(parameter->getParameterID() == gp2::parameter::outputGainDb,
            "Output gain parameter ID changed");
    require(parameter->getVersionHint() == gp2::parameter::outputGainVersionHint,
            "Output gain parameter version hint changed");
    require(juce::approximatelyEqual(parameter->range.start, -60.0f)
                && juce::approximatelyEqual(parameter->range.end, 0.0f),
            "Output gain range changed");
    require(juce::approximatelyEqual(processor.getParameters().getParameter(
                                         gp2::parameter::outputGainDb)->getDefaultValue(),
                                     parameter->convertTo0to1(-6.0f)),
            "Output gain default changed");
    require(static_cast<juce::AudioProcessor&>(processor).getParameters().size() == 106,
            "M7 parameter inventory changed unexpectedly");
    require(processor.getParameters().getParameter(gp2::parameter::filterModel) != nullptr,
            "Filter model parameter is missing");
    require(processor.getParameters().getParameter(gp2::parameter::unisonVoices) != nullptr,
            "Unison voices parameter is missing");
    require(processor.getParameters().getParameter(gp2::parameter::unisonDetuneCents) != nullptr,
            "Unison detune parameter is missing");
    require(processor.getParameters().getParameter(gp2::parameter::osc1Waveform) != nullptr,
            "Oscillator 1 waveform parameter is missing");
    require(processor.getParameters().getParameter(gp2::parameter::filterCutoffHz) != nullptr,
            "Filter cutoff parameter is missing");
    require(processor.getParameters().getParameter(gp2::parameter::filterFeedback) != nullptr,
            "Filter feedback parameter is missing");
    require(processor.getParameters().getParameter(gp2::parameter::highPassCutoffHz) != nullptr,
            "High-pass cutoff parameter is missing");
    require(processor.getParameters().getParameter(gp2::parameter::filterRouting) != nullptr,
            "Filter routing parameter is missing");
    require(processor.getParameters().getParameter(gp2::parameter::voiceLfoRateHz) != nullptr,
            "Voice LFO rate parameter is missing");
    require(processor.getParameters().getParameter(gp2::parameter::globalLfoSync) != nullptr,
            "Global LFO sync parameter is missing");
    require(processor.getParameters().getParameter(gp2::parameter::auxEnvelopeAttackSeconds) != nullptr,
            "Auxiliary envelope attack parameter is missing");
    require(processor.getParameters().getParameter(gp2::parameter::auxEnvelopeDecaySeconds) != nullptr,
            "Auxiliary envelope decay parameter is missing");
    require(processor.getParameters().getParameter(gp2::parameter::auxEnvelopeLoop) != nullptr,
            "Auxiliary envelope loop parameter is missing");
    require(processor.getParameters().getParameter(gp2::parameter::auxEnvelopePitchSemitones) != nullptr,
            "Auxiliary envelope pitch parameter is missing");
    require(processor.getParameters().getParameter(gp2::parameter::auxEnvelopeFilterAmount) != nullptr,
            "Auxiliary envelope filter parameter is missing");
    require(processor.getParameters().getParameter(gp2::parameter::polyModOscillator2PitchSemitones)
                != nullptr,
            "Poly Mod oscillator 2 pitch parameter is missing");
    require(processor.getParameters().getParameter(gp2::parameter::polyModOscillator2HighPassAmount)
                != nullptr,
            "Poly Mod oscillator 2 high-pass parameter is missing");
    require(processor.getParameters().getParameter(gp2::parameter::polyModFilterEnvelopePulseWidth)
                != nullptr,
            "Poly Mod filter-envelope pulse parameter is missing");
    require(processor.getParameters().getParameter(gp2::parameter::polyModFilterEnvelopeHighPassAmount)
                != nullptr,
            "Poly Mod filter-envelope high-pass parameter is missing");
    require(processor.getParameters().getParameter(gp2::parameter::osc1Shape) != nullptr,
            "Oscillator 1 shape parameter is missing");
    require(processor.getParameters().getParameter(gp2::parameter::polyModOscillator2Shape) != nullptr,
            "Poly Mod oscillator 2 shape parameter is missing");
    require(processor.getParameters().getParameter(gp2::parameter::polyModFilterEnvelopeShape)
                != nullptr,
            "Poly Mod filter-envelope shape parameter is missing");
    require(processor.getParameters().getParameter(gp2::parameter::arpeggiatorEnabled) != nullptr,
            "Arpeggiator enabled parameter is missing");
    require(processor.getParameters().getParameter(gp2::parameter::sequencerLength) != nullptr,
            "Sequencer length parameter is missing");
    require(processor.getParameters().getParameter(gp2::parameter::delayFeedback) != nullptr,
            "Delay feedback parameter is missing");
    require(processor.getParameters().getParameter(gp2::parameter::reverbMix) != nullptr,
            "Reverb mix parameter is missing");
    require(processor.getParameters().getParameter(gp2::parameter::outputCeilingDb) != nullptr,
            "Output ceiling parameter is missing");
    require(processor.getParameters().getParameter(gp2::parameter::ampReleaseSeconds) != nullptr,
            "Amplifier release parameter is missing");
    require(processor.getParameters().getParameter(gp2::parameter::voicePanSpread) != nullptr,
            "Voice pan spread parameter is missing");
    require(processor.getParameters().getParameter(gp2::parameter::voicePlayMode) != nullptr,
            "Play mode parameter is missing");

    for (int index = 0; index < gp2::PatchSlotBank::maximumSlots; ++index)
        require(processor.getParameters().getParameter(gp2::parameter::patchSlotAmountId(index))
                    != nullptr,
                "Patch amount automation parameter is missing");
}

void testPatchPortContract()
{
    const auto ports = gp2::getPatchPortDescriptors();
    require(ports.size() == gp2::getPatchPortCount(), "Patch-port inventory changed unexpectedly");

    for (size_t index = 0; index < ports.size(); ++index)
    {
        require(static_cast<size_t>(ports[index].id) == index,
                "Patch descriptors must follow stable port-ID order");
        require(gp2::findPatchPort(ports[index].id) == &ports[index],
                "Patch port cannot be found by stable enum ID");
        require(gp2::findPatchPort(ports[index].stableId) == &ports[index],
                "Patch port cannot be found by stable text ID");

        for (size_t otherIndex = index + 1; otherIndex < ports.size(); ++otherIndex)
            require(ports[index].stableId != ports[otherIndex].stableId,
                    "Patch-port text IDs must be unique");
    }

    require(gp2::validatePatchConnection(gp2::PatchPortId::modWheel,
                                         gp2::PatchPortId::filterCutoff)
                == gp2::PatchConnectionValidity::valid,
            "Global control must broadcast to a supported per-voice destination");
    require(gp2::validatePatchConnection(gp2::PatchPortId::oscillator2Audio,
                                         gp2::PatchPortId::oscillator1Pitch)
                == gp2::PatchConnectionValidity::valid,
            "Selected audio-rate route is not valid");
    require(gp2::validatePatchConnection(gp2::PatchPortId::noteGate,
                                         gp2::PatchPortId::oscillator2SyncGate)
                == gp2::PatchConnectionValidity::unsupportedRoute,
            "Unimplemented gate route must not be advertised");
    require(gp2::validatePatchConnection(gp2::PatchPortId::auxiliaryEnvelope,
                                         gp2::PatchPortId::highPassCutoff)
                == gp2::PatchConnectionValidity::valid,
            "Auxiliary-envelope high-pass route is not valid");
    require(gp2::validatePatchConnection(gp2::PatchPortId::voiceLfo,
                                         gp2::PatchPortId::oscillator1PulseWidth)
                == gp2::PatchConnectionValidity::valid,
            "Voice-LFO pulse-width route is not valid");
    require(gp2::validatePatchConnection(gp2::PatchPortId::globalLfo,
                                         gp2::PatchPortId::filterCutoff)
                == gp2::PatchConnectionValidity::valid,
            "Global-LFO broadcast route is not valid");
    require(gp2::validatePatchConnection(gp2::PatchPortId::globalLfo,
                                         gp2::PatchPortId::delayTime)
                == gp2::PatchConnectionValidity::valid,
            "Global-LFO effect route is not valid");
    require(gp2::validatePatchConnection(gp2::PatchPortId::modWheel,
                                         gp2::PatchPortId::reverbMix)
                == gp2::PatchConnectionValidity::valid,
            "Mod-wheel effect route is not valid");
    require(gp2::validatePatchConnection(gp2::PatchPortId::voiceLfo,
                                         gp2::PatchPortId::delayTime)
                == gp2::PatchConnectionValidity::domainMismatch,
            "Per-voice modulation must not enter global effects");
    require(gp2::validatePatchConnection(gp2::PatchPortId::oscillator2Audio,
                                         gp2::PatchPortId::oscillator1Shape)
                == gp2::PatchConnectionValidity::valid,
            "Oscillator-2 shape route is not valid");
    require(gp2::findPatchPort(gp2::PatchPortId::amplifierLevel)->inputMode
                == gp2::PatchInputMode::replaceNormal,
            "Normalled amplifier input contract changed");
    require(gp2::findPatchPort(gp2::PatchPortId::oscillator1Pitch)->inputMode
                    == gp2::PatchInputMode::additiveOnly
                && gp2::findPatchPort(gp2::PatchPortId::oscillator2Pitch)->inputMode
                       == gp2::PatchInputMode::additiveOnly,
            "Pitch destinations must not advertise unimplemented replacement");
    require(gp2::findPatchPort(gp2::PatchPortId::count) == nullptr,
            "Count sentinel must not resolve as a port");

    const std::array retiredRoutes {
        std::pair { gp2::PatchPortId::filterEnvelope, gp2::PatchPortId::oscillator2Pitch },
        std::pair { gp2::PatchPortId::filterEnvelope, gp2::PatchPortId::filterResonance },
        std::pair { gp2::PatchPortId::amplifierEnvelope, gp2::PatchPortId::amplifierLevel },
        std::pair { gp2::PatchPortId::notePitch, gp2::PatchPortId::oscillator1Pitch },
        std::pair { gp2::PatchPortId::notePitch, gp2::PatchPortId::oscillator2Pitch },
        std::pair { gp2::PatchPortId::velocity, gp2::PatchPortId::filterCutoff },
        std::pair { gp2::PatchPortId::modWheel, gp2::PatchPortId::filterResonance },
        std::pair { gp2::PatchPortId::modWheel, gp2::PatchPortId::voicePan },
    };
    for (const auto [source, destination] : retiredRoutes)
        require(gp2::validatePatchConnection(source, destination)
                    == gp2::PatchConnectionValidity::unsupportedRoute,
                "An accepted-but-inaudible route is still advertised");

    require(gp2::validatePatchConnection(gp2::PatchPortId::noteGate,
                                         gp2::PatchPortId::filterCutoff)
                == gp2::PatchConnectionValidity::domainMismatch,
            "Gate must not connect to a control destination");
    require(gp2::validatePatchConnection(gp2::PatchPortId::filterEnvelope,
                                         gp2::PatchPortId::voicePan)
                == gp2::PatchConnectionValidity::unsupportedRoute,
            "Unlisted compatible-domain route must remain unavailable");
    require(gp2::validatePatchConnection(gp2::PatchPortId::filterCutoff,
                                         gp2::PatchPortId::oscillator1Pitch)
                == gp2::PatchConnectionValidity::wrongDirection,
            "Destination must not be used as a patch source");
}

void testPatchGraphValidation()
{
    const std::array safeEdges {
        gp2::PatchDependencyEdge { gp2::PatchNode::performance, gp2::PatchNode::oscillator1 },
        gp2::PatchDependencyEdge { gp2::PatchNode::oscillator2, gp2::PatchNode::filter },
        gp2::PatchDependencyEdge { gp2::PatchNode::filterEnvelope, gp2::PatchNode::filter },
    };
    require(! gp2::hasPatchDependencyCycle(safeEdges),
            "A feed-forward patch graph was rejected as cyclic");

    const std::array cyclicEdges {
        gp2::PatchDependencyEdge { gp2::PatchNode::oscillator2, gp2::PatchNode::filter },
        gp2::PatchDependencyEdge { gp2::PatchNode::filter, gp2::PatchNode::oscillator2 },
    };
    require(gp2::hasPatchDependencyCycle(cyclicEdges),
            "A cyclic patch graph was accepted");

    gp2::PatchSlotBank patchSlots;
    const gp2::PatchSlot validPatch { true,
                                      gp2::PatchPortId::modWheel,
                                      gp2::PatchPortId::filterCutoff,
                                      0.5f,
                                      gp2::PatchConnectionMode::additive };
    require(patchSlots.setSlot(0, validPatch), "A valid graph slot was rejected");
    require(patchSlots.validateSlotSet(patchSlots.getSlots()) == gp2::PatchSlotValidation::valid,
            "A valid patch-slot set failed graph validation");

    const gp2::PatchSlot invalidPatch { true,
                                        gp2::PatchPortId::noteGate,
                                        gp2::PatchPortId::filterCutoff,
                                        0.5f,
                                        gp2::PatchConnectionMode::additive };
    require(! patchSlots.setSlot(1, invalidPatch),
            "An unsupported route bypassed full graph validation");
    require(! patchSlots.getSlots()[1].active,
            "Rejected graph update changed the published patch-slot bank");
}

void testPatchNormalledFilterRoute()
{
    constexpr auto sampleRate = 48000.0;
    constexpr auto blockSize = 128;
    const auto renderFilter = [](float normalledEnvelopeAmount, const gp2::PatchSlot& patch)
    {
        gp2::PluginProcessor processor;
        processor.prepareToPlay(sampleRate, blockSize);
        setParameter(processor, gp2::parameter::outputGainDb, 0.0f);
        setParameter(processor, gp2::parameter::osc1Waveform, 1.0f);
        setParameter(processor, gp2::parameter::osc1LevelDb, -3.0f);
        setParameter(processor, gp2::parameter::filterCutoffHz, 180.0f);
        setParameter(processor, gp2::parameter::filterResonance, 0.0f);
        setParameter(processor, gp2::parameter::filterKeyTracking, 0.0f);
        setParameter(processor, gp2::parameter::filterEnvelopeAmount, normalledEnvelopeAmount);
        setParameter(processor, gp2::parameter::filterAttackSeconds, 0.001f);
        setParameter(processor, gp2::parameter::filterDecaySeconds, 0.001f);
        setParameter(processor, gp2::parameter::filterSustain, 1.0f);
        setParameter(processor, gp2::parameter::ampAttackSeconds, 0.001f);
        setParameter(processor, gp2::parameter::ampDecaySeconds, 0.001f);
        setParameter(processor, gp2::parameter::ampSustain, 1.0f);
        require(processor.setPatchSlot(0, patch), "Patch route was rejected");

        juce::MidiBuffer noteOn;
        noteOn.addEvent(juce::MidiMessage::noteOn(1, 81, 1.0f), 0);
        std::vector<float> samples;
        render(processor, blockSize, static_cast<int>(sampleRate * 0.16), noteOn, &samples);
        return getRms(samples);
    };

    const gp2::PatchSlot inactivePatch {};
    const gp2::PatchSlot additivePatch { true,
                                         gp2::PatchPortId::filterEnvelope,
                                         gp2::PatchPortId::filterCutoff,
                                         0.25f,
                                         gp2::PatchConnectionMode::additive };
    const gp2::PatchSlot replacePatch { true,
                                        gp2::PatchPortId::filterEnvelope,
                                        gp2::PatchPortId::filterCutoff,
                                        0.0f,
                                        gp2::PatchConnectionMode::replaceNormal };

    const auto unpatchedLow = renderFilter(0.0f, inactivePatch);
    const auto additiveHigh = renderFilter(0.0f, additivePatch);
    const auto normalledHigh = renderFilter(1.0f, inactivePatch);
    const auto replacedLow = renderFilter(1.0f, replacePatch);

    require(additiveHigh > unpatchedLow * 1.3f,
            "Additive filter-envelope patch did not extend the normalled route");
    require(normalledHigh > replacedLow * 1.3f,
            "Replace patch did not suppress the normalled filter-envelope route");
}

void testGlobalModWheelPatchRoute()
{
    constexpr auto sampleRate = 48000.0;
    constexpr auto blockSize = 128;
    const auto renderModWheel = [](bool enablePatch)
    {
        gp2::PluginProcessor processor;
        processor.prepareToPlay(sampleRate, blockSize);
        setParameter(processor, gp2::parameter::outputGainDb, 0.0f);
        setParameter(processor, gp2::parameter::osc1Waveform, 1.0f);
        setParameter(processor, gp2::parameter::osc1LevelDb, -3.0f);
        setParameter(processor, gp2::parameter::filterCutoffHz, 180.0f);
        setParameter(processor, gp2::parameter::filterResonance, 0.0f);
        setParameter(processor, gp2::parameter::filterKeyTracking, 0.0f);
        setParameter(processor, gp2::parameter::filterEnvelopeAmount, 0.0f);
        setParameter(processor, gp2::parameter::ampAttackSeconds, 0.001f);
        setParameter(processor, gp2::parameter::ampDecaySeconds, 0.001f);
        setParameter(processor, gp2::parameter::ampSustain, 1.0f);

        if (enablePatch)
        {
            const gp2::PatchSlot patch { true,
                                         gp2::PatchPortId::modWheel,
                                         gp2::PatchPortId::filterCutoff,
                                         1.0f,
                                         gp2::PatchConnectionMode::additive };
            require(processor.setPatchSlot(1, patch), "Mod-wheel patch route was rejected");
        }

        juce::MidiBuffer midi;
        midi.addEvent(juce::MidiMessage::controllerEvent(1, 1, 127), 0);
        midi.addEvent(juce::MidiMessage::noteOn(1, 81, 1.0f), 0);
        std::vector<float> samples;
        render(processor, blockSize, static_cast<int>(sampleRate * 0.16), midi, &samples);
        return getRms(samples);
    };

    const auto noPatch = renderModWheel(false);
    const auto routed = renderModWheel(true);
    require(routed > noPatch * 1.3f,
            "Global mod-wheel patch did not broadcast to the active voice filter");
}

void testPerVoiceVelocityPatchRoute()
{
    constexpr auto sampleRate = 48000.0;
    constexpr auto blockSize = 128;
    const auto renderVelocity = [](float velocity, bool enablePatch)
    {
        gp2::PluginProcessor processor;
        processor.prepareToPlay(sampleRate, blockSize);
        setParameter(processor, gp2::parameter::outputGainDb, 0.0f);
        setParameter(processor, gp2::parameter::osc1LevelDb, -6.0f);
        setParameter(processor, gp2::parameter::filterCutoffHz, 12000.0f);
        setParameter(processor, gp2::parameter::filterEnvelopeAmount, 0.0f);
        setParameter(processor, gp2::parameter::ampAttackSeconds, 0.001f);
        setParameter(processor, gp2::parameter::ampDecaySeconds, 0.001f);
        setParameter(processor, gp2::parameter::ampSustain, 1.0f);

        if (enablePatch)
        {
            const gp2::PatchSlot patch { true,
                                         gp2::PatchPortId::velocity,
                                         gp2::PatchPortId::amplifierLevel,
                                         0.25f,
                                         gp2::PatchConnectionMode::replaceNormal };
            require(processor.setPatchSlot(2, patch), "Velocity patch route was rejected");
        }

        juce::MidiBuffer noteOn;
        noteOn.addEvent(juce::MidiMessage::noteOn(1, 69, velocity), 0);
        std::vector<float> samples;
        render(processor, blockSize, static_cast<int>(sampleRate * 0.12), noteOn, &samples);
        return getRms(samples);
    };

    const auto softNoPatch = renderVelocity(0.25f, false);
    const auto loudNoPatch = renderVelocity(0.9f, false);
    const auto softPatched = renderVelocity(0.25f, true);

    require(loudNoPatch > softNoPatch * 2.5f,
            "Direct velocity response changed without a patch cable");
    require(softPatched < softNoPatch * 0.5f,
            "Per-voice velocity patch did not replace amplifier level");
}

void testAudioRateOscillatorPatchRoute()
{
    constexpr auto sampleRate = 48000.0;
    constexpr auto blockSize = 128;
    const auto renderAudioRate = [](bool enablePatch)
    {
        gp2::PluginProcessor processor;
        processor.prepareToPlay(sampleRate, blockSize);
        setParameter(processor, gp2::parameter::outputGainDb, 0.0f);
        setParameter(processor, gp2::parameter::osc1Waveform, 1.0f);
        setParameter(processor, gp2::parameter::osc1LevelDb, -3.0f);
        setParameter(processor, gp2::parameter::osc2Waveform, 2.0f);
        setParameter(processor, gp2::parameter::osc2LevelDb, -12.0f);
        setParameter(processor, gp2::parameter::osc2Semitone, 7.0f);
        setParameter(processor, gp2::parameter::filterCutoffHz, 600.0f);
        setParameter(processor, gp2::parameter::filterEnvelopeAmount, 0.0f);
        setParameter(processor, gp2::parameter::filterKeyTracking, 0.0f);
        setParameter(processor, gp2::parameter::ampAttackSeconds, 0.001f);
        setParameter(processor, gp2::parameter::ampDecaySeconds, 0.001f);
        setParameter(processor, gp2::parameter::ampSustain, 1.0f);

        if (enablePatch)
        {
            const gp2::PatchSlot patch { true,
                                         gp2::PatchPortId::oscillator2Audio,
                                         gp2::PatchPortId::filterCutoff,
                                         1.0f,
                                         gp2::PatchConnectionMode::additive };
            require(processor.setPatchSlot(3, patch), "Audio-rate patch route was rejected");
        }

        juce::MidiBuffer noteOn;
        noteOn.addEvent(juce::MidiMessage::noteOn(1, 69, 0.8f), 0);
        std::vector<float> samples;
        render(processor, blockSize, static_cast<int>(sampleRate * 0.16), noteOn, &samples);

        for (const auto sample : samples)
            require(std::isfinite(sample), "Audio-rate patch rendered non-finite audio");

        return samples;
    };

    const auto unpatched = renderAudioRate(false);
    const auto patched = renderAudioRate(true);
    auto difference = 0.0;

    for (size_t index = 0; index < patched.size(); ++index)
        difference += std::abs(patched[index] - unpatched[index]);

    require(difference > 1.0, "Audio-rate oscillator patch did not alter the filter output");
}

void testDedicatedFilterFeedback()
{
    constexpr auto sampleRate = 48000.0;
    constexpr auto blockSize = 128;
    const auto renderFeedback = [](float feedback)
    {
        gp2::PluginProcessor processor;
        processor.prepareToPlay(sampleRate, blockSize);
        setParameter(processor, gp2::parameter::outputGainDb, 0.0f);
        setParameter(processor, gp2::parameter::osc1Waveform, 1.0f);
        setParameter(processor, gp2::parameter::osc1LevelDb, -3.0f);
        setParameter(processor, gp2::parameter::filterCutoffHz, 800.0f);
        setParameter(processor, gp2::parameter::filterResonance, 0.6f);
        setParameter(processor, gp2::parameter::filterFeedback, feedback);
        setParameter(processor, gp2::parameter::filterEnvelopeAmount, 0.0f);
        setParameter(processor, gp2::parameter::filterKeyTracking, 0.0f);
        setParameter(processor, gp2::parameter::ampAttackSeconds, 0.001f);
        setParameter(processor, gp2::parameter::ampDecaySeconds, 0.001f);
        setParameter(processor, gp2::parameter::ampSustain, 1.0f);

        juce::MidiBuffer midi;
        midi.addEvent(juce::MidiMessage::noteOn(1, 57, 0.8f), 0);
        std::vector<float> samples;
        render(processor, blockSize, static_cast<int>(sampleRate * 0.16), midi, &samples);

        for (const auto sample : samples)
            require(std::isfinite(sample), "Dedicated feedback rendered non-finite audio");

        return samples;
    };

    const auto dry = renderFeedback(0.0f);
    const auto positive = renderFeedback(0.7f);
    const auto negative = renderFeedback(-0.7f);
    auto positiveDifference = 0.0;
    auto negativeDifference = 0.0;

    for (size_t index = 0; index < dry.size(); ++index)
    {
        positiveDifference += std::abs(static_cast<double>(positive[index] - dry[index]));
        negativeDifference += std::abs(static_cast<double>(negative[index] - dry[index]));
    }

    require(positiveDifference > 1.0 && negativeDifference > 1.0,
            "Bounded feedback did not affect the rendered signal");
}

void testHighPassFilter()
{
    constexpr auto sampleRate = 48000.0;
    constexpr auto blockSize = 128;
    const auto renderHighPass = [](float cutoff)
    {
        gp2::PluginProcessor processor;
        processor.prepareToPlay(sampleRate, blockSize);
        setParameter(processor, gp2::parameter::outputGainDb, 0.0f);
        setParameter(processor, gp2::parameter::osc1Waveform, 0.0f);
        setParameter(processor, gp2::parameter::osc1LevelDb, -3.0f);
        setParameter(processor, gp2::parameter::filterCutoffHz, 18000.0f);
        setParameter(processor, gp2::parameter::filterResonance, 0.0f);
        setParameter(processor, gp2::parameter::highPassCutoffHz, cutoff);
        setParameter(processor, gp2::parameter::filterEnvelopeAmount, 0.0f);
        setParameter(processor, gp2::parameter::filterKeyTracking, 0.0f);
        setParameter(processor, gp2::parameter::ampAttackSeconds, 0.001f);
        setParameter(processor, gp2::parameter::ampDecaySeconds, 0.001f);
        setParameter(processor, gp2::parameter::ampSustain, 1.0f);

        juce::MidiBuffer noteOn;
        noteOn.addEvent(juce::MidiMessage::noteOn(1, 45, 0.8f), 0);
        std::vector<float> samples;
        render(processor, blockSize, static_cast<int>(sampleRate * 0.16), noteOn, &samples);

        for (const auto sample : samples)
            require(std::isfinite(sample), "High-pass filter rendered non-finite audio");

        return getRms(samples);
    };

    const auto bypassed = renderHighPass(20.0f);
    const auto filtered = renderHighPass(3000.0f);
    const auto extreme = renderHighPass(20000.0f);
    require(filtered < bypassed * 0.35f,
            "High-pass cutoff did not attenuate a low fundamental");
    require(extreme < filtered,
            "High-pass cutoff did not continue attenuating at its upper range");
}

void testFilterRoutingModes()
{
    constexpr auto sampleRate = 48000.0;
    constexpr auto blockSize = 128;
    const auto renderRouting = [](float routing)
    {
        gp2::PluginProcessor processor;
        processor.prepareToPlay(sampleRate, blockSize);
        setParameter(processor, gp2::parameter::outputGainDb, 0.0f);
        setParameter(processor, gp2::parameter::osc1Waveform, 1.0f);
        setParameter(processor, gp2::parameter::osc1LevelDb, -3.0f);
        setParameter(processor, gp2::parameter::filterCutoffHz, 1200.0f);
        setParameter(processor, gp2::parameter::highPassCutoffHz, 500.0f);
        setParameter(processor, gp2::parameter::filterResonance, 0.65f);
        setParameter(processor, gp2::parameter::filterEnvelopeAmount, 0.0f);
        setParameter(processor, gp2::parameter::filterKeyTracking, 0.0f);
        setParameter(processor, gp2::parameter::filterRouting, routing);
        setParameter(processor, gp2::parameter::ampAttackSeconds, 0.001f);
        setParameter(processor, gp2::parameter::ampDecaySeconds, 0.001f);
        setParameter(processor, gp2::parameter::ampSustain, 1.0f);

        juce::MidiBuffer noteOn;
        noteOn.addEvent(juce::MidiMessage::noteOn(1, 52, 0.8f), 0);
        std::vector<float> samples;
        render(processor, blockSize, static_cast<int>(sampleRate * 0.16), noteOn, &samples);

        for (const auto sample : samples)
            require(std::isfinite(sample), "Filter routing rendered non-finite audio");

        return samples;
    };

    const auto serial = renderRouting(0.0f);
    const auto reverseSerial = renderRouting(1.0f);
    const auto parallel = renderRouting(2.0f);
    auto reverseDifference = 0.0;
    auto parallelDifference = 0.0;

    for (size_t index = 0; index < serial.size(); ++index)
    {
        reverseDifference += std::abs(static_cast<double>(serial[index] - reverseSerial[index]));
        parallelDifference += std::abs(static_cast<double>(serial[index] - parallel[index]));
    }

    require(reverseDifference > 0.1 && parallelDifference > 1.0,
            "Filter routing modes did not produce distinct output");
}

void testPerVoiceLfo()
{
    constexpr auto sampleRate = 48000.0;
    constexpr auto blockSize = 128;
    const auto renderLfo = [](float pitchDepth, float filterDepth)
    {
        gp2::PluginProcessor processor;
        processor.prepareToPlay(sampleRate, blockSize);
        setParameter(processor, gp2::parameter::outputGainDb, 0.0f);
        setParameter(processor, gp2::parameter::osc1Waveform, 1.0f);
        setParameter(processor, gp2::parameter::osc1LevelDb, -3.0f);
        setParameter(processor, gp2::parameter::filterCutoffHz, 700.0f);
        setParameter(processor, gp2::parameter::filterEnvelopeAmount, 0.0f);
        setParameter(processor, gp2::parameter::filterKeyTracking, 0.0f);
        setParameter(processor, gp2::parameter::voiceLfoRateHz, 8.0f);
        setParameter(processor, gp2::parameter::voiceLfoPitchSemitones, pitchDepth);
        setParameter(processor, gp2::parameter::voiceLfoFilterAmount, filterDepth);
        setParameter(processor, gp2::parameter::ampAttackSeconds, 0.001f);
        setParameter(processor, gp2::parameter::ampDecaySeconds, 0.001f);
        setParameter(processor, gp2::parameter::ampSustain, 1.0f);

        juce::MidiBuffer noteOn;
        noteOn.addEvent(juce::MidiMessage::noteOn(1, 57, 0.8f), 0);
        std::vector<float> samples;
        render(processor, blockSize, static_cast<int>(sampleRate * 0.32), noteOn, &samples);

        for (const auto sample : samples)
            require(std::isfinite(sample), "Per-voice LFO rendered non-finite audio");

        return samples;
    };

    const auto dry = renderLfo(0.0f, 0.0f);
    const auto modulated = renderLfo(4.0f, 0.5f);
    auto difference = 0.0;

    for (size_t index = 0; index < dry.size(); ++index)
        difference += std::abs(static_cast<double>(dry[index] - modulated[index]));

    require(difference > 5.0, "Per-voice LFO did not modulate pitch and filter output");
}

void testGlobalLfo()
{
    constexpr auto sampleRate = 48000.0;
    constexpr auto blockSize = 128;
    const auto renderGlobalLfo = [](bool sync)
    {
        gp2::PluginProcessor processor;
        processor.prepareToPlay(sampleRate, blockSize);
        setParameter(processor, gp2::parameter::outputGainDb, 0.0f);
        setParameter(processor, gp2::parameter::osc1Waveform, 1.0f);
        setParameter(processor, gp2::parameter::osc1LevelDb, -3.0f);
        setParameter(processor, gp2::parameter::filterCutoffHz, 800.0f);
        setParameter(processor, gp2::parameter::filterEnvelopeAmount, 0.0f);
        setParameter(processor, gp2::parameter::filterKeyTracking, 0.0f);
        setParameter(processor, gp2::parameter::globalLfoRateHz, 7.0f);
        setParameter(processor, gp2::parameter::globalLfoPitchSemitones, 3.0f);
        setParameter(processor, gp2::parameter::globalLfoFilterAmount, 0.4f);
        setParameter(processor, gp2::parameter::globalLfoSync, sync ? 1.0f : 0.0f);
        setParameter(processor, gp2::parameter::ampAttackSeconds, 0.001f);
        setParameter(processor, gp2::parameter::ampDecaySeconds, 0.001f);
        setParameter(processor, gp2::parameter::ampSustain, 1.0f);

        juce::MidiBuffer noteOn;
        noteOn.addEvent(juce::MidiMessage::noteOn(1, 60, 0.8f), 0);
        std::vector<float> samples;
        render(processor, blockSize, static_cast<int>(sampleRate * 0.32), noteOn, &samples);

        for (const auto sample : samples)
            require(std::isfinite(sample), "Global LFO rendered non-finite audio");

        return samples;
    };

    const auto freeRunning = renderGlobalLfo(false);
    const auto syncFallback = renderGlobalLfo(true);
    auto difference = 0.0;

    for (size_t index = 0; index < freeRunning.size(); ++index)
        difference += std::abs(static_cast<double>(freeRunning[index] - syncFallback[index]));

    require(difference < 0.001,
            "Global LFO sync fallback changed free-running behavior without host transport");
}

void testAuxiliaryEnvelope()
{
    constexpr auto sampleRate = 48000.0;
    constexpr auto blockSize = 128;
    const auto renderAuxiliaryEnvelope = [](bool shouldLoop)
    {
        gp2::PluginProcessor processor;
        processor.prepareToPlay(sampleRate, blockSize);
        setParameter(processor, gp2::parameter::outputGainDb, 0.0f);
        setParameter(processor, gp2::parameter::osc1Waveform, 1.0f);
        setParameter(processor, gp2::parameter::osc1LevelDb, -3.0f);
        setParameter(processor, gp2::parameter::filterCutoffHz, 700.0f);
        setParameter(processor, gp2::parameter::filterEnvelopeAmount, 0.0f);
        setParameter(processor, gp2::parameter::filterKeyTracking, 0.0f);
        setParameter(processor, gp2::parameter::auxEnvelopeAttackSeconds, 0.01f);
        setParameter(processor, gp2::parameter::auxEnvelopeDecaySeconds, 0.02f);
        setParameter(processor, gp2::parameter::auxEnvelopeLoop, shouldLoop ? 1.0f : 0.0f);
        setParameter(processor, gp2::parameter::auxEnvelopePitchSemitones, 5.0f);
        setParameter(processor, gp2::parameter::auxEnvelopeFilterAmount, 0.7f);
        setParameter(processor, gp2::parameter::ampAttackSeconds, 0.001f);
        setParameter(processor, gp2::parameter::ampDecaySeconds, 0.001f);
        setParameter(processor, gp2::parameter::ampSustain, 1.0f);

        juce::MidiBuffer noteOn;
        noteOn.addEvent(juce::MidiMessage::noteOn(1, 60, 0.8f), 0);
        std::vector<float> samples;
        render(processor, blockSize, static_cast<int>(sampleRate * 0.18), noteOn, &samples);

        for (const auto sample : samples)
            require(std::isfinite(sample), "Auxiliary envelope rendered non-finite audio");

        return samples;
    };

    const auto oneShot = renderAuxiliaryEnvelope(false);
    const auto looped = renderAuxiliaryEnvelope(true);
    auto difference = 0.0;

    for (size_t index = 0; index < oneShot.size(); ++index)
        difference += std::abs(static_cast<double>(oneShot[index] - looped[index]));

    require(difference > 5.0,
            "Loopable auxiliary envelope did not continue modulating after its first AD cycle");
}

void testPolyMod()
{
    constexpr auto sampleRate = 48000.0;
    constexpr auto blockSize = 128;
    const auto renderPolyMod = [](bool enabled)
    {
        gp2::PluginProcessor processor;
        processor.prepareToPlay(sampleRate, blockSize);
        setParameter(processor, gp2::parameter::outputGainDb, 0.0f);
        setParameter(processor, gp2::parameter::osc1Waveform, 2.0f);
        setParameter(processor, gp2::parameter::osc1PulseWidth, 0.5f);
        setParameter(processor, gp2::parameter::osc1LevelDb, -3.0f);
        setParameter(processor, gp2::parameter::osc2Waveform, 1.0f);
        setParameter(processor, gp2::parameter::osc2LevelDb, -6.0f);
        setParameter(processor, gp2::parameter::osc2Semitone, 7.0f);
        setParameter(processor, gp2::parameter::filterCutoffHz, 900.0f);
        setParameter(processor, gp2::parameter::highPassCutoffHz, 180.0f);
        setParameter(processor, gp2::parameter::filterEnvelopeAmount, 0.0f);
        setParameter(processor, gp2::parameter::filterKeyTracking, 0.0f);
        setParameter(processor, gp2::parameter::filterAttackSeconds, 0.004f);
        setParameter(processor, gp2::parameter::filterDecaySeconds, 0.05f);
        setParameter(processor, gp2::parameter::filterSustain, 0.0f);
        setParameter(processor, gp2::parameter::polyModOscillator2PitchSemitones,
                     enabled ? 4.0f : 0.0f);
        setParameter(processor, gp2::parameter::polyModOscillator2PulseWidth,
                     enabled ? 0.3f : 0.0f);
        setParameter(processor, gp2::parameter::polyModOscillator2Shape,
                     enabled ? 0.65f : 0.0f);
        setParameter(processor, gp2::parameter::polyModOscillator2LowPassAmount,
                     enabled ? 0.5f : 0.0f);
        setParameter(processor, gp2::parameter::polyModOscillator2HighPassAmount,
                     enabled ? -0.35f : 0.0f);
        setParameter(processor, gp2::parameter::polyModFilterEnvelopePitchSemitones,
                     enabled ? 3.0f : 0.0f);
        setParameter(processor, gp2::parameter::polyModFilterEnvelopePulseWidth,
                     enabled ? -0.2f : 0.0f);
        setParameter(processor, gp2::parameter::polyModFilterEnvelopeShape,
                     enabled ? -0.4f : 0.0f);
        setParameter(processor, gp2::parameter::polyModFilterEnvelopeLowPassAmount,
                     enabled ? 0.4f : 0.0f);
        setParameter(processor, gp2::parameter::polyModFilterEnvelopeHighPassAmount,
                     enabled ? -0.3f : 0.0f);
        setParameter(processor, gp2::parameter::ampAttackSeconds, 0.001f);
        setParameter(processor, gp2::parameter::ampDecaySeconds, 0.001f);
        setParameter(processor, gp2::parameter::ampSustain, 1.0f);

        juce::MidiBuffer noteOn;
        noteOn.addEvent(juce::MidiMessage::noteOn(1, 57, 0.8f), 0);
        std::vector<float> samples;
        render(processor, blockSize, static_cast<int>(sampleRate * 0.16), noteOn, &samples);

        for (const auto sample : samples)
            require(std::isfinite(sample), "Poly Mod rendered non-finite audio");

        return samples;
    };

    const auto dry = renderPolyMod(false);
    const auto modulated = renderPolyMod(true);
    auto difference = 0.0;

    for (size_t index = 0; index < dry.size(); ++index)
        difference += std::abs(static_cast<double>(dry[index] - modulated[index]));

    require(difference > 5.0, "Poly Mod controls did not change oscillator or filter output");
}

void testM4PatchRoutes()
{
    constexpr auto sampleRate = 48000.0;
    constexpr auto blockSize = 128;
    const auto renderPatchedModulation = [](bool enabled)
    {
        gp2::PluginProcessor processor;
        processor.prepareToPlay(sampleRate, blockSize);
        setParameter(processor, gp2::parameter::outputGainDb, 0.0f);
        setParameter(processor, gp2::parameter::osc1Waveform, 2.0f);
        setParameter(processor, gp2::parameter::osc1LevelDb, -3.0f);
        setParameter(processor, gp2::parameter::filterCutoffHz, 750.0f);
        setParameter(processor, gp2::parameter::highPassCutoffHz, 220.0f);
        setParameter(processor, gp2::parameter::filterEnvelopeAmount, 0.0f);
        setParameter(processor, gp2::parameter::filterKeyTracking, 0.0f);
        setParameter(processor, gp2::parameter::auxEnvelopeAttackSeconds, 0.01f);
        setParameter(processor, gp2::parameter::auxEnvelopeDecaySeconds, 0.06f);
        setParameter(processor, gp2::parameter::auxEnvelopeLoop, 1.0f);
        setParameter(processor, gp2::parameter::voiceLfoRateHz, 6.0f);
        setParameter(processor, gp2::parameter::globalLfoRateHz, 4.0f);
        setParameter(processor, gp2::parameter::ampAttackSeconds, 0.001f);
        setParameter(processor, gp2::parameter::ampDecaySeconds, 0.001f);
        setParameter(processor, gp2::parameter::ampSustain, 1.0f);

        if (enabled)
        {
            require(processor.setPatchSlot(
                        0,
                        { true,
                          gp2::PatchPortId::auxiliaryEnvelope,
                          gp2::PatchPortId::highPassCutoff,
                          -0.5f,
                          gp2::PatchConnectionMode::additive }),
                    "Auxiliary-envelope patch route was rejected");
            require(processor.setPatchSlot(
                        1,
                        { true,
                          gp2::PatchPortId::voiceLfo,
                          gp2::PatchPortId::filterCutoff,
                          0.6f,
                          gp2::PatchConnectionMode::additive }),
                    "Voice-LFO patch route was rejected");
            require(processor.setPatchSlot(
                        2,
                        { true,
                          gp2::PatchPortId::globalLfo,
                          gp2::PatchPortId::oscillator1Shape,
                          0.5f,
                          gp2::PatchConnectionMode::additive }),
                    "Global-LFO patch route was rejected");
        }

        juce::MidiBuffer noteOn;
        noteOn.addEvent(juce::MidiMessage::noteOn(1, 60, 0.8f), 0);
        std::vector<float> samples;
        render(processor, blockSize, static_cast<int>(sampleRate * 0.18), noteOn, &samples);

        for (const auto sample : samples)
            require(std::isfinite(sample), "M4 patch route rendered non-finite audio");

        return samples;
    };

    const auto dry = renderPatchedModulation(false);
    const auto patched = renderPatchedModulation(true);
    auto difference = 0.0;

    for (size_t index = 0; index < dry.size(); ++index)
        difference += std::abs(static_cast<double>(dry[index] - patched[index]));

    require(difference > 5.0, "M4 patch routes did not modulate active voices");
}

void testPerformanceTools()
{
    constexpr auto sampleRate = 48000.0;
    constexpr auto blockSize = 128;
    gp2::PerformanceTools tools;
    tools.prepare(sampleRate);
    gp2::PerformanceToolSettings arpSettings;
    arpSettings.arpeggiatorEnabled = true;
    arpSettings.arpeggiatorDirection = gp2::ArpeggiatorDirection::upDown;
    arpSettings.arpeggiatorOctaves = 2;
    arpSettings.arpeggiatorGate = 0.5f;
    arpSettings.arpeggiatorSwing = 0.25f;

    juce::MidiBuffer heldNotes;
    heldNotes.addEvent(juce::MidiMessage::noteOn(1, 48, 0.8f), 0);
    heldNotes.addEvent(juce::MidiMessage::noteOn(1, 55, 0.8f), 0);
    heldNotes.addEvent(juce::MidiMessage::noteOn(1, 60, 0.8f), 0);
    juce::MidiBuffer generated;
    auto noteOnCount = 0;
    auto noteOffCount = 0;

    for (int block = 0; block < 160; ++block)
    {
        tools.process(block == 0 ? heldNotes : juce::MidiBuffer {}, generated, blockSize, nullptr, arpSettings);

        for (const auto metadata : generated)
        {
            noteOnCount += metadata.getMessage().isNoteOn() ? 1 : 0;
            noteOffCount += metadata.getMessage().isNoteOff() ? 1 : 0;
        }
    }

    require(noteOnCount >= 3 && noteOffCount >= 2,
            "Arpeggiator did not emit a clocked note-on/note-off sequence");

    const std::array<int, gp2::PerformanceTools::notesPerStep> chord { 48, 55, 60, 67 };
    require(tools.setStep(3, chord, 7.0f, -0.75f), "Sequencer step edit was rejected");
    const auto state = tools.createState();
    gp2::PerformanceTools restored;
    require(restored.restore(state), "Sequencer pattern state did not restore");
    require(restored.getStepNotes(3) == chord, "Sequencer chord data did not round trip");

    gp2::PerformanceToolSettings sequencerSettings;
    sequencerSettings.sequencerEnabled = true;
    sequencerSettings.sequencerLength = 4;
    juce::AudioPlayHead::PositionInfo playingPosition;
    playingPosition.setBpm(120.0);
    playingPosition.setPpqPosition(0.75);
    playingPosition.setIsPlaying(true);
    const auto frame = restored.process({}, generated, blockSize, &playingPosition, sequencerSettings);
    auto chordEvents = 0;

    for (const auto metadata : generated)
        chordEvents += metadata.getMessage().isNoteOn() ? 1 : 0;

    require(chordEvents == 4 && std::abs(frame.sequencerPitchSemitones - 7.0f) < 0.001f
                && std::abs(frame.sequencerFilterOctaves + 0.75f) < 0.001f,
            "Sequencer chord or modulation lanes did not play at the selected step");

    playingPosition.setPpqPosition(8.0);
    playingPosition.setBpm(90.0);
    restored.process({}, generated, blockSize, &playingPosition, sequencerSettings);
    playingPosition.setIsPlaying(false);
    restored.process({}, generated, blockSize, &playingPosition, sequencerSettings);

    for (const auto metadata : generated)
        require(! metadata.getMessage().isNoteOn(),
                "Sequencer emitted a new note while transport was stopped");
}

void testPerformanceProcessorIntegration()
{
    constexpr auto sampleRate = 48000.0;
    constexpr auto blockSize = 128;
    gp2::PluginProcessor processor;
    processor.prepareToPlay(sampleRate, blockSize);
    setParameter(processor, gp2::parameter::outputGainDb, 0.0f);
    setParameter(processor, gp2::parameter::osc1LevelDb, -6.0f);
    setParameter(processor, gp2::parameter::filterEnvelopeAmount, 0.0f);
    setParameter(processor, gp2::parameter::ampAttackSeconds, 0.001f);
    setParameter(processor, gp2::parameter::ampDecaySeconds, 0.001f);
    setParameter(processor, gp2::parameter::ampSustain, 1.0f);
    setParameter(processor, gp2::parameter::arpeggiatorEnabled, 1.0f);
    setParameter(processor, gp2::parameter::arpeggiatorOctaves, 2.0f);
    setParameter(processor, gp2::parameter::arpeggiatorGate, 0.5f);

    juce::MidiBuffer chord;
    chord.addEvent(juce::MidiMessage::noteOn(1, 48, 0.8f), 0);
    chord.addEvent(juce::MidiMessage::noteOn(1, 55, 0.8f), 0);
    chord.addEvent(juce::MidiMessage::noteOn(1, 60, 0.8f), 0);
    std::vector<float> arpeggiated;
    render(processor, blockSize, static_cast<int>(sampleRate * 0.45), chord, &arpeggiated);
    require(getRms(arpeggiated) > 0.001f, "Arpeggiator did not drive the voice engine");

    gp2::PluginProcessor sequencerProcessor;
    sequencerProcessor.prepareToPlay(sampleRate, blockSize);
    setParameter(sequencerProcessor, gp2::parameter::outputGainDb, 0.0f);
    setParameter(sequencerProcessor, gp2::parameter::osc1LevelDb, -6.0f);
    setParameter(sequencerProcessor, gp2::parameter::filterEnvelopeAmount, 0.0f);
    setParameter(sequencerProcessor, gp2::parameter::ampAttackSeconds, 0.001f);
    setParameter(sequencerProcessor, gp2::parameter::ampDecaySeconds, 0.001f);
    setParameter(sequencerProcessor, gp2::parameter::ampSustain, 1.0f);
    setParameter(sequencerProcessor, gp2::parameter::sequencerEnabled, 1.0f);
    juce::MidiBuffer emptyMidi;
    std::vector<float> sequenced;
    render(sequencerProcessor, blockSize, static_cast<int>(sampleRate * 0.18), emptyMidi, &sequenced);
    require(getRms(sequenced) > 0.001f, "Sequencer did not drive the voice engine offline");
}

void testEffectsAndOutputProtection()
{
    constexpr auto sampleRate = 48000.0;
    constexpr auto blockSize = 256;
    gp2::EffectsProcessor effects;
    effects.prepare(sampleRate, blockSize);
    juce::AudioBuffer<float> buffer(2, blockSize);

    for (int sample = 0; sample < blockSize; ++sample)
    {
        const auto value = 0.25f * std::sin(juce::MathConstants<float>::twoPi
                                             * 220.0f * static_cast<float>(sample) / static_cast<float>(sampleRate));
        buffer.setSample(0, sample, value);
        buffer.setSample(1, sample, value);
    }

    const auto dry = buffer;
    gp2::EffectsSettings settings;
    settings.chorusEnabled = true;
    settings.chorusMix = 0.55f;
    settings.chorusRateHz = 1.2f;
    settings.chorusDepth = 0.75f;
    settings.delayEnabled = true;
    settings.delayMix = 0.45f;
    settings.delayTimeSeconds = 0.03f;
    settings.delayFeedback = 0.65f;
    settings.delayTone = 0.5f;
    settings.reverbEnabled = true;
    settings.reverbMix = 0.35f;
    settings.reverbTime = 0.72f;
    settings.reverbTone = 0.65f;
    settings.outputDrive = 6.0f;
    settings.outputCeilingDb = -3.0f;
    const auto meter = effects.process(buffer, settings);
    effects.processMasterBus(buffer, settings.outputCeilingDb);
    auto difference = 0.0;

    for (int channel = 0; channel < 2; ++channel)
        for (int sample = 0; sample < blockSize; ++sample)
        {
            const auto output = buffer.getSample(channel, sample);
            require(std::isfinite(output) && std::abs(output) <= 0.708f,
                    "Effects output exceeded soft-protection ceiling");
            difference += std::abs(output - dry.getSample(channel, sample));
        }

    require(difference > 1.0 && meter.peak > 0.01f && meter.rms > 0.001f,
            "Effects chain did not alter audio or report output metering");

    auto tailPeak = 0.0f;

    for (int block = 0; block < 8; ++block)
    {
        buffer.clear();
        effects.process(buffer, settings);
        tailPeak = juce::jmax(tailPeak, getPeak(buffer));
    }

    require(tailPeak > 0.0001f, "Delay/reverb tail did not continue after input stopped");

    effects.reset();
    buffer = dry;
    gp2::EffectsSettings bypassed;
    const auto bypassMeter = effects.process(buffer, bypassed);
    require(std::abs(buffer.getSample(0, 20) - dry.getSample(0, 20)) < 0.0001f
                && bypassMeter.peak > 0.01f,
            "Bypassed effects changed the dry signal");

    gp2::EffectsProcessor unpatchedEffects;
    gp2::EffectsProcessor patchedEffects;
    unpatchedEffects.prepare(sampleRate, 1024);
    patchedEffects.prepare(sampleRate, 1024);
    juce::AudioBuffer<float> unpatchedBuffer(2, 1024);
    for (int sample = 0; sample < unpatchedBuffer.getNumSamples(); ++sample)
    {
        const auto value = 0.22f * std::sin(juce::MathConstants<float>::twoPi * 170.0f
                                             * static_cast<float>(sample) / static_cast<float>(sampleRate));
        unpatchedBuffer.setSample(0, sample, value);
        unpatchedBuffer.setSample(1, sample, value);
    }
    auto patchedBuffer = unpatchedBuffer;
    gp2::EffectsSettings modulationSettings;
    modulationSettings.chorusEnabled = true;
    modulationSettings.chorusMix = 0.22f;
    modulationSettings.chorusDepth = 0.7f;
    auto patchedSettings = modulationSettings;
    patchedSettings.globalLfoPhase = 0.25f;
    patchedSettings.globalLfoPatchAmounts[0] = 1.0f;
    unpatchedEffects.process(unpatchedBuffer, modulationSettings);
    patchedEffects.process(patchedBuffer, patchedSettings);
    auto modulationDifference = 0.0;
    for (int sample = 0; sample < patchedBuffer.getNumSamples(); ++sample)
        modulationDifference += std::abs(patchedBuffer.getSample(0, sample)
                                         - unpatchedBuffer.getSample(0, sample));
    require(modulationDifference > 0.5, "Patched effect modulation did not alter the effect output");

    gp2::EffectsProcessor monoChorus;
    monoChorus.prepare(sampleRate, 2048);
    juce::AudioBuffer<float> monoBuffer(1, 2048);
    monoBuffer.clear();
    monoBuffer.setSample(0, 0, 0.8f);
    gp2::EffectsSettings chorusOnly;
    chorusOnly.chorusEnabled = true;
    chorusOnly.chorusMix = 1.0f;
    chorusOnly.chorusDepth = 0.0f;
    monoChorus.process(monoBuffer, chorusOnly);
    // The three chorus voices split the impulse across fractional taps, so a
    // single output sample carries roughly weight x Hermite-kernel energy.
    require(monoBuffer.getMagnitude(0, 300, monoBuffer.getNumSamples() - 300) > 0.18f,
            "Mono chorus memory did not advance");

    gp2::EffectsProcessor monoDelay;
    monoDelay.prepare(sampleRate, 2048);
    monoBuffer.clear();
    monoBuffer.setSample(0, 0, 0.8f);
    gp2::EffectsSettings delayOnly;
    delayOnly.delayEnabled = true;
    delayOnly.delayMix = 1.0f;
    delayOnly.delayTimeSeconds = 0.03f;
    delayOnly.delayFeedback = 0.0f;
    monoDelay.process(monoBuffer, delayOnly);
    require(monoBuffer.getMagnitude(0, 1200, monoBuffer.getNumSamples() - 1200) > 0.5f,
            "Mono delay memory did not advance");
}

void testEffectUserPath()
{
    constexpr auto sampleRate = 48000.0;
    constexpr auto blockSize = 256;
    constexpr auto renderSamples = static_cast<int>(sampleRate * 0.55);
    gp2::PluginProcessor defaults;
    require(defaults.getParameters().getRawParameterValue(gp2::parameter::chorusEnabled)->load()
                    < 0.5f
                && defaults.getParameters().getRawParameterValue(gp2::parameter::delayEnabled)->load()
                       < 0.5f
                && defaults.getParameters().getRawParameterValue(gp2::parameter::reverbEnabled)->load()
                       < 0.5f,
            "Effects must remain bypassed by default");
    require(defaults.getParameters().getRawParameterValue(gp2::parameter::chorusMix)->load() > 0.1f
                && defaults.getParameters().getRawParameterValue(gp2::parameter::delayMix)->load() > 0.1f
                && defaults.getParameters().getRawParameterValue(gp2::parameter::reverbMix)->load() > 0.1f,
            "Effect mix defaults must be immediately audible when enabled");

    const auto renderInit = [](const char* enabledParameter,
                               gp2::PatchPortId patchDestination)
    {
        gp2::PluginProcessor processor;
        processor.prepareToPlay(sampleRate, blockSize);
        require(processor.applyFactoryPreset(0), "Init preset was not applied for effect rendering");
        setParameter(processor, gp2::parameter::outputGainDb, 0.0f);
        setParameter(processor, gp2::parameter::voiceDriftCents, 0.0f);
        setParameter(processor, gp2::parameter::voicePanSpread, 0.0f);
        setParameter(processor, gp2::parameter::filterEnvelopeAmount, 0.0f);
        setParameter(processor, gp2::parameter::ampAttackSeconds, 0.001f);
        setParameter(processor, gp2::parameter::ampDecaySeconds, 0.001f);
        setParameter(processor, gp2::parameter::ampSustain, 1.0f);

        if (enabledParameter != nullptr)
            setParameter(processor, enabledParameter, 1.0f);

        if (patchDestination != gp2::PatchPortId::count)
        {
            const gp2::PatchSlot patch { true,
                                         gp2::PatchPortId::globalLfo,
                                         patchDestination,
                                         0.65f,
                                         gp2::PatchConnectionMode::additive };
            require(processor.setPatchSlot(0, patch), "Effect patch route was rejected");
        }

        juce::MidiBuffer midi;
        midi.addEvent(juce::MidiMessage::noteOn(1, 60, 0.8f), 0);
        std::vector<float> rendered;
        render(processor, blockSize, renderSamples, midi, &rendered);
        return rendered;
    };

    const auto meanDifference = [](const std::vector<float>& first,
                                   const std::vector<float>& second)
    {
        require(first.size() == second.size() && ! first.empty(), "Effect renders are incomparable");
        auto difference = 0.0;
        for (size_t index = 0; index < first.size(); ++index)
            difference += std::abs(first[index] - second[index]);
        return difference / static_cast<double>(first.size());
    };

    const auto dry = renderInit(nullptr, gp2::PatchPortId::count);
    require(meanDifference(dry, renderInit(gp2::parameter::chorusEnabled,
                                           gp2::PatchPortId::count)) > 0.001,
            "Enabling chorus from Init remained dry");
    require(meanDifference(dry, renderInit(gp2::parameter::delayEnabled,
                                           gp2::PatchPortId::count)) > 0.001,
            "Enabling delay from Init remained dry");
    require(meanDifference(dry, renderInit(gp2::parameter::reverbEnabled,
                                           gp2::PatchPortId::count)) > 0.001,
            "Enabling reverb from Init remained dry");
    require(meanDifference(dry, renderInit(nullptr, gp2::PatchPortId::chorusDepth)) > 0.001,
            "A chorus patch did not make the effect audible");
    require(meanDifference(dry, renderInit(nullptr, gp2::PatchPortId::delayTime)) > 0.001,
            "A delay patch did not make the effect audible");
    require(meanDifference(dry, renderInit(nullptr, gp2::PatchPortId::reverbTime)) > 0.001,
            "A reverb patch did not make the effect audible");

    gp2::PluginProcessor metered;
    metered.prepareToPlay(sampleRate, 512);
    setParameter(metered, gp2::parameter::outputGainDb, -60.0f);
    juce::MidiBuffer midi;
    midi.addEvent(juce::MidiMessage::noteOn(1, 60, 0.8f), 0);
    juce::AudioBuffer<float> meteredBuffer(2, 512);
    metered.processBlock(meteredBuffer, midi);
    require(std::abs(metered.getOutputMeter().peak - getPeak(meteredBuffer)) < 0.000001f,
            "Output meter does not reflect post-gain audio");
}

void testLookAheadLimiter()
{
    constexpr auto sampleRate = 48000.0;
    constexpr auto blockSize = 512;
    constexpr auto ceilingDb = -1.0f;
    const auto ceiling = juce::Decibels::decibelsToGain(ceilingDb);
    gp2::EffectsProcessor effects;
    effects.prepare(sampleRate, blockSize);
    const auto latency = effects.getLatencySamples();
    require(latency == juce::roundToInt(0.002 * sampleRate),
            "Look-ahead limiter latency is not two milliseconds");

    // A quiet sine carrying one +6 dB single-sample spike: the look-ahead
    // limiter must duck the audio BEFORE the spike reaches the output, and
    // the spike itself must land at the ceiling instead of clipping past it.
    constexpr auto totalSamples = static_cast<int>(sampleRate * 0.5);
    constexpr auto spikePosition = static_cast<int>(sampleRate * 0.25);
    std::vector<float> output;
    output.reserve(static_cast<size_t>(totalSamples));
    juce::AudioBuffer<float> buffer(2, blockSize);
    auto processed = 0;

    while (processed < totalSamples)
    {
        for (int sample = 0; sample < blockSize; ++sample)
        {
            const auto position = processed + sample;
            auto value = 0.25f * static_cast<float>(
                std::sin(juce::MathConstants<double>::twoPi * 1000.0 * position / sampleRate));
            if (position == spikePosition)
                value = 2.0f;
            buffer.setSample(0, sample, value);
            buffer.setSample(1, sample, value);
        }
        effects.processMasterBus(buffer, ceilingDb);

        for (int sample = 0; sample < blockSize; ++sample)
        {
            const auto value = buffer.getSample(0, sample);
            require(std::abs(value) <= ceiling + 0.0001f,
                    "Limiter output exceeded the configured ceiling");
            output.push_back(value);
        }
        processed += blockSize;
    }

    auto peakIndex = 0;
    auto peakValue = 0.0f;
    for (int index = spikePosition; index < spikePosition + 2 * latency; ++index)
        if (std::abs(output[static_cast<size_t>(index)]) > peakValue)
        {
            peakValue = std::abs(output[static_cast<size_t>(index)]);
            peakIndex = index;
        }

    require(std::abs(peakIndex - (spikePosition + latency)) <= 2,
            "Limiter does not delay the signal by its reported latency");
    require(peakValue > ceiling * 0.7f && peakValue <= ceiling + 0.0001f,
            "Spike did not arrive limited at the ceiling");

    const auto meanAbs = [&output](int start, int length)
    {
        auto sum = 0.0;
        for (int index = start; index < start + length; ++index)
            sum += std::abs(output[static_cast<size_t>(index)]);
        return sum / length;
    };
    const auto duckedWindow = meanAbs(peakIndex - 80, 56);
    const auto referenceWindow = meanAbs(peakIndex - 4800, 56);
    require(duckedWindow < referenceWindow * 0.9,
            "Limiter shows no pre-emptive gain reduction before the transient");
}

void renderReverbTail(std::vector<float>& tail, float time, float tone)
{
    constexpr auto sampleRate = 48000.0;
    constexpr auto blockSize = 512;
    gp2::EffectsProcessor effects;
    effects.prepare(sampleRate, blockSize);
    gp2::EffectsSettings settings;
    settings.reverbEnabled = true;
    settings.reverbMix = 0.85f;
    settings.reverbTime = time;
    settings.reverbTone = tone;

    const auto totalSamples = static_cast<int>(sampleRate * 8.2);
    tail.clear();
    tail.reserve(static_cast<size_t>(totalSamples));
    juce::AudioBuffer<float> buffer(2, blockSize);
    auto processed = 0;

    while (processed < totalSamples)
    {
        buffer.clear();
        if (processed == 0)
        {
            buffer.setSample(0, 0, 1.0f);
            buffer.setSample(1, 0, 1.0f);
        }
        effects.process(buffer, settings);
        for (int sample = 0; sample < blockSize; ++sample)
            tail.push_back(buffer.getSample(0, sample));
        processed += blockSize;
    }
}

void testPlateReverbTail()
{
    constexpr auto sampleRate = 48000.0;
    std::vector<float> tail;
    renderReverbTail(tail, 0.9f, 0.65f);

    const auto windowRms = [&tail](double startSeconds, double lengthSeconds)
    {
        const auto start = static_cast<size_t>(startSeconds * sampleRate);
        const auto length = static_cast<size_t>(lengthSeconds * sampleRate);
        auto sum = 0.0;
        for (size_t index = start; index < juce::jmin(start + length, tail.size()); ++index)
        {
            require(std::isfinite(tail[index]), "Reverb tail produced a non-finite sample");
            sum += static_cast<double>(tail[index]) * tail[index];
        }
        return std::sqrt(sum / static_cast<double>(length));
    };

    const auto early = windowRms(0.1, 1.0);
    const auto middle = windowRms(3.0, 1.0);
    const auto late = windowRms(5.0, 1.0);
    const auto end = windowRms(7.5, 0.6);
    require(early > 0.0005, "Plate reverb produced no early energy");
    require(middle > early * 0.001, "Plate reverb tail vanished before three seconds");
    require(late < middle, "Plate reverb tail is not decaying");
    require(end < early * 0.01, "Plate reverb tail persists past the published maximum");
}

void testReverbToneDarkens()
{
    std::vector<float> brightTail;
    std::vector<float> darkTail;
    renderReverbTail(brightTail, 0.7f, 0.95f);
    renderReverbTail(darkTail, 0.7f, 0.15f);

    // First-difference energy is a cheap proxy for high-frequency content.
    const auto highBandEnergy = [](const std::vector<float>& tail)
    {
        constexpr auto start = static_cast<size_t>(48000.0 * 0.5);
        constexpr auto end = static_cast<size_t>(48000.0 * 1.5);
        auto sum = 0.0;
        for (size_t index = start + 1; index < juce::jmin(end, tail.size()); ++index)
        {
            const auto difference = tail[index] - tail[index - 1];
            sum += static_cast<double>(difference) * difference;
        }
        return sum;
    };

    const auto bright = highBandEnergy(brightTail);
    const auto dark = highBandEnergy(darkTail);
    require(bright > 0.0 && dark > 0.0, "Reverb tone comparison rendered silence");
    require(bright > dark * 1.5, "Reverb tone control does not darken the tail");
}

void testFactoryPresets()
{
    gp2::PluginProcessor processor;
    const auto value = [&processor](const char* id)
    {
        const auto* raw = processor.getParameters().getRawParameterValue(id);
        require(raw != nullptr, "Factory preset parameter is missing");
        return raw->load();
    };
    const auto requireValue = [&value](const char* id,
                                       float expected,
                                       float tolerance = 0.001f)
    {
        require(std::abs(value(id) - expected) <= tolerance,
                "Expanded factory preset recipe changed");
    };

    require(processor.getFactoryPresetName(0) == "Init"
                && processor.getFactoryPresetName(1) == "Thick Bass"
                && processor.getFactoryPresetName(3) == "Acid Bass"
                && processor.getFactoryPresetName(12) == "Sync Lead"
                && processor.getFactoryPresetName(
                       gp2::PluginProcessor::factoryPresetCount - 1) == "Laser Zap"
                && processor.getFactoryPresetName(
                       gp2::PluginProcessor::factoryPresetCount).isEmpty(),
            "Factory preset catalogue is invalid");
    require(processor.getFactoryPresetCategory(-1).isEmpty()
                && processor.getFactoryPresetCategory(
                       gp2::PluginProcessor::factoryPresetCount).isEmpty(),
            "Invalid factory preset category was exposed");
    require(processor.getFactoryPresetCategory(0) == "Utility"
                && processor.getFactoryPresetCategory(1) == "Bass"
                && processor.getFactoryPresetCategory(9) == "Lead"
                && processor.getFactoryPresetCategory(17) == "Pad"
                && processor.getFactoryPresetCategory(22) == "Keys"
                && processor.getFactoryPresetCategory(27) == "Arp / Seq"
                && processor.getFactoryPresetCategory(28) == "FX",
            "Factory preset category boundaries changed");
    require(processor.getNumPrograms() == gp2::PluginProcessor::factoryPresetCount,
            "Factory presets are not exposed as host programs");
    require(! processor.applyFactoryPreset(-1)
                && ! processor.applyFactoryPreset(gp2::PluginProcessor::factoryPresetCount),
            "Invalid factory preset index was accepted");
    require(processor.applyFactoryPreset(13), "Factory preset was not applied");
    require(processor.getParameters().getRawParameterValue(gp2::parameter::delayEnabled)->load() > 0.5f
                && processor.getParameters().getRawParameterValue(gp2::parameter::reverbEnabled)->load() > 0.5f,
            "Factory effects preset did not configure its effects");
    require(processor.applyFactoryPreset(0), "Init factory preset was not applied");
    require(processor.getParameters().getRawParameterValue(gp2::parameter::delayEnabled)->load() < 0.5f
                && processor.getParameters().getRawParameterValue(gp2::parameter::reverbEnabled)->load() < 0.5f,
            "Init factory preset did not restore dry effects defaults");
    processor.setCurrentProgram(27);
    require(processor.getCurrentProgram() == 27
                && processor.getParameters().getRawParameterValue(gp2::parameter::arpeggiatorEnabled)->load()
                       > 0.5f
                && processor.getParameters().getRawParameterValue(gp2::parameter::sequencerEnabled)->load()
                       < 0.5f,
            "Host program selection did not apply the factory preset");
    require(processor.applyFactoryPreset(3) && processor.getPatchSlot(0).active,
            "Patched factory preset did not restore its cable configuration");

    require(processor.applyFactoryPreset(3), "Acid Bass was not applied");
    requireValue(gp2::parameter::osc1Waveform, 2.0f);
    requireValue(gp2::parameter::osc1PulseWidth, 0.17f);
    requireValue(gp2::parameter::voicePlayMode, 1.0f);
    requireValue(gp2::parameter::voiceGlideSeconds, 0.06f);
    requireValue(gp2::parameter::filterCutoffHz, 150.0f, 0.5f);
    requireValue(gp2::parameter::filterResonance, 0.72f);
    require(processor.getPatchSlot(0).source == gp2::PatchPortId::modWheel
                && processor.getPatchSlot(0).destination == gp2::PatchPortId::filterCutoff,
            "Acid Bass patch recipe changed");

    require(processor.applyFactoryPreset(12), "Sync Lead was not applied");
    requireValue(gp2::parameter::osc2HardSync, 1.0f);
    requireValue(gp2::parameter::osc1LevelDb, -60.0f);
    require(processor.getPatchSlot(0).source == gp2::PatchPortId::filterEnvelope
                && processor.getPatchSlot(0).destination == gp2::PatchPortId::oscillator1Pitch
                && processor.getPatchSlot(0).amount < 0.0f,
            "Sync Lead patch recipe changed");

    require(processor.applyFactoryPreset(17), "Ethereal Pad was not applied");
    requireValue(gp2::parameter::ampAttackSeconds, 0.6f);
    requireValue(gp2::parameter::chorusEnabled, 1.0f);
    requireValue(gp2::parameter::reverbEnabled, 1.0f);
    requireValue(gp2::parameter::voicePanSpread, 0.9f);
    require(processor.getPatchSlot(0).source == gp2::PatchPortId::globalLfo
                && processor.getPatchSlot(0).destination == gp2::PatchPortId::filterCutoff,
            "Ethereal Pad patch recipe changed");

    require(processor.applyFactoryPreset(27), "Moroder Sequence was not applied");
    requireValue(gp2::parameter::arpeggiatorEnabled, 1.0f);
    requireValue(gp2::parameter::arpeggiatorOctaves, 2.0f);
    requireValue(gp2::parameter::delayEnabled, 1.0f);
    requireValue(gp2::parameter::voicePlayMode, 1.0f);

    require(processor.applyFactoryPreset(30), "Laser Zap was not applied");
    requireValue(gp2::parameter::auxEnvelopeLoop, 1.0f);
    requireValue(gp2::parameter::ampSustain, 0.0f);
    require(processor.getPatchSlot(0).source == gp2::PatchPortId::auxiliaryEnvelope
                && processor.getPatchSlot(0).destination == gp2::PatchPortId::oscillator1Pitch
                && processor.getPatchSlot(0).amount < 0.0f,
            "Laser Zap patch recipe changed");

    auto patchedPresetCount = 0;
    auto luskiiPresetCount = 0;
    std::set<std::string> names;
    std::set<std::string> categories;
    std::set<std::vector<int>> fingerprints;
    std::vector<std::vector<int>> orderedFingerprints;
    for (int index = 0; index < gp2::PluginProcessor::factoryPresetCount; ++index)
    {
        require(processor.applyFactoryPreset(index), "Expanded factory preset was not applied");
        const auto name = processor.getFactoryPresetName(index);
        const auto category = processor.getFactoryPresetCategory(index);
        require(name.isNotEmpty() && category.isNotEmpty(),
                "Factory preset metadata is incomplete");
        names.insert(name.toLowerCase().toStdString());
        categories.insert(category.toStdString());
        if (name.containsIgnoreCase("Luskii"))
            ++luskiiPresetCount;
        require(value(gp2::parameter::sequencerEnabled) < 0.5f,
                "A factory preset enabled the removed legacy sequencer");

        std::vector<int> fingerprint;
        for (const auto* parameter : static_cast<juce::AudioProcessor&>(processor).getParameters())
            fingerprint.push_back(juce::roundToInt(parameter->getValue() * 10000.0f));
        auto presetHasPatch = false;
        for (int slot = 0; slot < gp2::PatchSlotBank::maximumSlots; ++slot)
        {
            const auto patch = processor.getPatchSlot(slot);
            if (patch.active)
            {
                presetHasPatch = true;
                require(gp2::PatchSlotBank::isValid(patch),
                        "Factory preset contains an invalid patch cable");
            }
            fingerprint.push_back(patch.active ? 1 : 0);
            fingerprint.push_back(static_cast<int>(patch.source));
            fingerprint.push_back(static_cast<int>(patch.destination));
            fingerprint.push_back(static_cast<int>(patch.mode));
            fingerprint.push_back(juce::roundToInt(patch.amount * 1000.0f));
        }
        if (presetHasPatch)
            ++patchedPresetCount;
        fingerprints.insert(fingerprint);
        orderedFingerprints.push_back(std::move(fingerprint));
    }
    require(names.size() == static_cast<size_t>(gp2::PluginProcessor::factoryPresetCount),
            "Factory preset names are not unique when compared case-insensitively");
    require(fingerprints.size() == static_cast<size_t>(gp2::PluginProcessor::factoryPresetCount),
            "Factory presets contain duplicate parameter and patch recipes");
    require(categories.size() >= 7, "Factory preset category coverage is too narrow");
    juce::ignoreUnused(luskiiPresetCount);
    require(patchedPresetCount >= 18,
            "Too few factory presets demonstrate the patch-cable system");

    for (int index = 1; index < gp2::PluginProcessor::factoryPresetCount; ++index)
    {
        auto minimumDifferenceCount = std::numeric_limits<int>::max();
        const auto& candidate = orderedFingerprints[static_cast<size_t>(index)];
        for (int comparison = 0; comparison < index; ++comparison)
        {
            const auto& existing = orderedFingerprints[static_cast<size_t>(comparison)];
            auto differenceCount = 0;
            for (size_t valIndex = 0; valIndex < candidate.size(); ++valIndex)
                if (candidate[valIndex] != existing[valIndex])
                    ++differenceCount;
            minimumDifferenceCount = juce::jmin(minimumDifferenceCount, differenceCount);
        }
        require(minimumDifferenceCount >= 6,
                "A new factory preset is only a cosmetic variation of an existing recipe");
    }
}

void testFactoryPresetAudibility()
{
    constexpr auto sampleRate = 48000.0;
    constexpr auto blockSize = 128;
    constexpr auto renderSamples = static_cast<int>(sampleRate * 0.45);

    for (int index = 0; index < gp2::PluginProcessor::factoryPresetCount; ++index)
    {
        gp2::PluginProcessor processor;
        processor.prepareToPlay(sampleRate, blockSize);
        require(processor.applyFactoryPreset(index), "Factory preset could not be rendered");
        juce::MidiBuffer chord;
        chord.addEvent(juce::MidiMessage::noteOn(1, 48, 0.82f), 0);
        chord.addEvent(juce::MidiMessage::noteOn(1, 55, 0.78f), 0);
        chord.addEvent(juce::MidiMessage::noteOn(1, 60, 0.86f), 0);
        std::vector<float> samples;
        render(processor, blockSize, renderSamples, chord, &samples);

        auto peak = 0.0f;
        for (const auto sample : samples)
        {
            require(std::isfinite(sample), "Factory preset rendered non-finite audio");
            peak = juce::jmax(peak, std::abs(sample));
        }
        require(peak > 0.00002f && getRms(samples) > 0.000005f,
                "Factory preset is effectively silent");
        require(peak <= 1.01f, "Factory preset exceeded the protected output range");
    }
}

void testPatchAutomationAndUndo()
{
    constexpr auto sampleRate = 48000.0;
    constexpr auto blockSize = 128;
    const auto renderPatchDepth = [](float depth)
    {
        gp2::PluginProcessor processor;
        processor.prepareToPlay(sampleRate, blockSize);
        setParameter(processor, gp2::parameter::outputGainDb, 0.0f);
        setParameter(processor, gp2::parameter::osc1Waveform, 1.0f);
        setParameter(processor, gp2::parameter::osc1LevelDb, -3.0f);
        setParameter(processor, gp2::parameter::filterCutoffHz, 180.0f);
        setParameter(processor, gp2::parameter::filterEnvelopeAmount, 0.0f);
        setParameter(processor, gp2::parameter::filterKeyTracking, 0.0f);
        setParameter(processor, gp2::parameter::filterAttackSeconds, 0.001f);
        setParameter(processor, gp2::parameter::filterDecaySeconds, 0.001f);
        setParameter(processor, gp2::parameter::filterSustain, 1.0f);
        setParameter(processor, gp2::parameter::ampAttackSeconds, 0.001f);
        setParameter(processor, gp2::parameter::ampDecaySeconds, 0.001f);
        setParameter(processor, gp2::parameter::ampSustain, 1.0f);

        const gp2::PatchSlot patch { true,
                                     gp2::PatchPortId::filterEnvelope,
                                     gp2::PatchPortId::filterCutoff,
                                     0.0f,
                                     gp2::PatchConnectionMode::additive };
        require(processor.setPatchSlot(7, patch), "Automated patch slot was rejected");
        setParameter(processor, gp2::parameter::patchSlotAmountId(7), depth);

        juce::MidiBuffer noteOn;
        noteOn.addEvent(juce::MidiMessage::noteOn(1, 81, 1.0f), 0);
        std::vector<float> samples;
        render(processor, blockSize, static_cast<int>(sampleRate * 0.16), noteOn, &samples);
        return getRms(samples);
    };

    const auto noAutomation = renderPatchDepth(0.0f);
    const auto automated = renderPatchDepth(1.0f);
    require(automated > noAutomation * 1.3f,
            "Host automation did not update the active patch-slot depth");

    gp2::PluginProcessor processor;
    const gp2::PatchSlot patch { true,
                                 gp2::PatchPortId::modWheel,
                                 gp2::PatchPortId::filterCutoff,
                                 0.5f,
                                 gp2::PatchConnectionMode::additive };
    require(processor.setPatchSlotWithUndo(2, patch), "Undoable patch edit was rejected");
    require(processor.getPatchSlots()[2].active, "Undoable patch edit was not applied");
    require(processor.undoLastPatchEdit(), "Patch edit could not be undone");
    require(! processor.getPatchSlots()[2].active, "Undo did not restore the previous patch slot");
    require(processor.redoLastPatchEdit(), "Patch edit could not be redone");
    require(processor.getPatchSlots()[2].active, "Redo did not restore the patch slot");
}

void testStateRoundTripAndRejection()
{
    gp2::PluginProcessor source;
    require(source.applyFactoryPreset(13), "State source preset was not applied");
    source.getParameters().state.setProperty(
        gp2::ui_motion::stateProperty,
        static_cast<int>(gp2::ui_motion::Level::reduced),
        nullptr);
    auto* sourceParameter = source.getParameters().getParameter(gp2::parameter::outputGainDb);
    sourceParameter->setValueNotifyingHost(sourceParameter->convertTo0to1(-6.0f));
    setParameter(source, gp2::parameter::voicePlayMode, 3.0f);
    setParameter(source, gp2::parameter::voiceGlideSeconds, 0.42f);
    const gp2::PatchSlot validPatch { true,
                                      gp2::PatchPortId::modWheel,
                                      gp2::PatchPortId::filterCutoff,
                                      -0.75f,
                                      gp2::PatchConnectionMode::additive };
    require(source.setPatchSlot(4, validPatch), "Valid patch slot was rejected");

    const gp2::PatchSlot invalidPatch { true,
                                        gp2::PatchPortId::noteGate,
                                        gp2::PatchPortId::filterCutoff,
                                        0.25f,
                                        gp2::PatchConnectionMode::additive };
    require(! source.setPatchSlot(5, invalidPatch), "Invalid patch slot was accepted");

    const std::array<int, gp2::PerformanceTools::notesPerStep> savedSequenceChord { 48, 55, 60, 67 };
    require(source.setSequencerStep(11, savedSequenceChord, 5.5f, -0.5f),
            "Valid sequencer step was rejected");

    juce::MemoryBlock state;
    source.getStateInformation(state);

    gp2::PluginProcessor restored;
    restored.setStateInformation(state.getData(), static_cast<int>(state.getSize()));
    require(restored.getCurrentProgram() == 13
                && restored.getProgramName(restored.getCurrentProgram()) == "Blade Runner Lead",
            "State did not restore the selected factory program");
    const auto restoredGain = restored.getParameters().getRawParameterValue(
        gp2::parameter::outputGainDb)->load();
    require(std::abs(restoredGain + 6.0f) < 0.001f, "State did not restore output gain");
    require(juce::approximatelyEqual(restored.getParameters().getRawParameterValue(
                                         gp2::parameter::voicePlayMode)->load(),
                                     3.0f),
            "State did not restore play mode");
    require(std::abs(restored.getParameters().getRawParameterValue(
                         gp2::parameter::voiceGlideSeconds)->load()
                     - 0.42f)
                < 0.002f,
            "State did not restore glide time");
    const auto restoredPatches = restored.getPatchSlots();
    require(restoredPatches[4].active && restoredPatches[4].source == validPatch.source
                && restoredPatches[4].destination == validPatch.destination
                && std::abs(restoredPatches[4].amount - validPatch.amount) < 0.001f
                && restoredPatches[4].mode == validPatch.mode,
            "State did not restore patch slot");
    require(std::abs(restored.getParameters().getRawParameterValue(
                         gp2::parameter::patchSlotAmountId(4))->load()
                     - validPatch.amount)
                < 0.001f,
            "State did not restore patch amount automation");
    require(! restoredPatches[5].active, "Rejected patch slot changed patch state");
    require(restored.getSequencerStepNotes(11) == savedSequenceChord,
            "State did not restore sequencer chord data");
    require(gp2::ui_motion::sanitizeLevel(static_cast<int>(
                restored.getParameters().state.getProperty(
                    gp2::ui_motion::stateProperty,
                    static_cast<int>(gp2::ui_motion::Level::full))))
                == gp2::ui_motion::Level::reduced,
            "State did not restore the non-automatable UI motion preference");

    auto* restoredParameter = restored.getParameters().getParameter(gp2::parameter::outputGainDb);
    restoredParameter->setValueNotifyingHost(restoredParameter->convertTo0to1(-24.0f));
    const auto beforeInvalidState = restored.getParameters().getRawParameterValue(
        gp2::parameter::outputGainDb)->load();

    const std::array<std::byte, 4> corruptState {};
    restored.setStateInformation(corruptState.data(), static_cast<int>(corruptState.size()));
    require(juce::approximatelyEqual(restored.getParameters().getRawParameterValue(
                                         gp2::parameter::outputGainDb)->load(),
                                     beforeInvalidState),
            "Corrupt state altered parameters");

    juce::ValueTree futureState(gp2::parameter::stateRoot);
    futureState.setProperty(gp2::parameter::schemaVersion,
                            gp2::parameter::currentStateSchemaVersion + 1,
                            nullptr);
    futureState.setProperty(gp2::parameter::outputGainDb, -1.0f, nullptr);
    juce::MemoryBlock futureData;
    juce::MemoryOutputStream futureStream(futureData, false);
    futureState.writeToStream(futureStream);
    restored.setStateInformation(futureData.getData(), static_cast<int>(futureData.getSize()));
    require(juce::approximatelyEqual(restored.getParameters().getRawParameterValue(
                                         gp2::parameter::outputGainDb)->load(),
                                     beforeInvalidState),
            "Future state altered parameters");

    auto malformedState = juce::ValueTree::readFromData(state.getData(), state.getSize());
    auto malformedSlots = malformedState.getChildWithName(gp2::parameter::patchSlots);
    malformedSlots.getChild(4).setProperty("source", "source.invalid", nullptr);
    juce::MemoryBlock malformedData;
    juce::MemoryOutputStream malformedStream(malformedData, false);
    malformedState.writeToStream(malformedStream);
    restored.setStateInformation(malformedData.getData(), static_cast<int>(malformedData.getSize()));
    require(restored.getPatchSlots()[4].source == validPatch.source,
            "Malformed patch state altered the current patch slots");

    auto malformedPerformanceState = juce::ValueTree::readFromData(state.getData(), state.getSize());
    malformedPerformanceState.removeChild(
        malformedPerformanceState.getChildWithName("performanceTools"), nullptr);
    juce::MemoryBlock malformedPerformanceData;
    juce::MemoryOutputStream malformedPerformanceStream(malformedPerformanceData, false);
    malformedPerformanceState.writeToStream(malformedPerformanceStream);
    restored.setStateInformation(malformedPerformanceData.getData(),
                                 static_cast<int>(malformedPerformanceData.getSize()));
    require(restored.getSequencerStepNotes(11) == savedSequenceChord,
            "Malformed performance state altered the current sequencer pattern");

    auto schema2State = juce::ValueTree::readFromData(state.getData(), state.getSize());
    schema2State.setProperty(gp2::parameter::schemaVersion, 2, nullptr);

    for (int childIndex = schema2State.getNumChildren() - 1; childIndex >= 0; --childIndex)
    {
        const auto child = schema2State.getChild(childIndex);

        if (! child.hasType("PARAM"))
            continue;

        for (int index = 0; index < gp2::PatchSlotBank::maximumSlots; ++index)
            if (child.getProperty("id").toString() == gp2::parameter::patchSlotAmountId(index))
            {
                schema2State.removeChild(childIndex, nullptr);
                break;
            }
    }

    juce::MemoryBlock schema2Data;
    juce::MemoryOutputStream schema2Stream(schema2Data, false);
    schema2State.writeToStream(schema2Stream);
    gp2::PluginProcessor migrated;
    migrated.setStateInformation(schema2Data.getData(), static_cast<int>(schema2Data.getSize()));
    require(migrated.getPatchSlots()[4].active,
            "Schema 2 patch state did not restore the active patch slot");
    require(std::abs(migrated.getPatchSlots()[4].amount - validPatch.amount) < 0.001f,
            "Schema 2 patch state did not retain its serialized patch depth");
    require(std::abs(migrated.getParameters().getRawParameterValue(
                         gp2::parameter::patchSlotAmountId(4))->load()
                     - validPatch.amount)
                < 0.001f,
            "Schema 2 patch state did not migrate patch depth to host automation");

    auto legacyState = juce::ValueTree::readFromData(state.getData(), state.getSize());
    legacyState.setProperty(gp2::parameter::schemaVersion, 1, nullptr);
    legacyState.removeChild(legacyState.getChildWithName(gp2::parameter::patchSlots), nullptr);
    juce::MemoryBlock legacyData;
    juce::MemoryOutputStream legacyStream(legacyData, false);
    legacyState.writeToStream(legacyStream);
    restored.setStateInformation(legacyData.getData(), static_cast<int>(legacyData.getSize()));
    require(! restored.getPatchSlots()[4].active,
            "Schema 1 state did not migrate to empty patch slots");
}

void testAudioRendering()
{
    constexpr std::array sampleRates { 44100.0, 48000.0, 96000.0 };
    constexpr std::array blockSizes { 1, 64, 257, 1024 };

    for (const auto sampleRate : sampleRates)
    {
        for (const auto blockSize : blockSizes)
        {
            gp2::PluginProcessor processor;
            processor.prepareToPlay(sampleRate, blockSize);

            juce::MidiBuffer noteOn;
            noteOn.addEvent(juce::MidiMessage::noteOn(1, 69, 1.0f), 0);
            std::vector<float> rendered;
            render(processor, blockSize, static_cast<int>(sampleRate * 0.12), noteOn, &rendered);

            auto peak = 0.0f;
            for (const auto sample : rendered)
            {
                require(std::isfinite(sample), "Rendered non-finite audio");
                peak = juce::jmax(peak, std::abs(sample));
            }
            require(peak > 0.001f, "Rendered audio is silent");

            int positiveCrossings = 0;
            for (size_t index = 1; index < rendered.size(); ++index)
            {
                if (rendered[index - 1] <= 0.0f && rendered[index] > 0.0f)
                    ++positiveCrossings;
            }
            const auto measuredFrequency = static_cast<double>(positiveCrossings) / 0.12;
            require(std::abs(measuredFrequency - 440.0) < 15.0,
                    "Rendered frequency is not approximately A4");

            juce::MidiBuffer noteOff;
            noteOff.addEvent(juce::MidiMessage::noteOff(1, 69), 0);
            juce::AudioBuffer<float> finalBuffer(2, blockSize);
            processor.processBlock(finalBuffer, noteOff);
            juce::MidiBuffer emptyMidi;
            render(processor, blockSize, static_cast<int>(sampleRate * 0.6), emptyMidi);
            processor.processBlock(finalBuffer, emptyMidi);
            require(getPeak(finalBuffer) < 0.0001f, "Note release did not decay to silence");
        }
    }
}

void testDryVoiceControls()
{
    constexpr auto sampleRate = 48000.0;
    constexpr auto blockSize = 128;

    const auto renderVoice = [](int waveform, float cutoffHz)
    {
        gp2::PluginProcessor processor;
        processor.prepareToPlay(sampleRate, blockSize);
        setParameter(processor, gp2::parameter::outputGainDb, 0.0f);
        setParameter(processor, gp2::parameter::osc1Waveform, static_cast<float>(waveform));
        setParameter(processor, gp2::parameter::osc1LevelDb, -3.0f);
        setParameter(processor, gp2::parameter::filterCutoffHz, cutoffHz);
        setParameter(processor, gp2::parameter::filterEnvelopeAmount, 0.0f);
        setParameter(processor, gp2::parameter::filterKeyTracking, 0.0f);
        setParameter(processor, gp2::parameter::ampAttackSeconds, 0.001f);
        setParameter(processor, gp2::parameter::ampDecaySeconds, 0.001f);
        setParameter(processor, gp2::parameter::ampSustain, 1.0f);

        juce::MidiBuffer noteOn;
        noteOn.addEvent(juce::MidiMessage::noteOn(1, 81, 1.0f), 0);
        std::vector<float> samples;
        render(processor, blockSize, static_cast<int>(sampleRate * 0.2), noteOn, &samples);
        return samples;
    };

    const auto triangle = renderVoice(0, 12000.0f);
    const auto saw = renderVoice(1, 12000.0f);
    const auto pulse = renderVoice(2, 12000.0f);

    auto triangleSawDifference = 0.0;
    auto sawPulseDifference = 0.0;

    for (size_t index = 0; index < triangle.size(); ++index)
    {
        triangleSawDifference += std::abs(triangle[index] - saw[index]);
        sawPulseDifference += std::abs(saw[index] - pulse[index]);
    }

    require(triangleSawDifference > 1.0, "Triangle and saw waveforms are indistinguishable");
    require(sawPulseDifference > 1.0, "Saw and pulse waveforms are indistinguishable");

    const auto openFilter = renderVoice(1, 12000.0f);
    const auto closedFilter = renderVoice(1, 180.0f);
    require(getRms(openFilter) > getRms(closedFilter) * 1.3f,
            "Low-pass cutoff does not attenuate a high note");

    gp2::PluginProcessor processor;
    processor.prepareToPlay(sampleRate, blockSize);
    setParameter(processor, gp2::parameter::osc1Waveform, 2.0f);
    setParameter(processor, gp2::parameter::osc1PulseWidth, 0.95f);
    setParameter(processor, gp2::parameter::osc2LevelDb, 0.0f);
    setParameter(processor, gp2::parameter::osc2HardSync, 1.0f);
    setParameter(processor, gp2::parameter::subLevelDb, 0.0f);
    setParameter(processor, gp2::parameter::noiseLevelDb, 0.0f);
    setParameter(processor, gp2::parameter::drive, 4.0f);
    setParameter(processor, gp2::parameter::filterCutoffHz, 20000.0f);
    setParameter(processor, gp2::parameter::filterResonance, 0.95f);

    juce::MidiBuffer noteOn;
    noteOn.addEvent(juce::MidiMessage::noteOn(1, 108, 1.0f), 0);
    std::vector<float> extremeSamples;
    render(processor, blockSize, static_cast<int>(sampleRate * 0.15), noteOn, &extremeSamples);

    for (const auto sample : extremeSamples)
        require(std::isfinite(sample), "Extreme dry-voice settings rendered non-finite audio");
}

void testGainAutomation()
{
    gp2::PluginProcessor processor;
    constexpr auto sampleRate = 48000.0;
    constexpr auto blockSize = 512;
    processor.prepareToPlay(sampleRate, blockSize);

    auto* gainParameter = processor.getParameters().getParameter(gp2::parameter::outputGainDb);
    gainParameter->setValueNotifyingHost(gainParameter->convertTo0to1(-18.0f));
    juce::MidiBuffer noteOn;
    noteOn.addEvent(juce::MidiMessage::noteOn(1, 69, 1.0f), 0);
    render(processor, blockSize, static_cast<int>(sampleRate * 0.08), noteOn);

    juce::MidiBuffer emptyMidi;
    juce::AudioBuffer<float> lowGain(2, blockSize);
    processor.processBlock(lowGain, emptyMidi);

    gainParameter->setValueNotifyingHost(gainParameter->convertTo0to1(-24.0f));
    render(processor, blockSize, static_cast<int>(sampleRate * 0.05), emptyMidi);
    juce::AudioBuffer<float> lowerGain(2, blockSize);
    processor.processBlock(lowerGain, emptyMidi);

    const auto lowPeak = getPeak(lowGain);
    const auto lowerPeak = getPeak(lowerGain);
    require(lowPeak > 0.0f && lowerPeak > 0.0f, "Gain test rendered silence");
    const auto differenceDb = juce::Decibels::gainToDecibels(lowerPeak / lowPeak);
    require(std::abs(differenceDb + 6.0f) < 0.75f, "Gain automation is not approximately 6 dB");
}

void testPolyphonicVoiceAllocation()
{
    constexpr auto sampleRate = 48000.0;
    constexpr auto blockSize = 128;
    gp2::PluginProcessor processor;
    processor.prepareToPlay(sampleRate, blockSize);
    setParameter(processor, gp2::parameter::outputGainDb, 0.0f);
    setParameter(processor, gp2::parameter::osc1LevelDb, -9.0f);
    setParameter(processor, gp2::parameter::filterEnvelopeAmount, 0.0f);
    setParameter(processor, gp2::parameter::ampAttackSeconds, 0.001f);
    setParameter(processor, gp2::parameter::ampDecaySeconds, 0.001f);
    setParameter(processor, gp2::parameter::ampSustain, 1.0f);
    setParameter(processor, gp2::parameter::voicePanSpread, 1.0f);
    setParameter(processor, gp2::parameter::voiceDriftCents, 8.0f);

    juce::MidiBuffer chord;
    for (int note = 60; note < 66; ++note)
        chord.addEvent(juce::MidiMessage::noteOn(1, note, 0.9f), 0);

    std::vector<float> left;
    render(processor, blockSize, static_cast<int>(sampleRate * 0.12), chord, &left);
    require(getRms(left) > 0.02f, "Six voice chord rendered silence");

    juce::MidiBuffer seventhNote;
    seventhNote.addEvent(juce::MidiMessage::noteOn(1, 67, 0.9f), 0);
    std::vector<float> stolenVoiceOutput;
    render(processor, blockSize, static_cast<int>(sampleRate * 0.05), seventhNote, &stolenVoiceOutput);

    for (const auto sample : stolenVoiceOutput)
        require(std::isfinite(sample), "Voice stealing rendered non-finite audio");

    juce::MidiBuffer noteOffs;
    for (int note = 60; note <= 67; ++note)
        noteOffs.addEvent(juce::MidiMessage::noteOff(1, note), 0);
    juce::AudioBuffer<float> releaseBlock(2, blockSize);
    processor.processBlock(releaseBlock, noteOffs);
    juce::MidiBuffer emptyMidi;
    render(processor, blockSize, static_cast<int>(sampleRate * 0.7), emptyMidi);
    processor.processBlock(releaseBlock, emptyMidi);
    require(getPeak(releaseBlock) < 0.0001f, "Polyphonic note releases did not decay to silence");
}

void testPolyStressSafety()
{
    constexpr auto sampleRate = 48000.0;
    constexpr auto blockSize = 256;

    for (const auto presetIndex : std::array { 0, 5, 13, 20 })
    {
        gp2::PluginProcessor processor;
        processor.prepareToPlay(sampleRate, blockSize);
        require(processor.applyFactoryPreset(presetIndex), "Stress preset was not applied");

        juce::MidiBuffer chord;

        for (const auto note : std::array { 36, 43, 48, 55, 60, 64, 67, 72 })
            chord.addEvent(juce::MidiMessage::noteOn(1, note, 1.0f), 0);

        std::vector<float> samples;
        render(processor, blockSize, static_cast<int>(sampleRate * 0.5), chord, &samples);

        auto previous = 0.0f;

        for (const auto sample : samples)
        {
            require(std::isfinite(sample), "Poly stress rendered non-finite audio");
            require(std::abs(sample) <= 1.0f, "Poly stress exceeded the output ceiling");
            require(std::abs(sample - previous) < 1.2f,
                    "Poly stress produced a discontinuity spike");
            previous = sample;
        }

        require(getRms(samples) > 0.001f, "Poly stress chord rendered silence");
    }
}

void testPerformanceModes()
{
    constexpr auto sampleRate = 48000.0;
    constexpr auto blockSize = 128;
    const auto configure = [](gp2::PluginProcessor& processor, float playMode)
    {
        processor.prepareToPlay(sampleRate, blockSize);
        setParameter(processor, gp2::parameter::outputGainDb, 0.0f);
        setParameter(processor, gp2::parameter::osc1LevelDb, -6.0f);
        setParameter(processor, gp2::parameter::filterEnvelopeAmount, 0.0f);
        setParameter(processor, gp2::parameter::ampAttackSeconds, 0.002f);
        setParameter(processor, gp2::parameter::ampDecaySeconds, 0.001f);
        setParameter(processor, gp2::parameter::ampSustain, 1.0f);
        setParameter(processor, gp2::parameter::voicePanSpread, 0.5f);
        setParameter(processor, gp2::parameter::voicePlayMode, playMode);
        setParameter(processor, gp2::parameter::voiceGlideSeconds, 0.04f);
    };

    for (const auto mode : std::array { 1.0f, 2.0f, 3.0f })
    {
        gp2::PluginProcessor processor;
        configure(processor, mode);

        juce::MidiBuffer noteOn;
        noteOn.addEvent(juce::MidiMessage::noteOn(1, 60, 0.8f), 0);
        render(processor, blockSize, static_cast<int>(sampleRate * 0.06), noteOn);

        juce::MidiBuffer higherNote;
        higherNote.addEvent(juce::MidiMessage::noteOn(1, 67, 0.8f), 0);
        std::vector<float> transition;
        render(processor, blockSize, static_cast<int>(sampleRate * 0.08), higherNote, &transition);
        require(getRms(transition) > 0.01f, "Performance mode note transition rendered silence");

        juce::MidiBuffer releaseHigherNote;
        releaseHigherNote.addEvent(juce::MidiMessage::noteOff(1, 67), 0);
        std::vector<float> fallback;
        render(processor, blockSize, static_cast<int>(sampleRate * 0.08), releaseHigherNote, &fallback);
        require(getRms(fallback) > 0.01f, "Performance mode did not return to the held note");

        juce::MidiBuffer releaseAll;
        releaseAll.addEvent(juce::MidiMessage::noteOff(1, 60), 0);
        juce::AudioBuffer<float> releaseBlock(2, blockSize);
        processor.processBlock(releaseBlock, releaseAll);
        juce::MidiBuffer emptyMidi;
        render(processor, blockSize, static_cast<int>(sampleRate * 0.7), emptyMidi);
        processor.processBlock(releaseBlock, emptyMidi);
        require(getPeak(releaseBlock) < 0.0001f, "Performance mode note release did not decay to silence");
    }

    const auto transitionRms = [&configure](float playMode)
    {
        gp2::PluginProcessor processor;
        configure(processor, playMode);
        setParameter(processor, gp2::parameter::ampAttackSeconds, 0.1f);
        setParameter(processor, gp2::parameter::voiceGlideSeconds, 0.0f);

        juce::MidiBuffer noteOn;
        noteOn.addEvent(juce::MidiMessage::noteOn(1, 60, 0.9f), 0);
        render(processor, blockSize, static_cast<int>(sampleRate * 0.08), noteOn);

        juce::MidiBuffer higherNote;
        higherNote.addEvent(juce::MidiMessage::noteOn(1, 67, 0.9f), 0);
        std::vector<float> transition;
        render(processor, blockSize, static_cast<int>(sampleRate * 0.015), higherNote, &transition);
        return getRms(transition);
    };

    require(transitionRms(2.0f) > transitionRms(1.0f) * 2.0f,
            "Legato mode retriggered the amplifier envelope");
}

void testPerformanceMidiEdgeCases()
{
    constexpr auto sampleRate = 48000.0;
    constexpr auto blockSize = 128;
    const auto configure = [](gp2::PluginProcessor& processor, float playMode)
    {
        processor.prepareToPlay(sampleRate, blockSize);
        setParameter(processor, gp2::parameter::outputGainDb, 0.0f);
        setParameter(processor, gp2::parameter::osc1LevelDb, -6.0f);
        setParameter(processor, gp2::parameter::filterEnvelopeAmount, 0.0f);
        setParameter(processor, gp2::parameter::ampAttackSeconds, 0.002f);
        setParameter(processor, gp2::parameter::ampDecaySeconds, 0.001f);
        setParameter(processor, gp2::parameter::ampSustain, 1.0f);
        setParameter(processor, gp2::parameter::voicePlayMode, playMode);
    };

    for (const auto mode : std::array { 1.0f, 2.0f, 3.0f })
    {
        gp2::PluginProcessor processor;
        configure(processor, mode);

        juce::MidiBuffer repeatedNoteOn;
        repeatedNoteOn.addEvent(juce::MidiMessage::noteOn(1, 60, 0.8f), 0);
        repeatedNoteOn.addEvent(juce::MidiMessage::noteOn(1, 60, 0.8f), 12);
        render(processor, blockSize, static_cast<int>(sampleRate * 0.08), repeatedNoteOn);

        juce::MidiBuffer firstRepeatedNoteOff;
        firstRepeatedNoteOff.addEvent(juce::MidiMessage::noteOff(1, 60), 0);
        std::vector<float> stillHeld;
        render(processor,
               blockSize,
               static_cast<int>(sampleRate * 0.05),
               firstRepeatedNoteOff,
               &stillHeld);
        require(getRms(stillHeld) > 0.01f, "Repeated note released before its final note-off");

        juce::MidiBuffer sustainDown;
        sustainDown.addEvent(juce::MidiMessage::controllerEvent(1, 64, 127), 0);
        juce::AudioBuffer<float> controlBlock(2, blockSize);
        processor.processBlock(controlBlock, sustainDown);

        juce::MidiBuffer finalNoteOff;
        finalNoteOff.addEvent(juce::MidiMessage::noteOff(1, 60), 0);
        std::vector<float> sustained;
        render(processor, blockSize, static_cast<int>(sampleRate * 0.06), finalNoteOff, &sustained);
        require(getRms(sustained) > 0.01f, "Sustain pedal did not hold the performance voice");

        juce::MidiBuffer sustainUp;
        sustainUp.addEvent(juce::MidiMessage::controllerEvent(1, 64, 0), 0);
        processor.processBlock(controlBlock, sustainUp);
        juce::MidiBuffer emptyMidi;
        render(processor, blockSize, static_cast<int>(sampleRate * 0.7), emptyMidi);
        juce::AudioBuffer<float> finalBlock(2, blockSize);
        processor.processBlock(finalBlock, emptyMidi);
        require(getPeak(finalBlock) < 0.0001f, "Sustain release did not silence the performance voice");
    }

    gp2::PluginProcessor processor;
    configure(processor, 2.0f);
    juce::MidiBuffer rapidMidi;

    for (int index = 0; index < 24; ++index)
    {
        const auto note = 48 + index % 24;
        const auto position = index * 5;
        rapidMidi.addEvent(juce::MidiMessage::noteOn(1, note, 0.7f), position);
        rapidMidi.addEvent(juce::MidiMessage::noteOff(1, note), position + 2);
    }

    std::vector<float> rapidOutput;
    render(processor, blockSize, 512, rapidMidi, &rapidOutput);

    for (const auto sample : rapidOutput)
        require(std::isfinite(sample), "Rapid MIDI rendered non-finite audio");
}

void testEditorConstruction()
{
    gp2::DesignLookAndFeel lookAndFeel;
    const auto interfaceFont = lookAndFeel.instrumentFont(
        10.0f, gp2::DesignLookAndFeel::TextWeight::medium);
    require(interfaceFont.getTypefaceName().containsIgnoreCase("Instrument Sans"),
            "Embedded Instrument Sans typeface did not load");

    juce::ComboBox presetPopupProbe;
    presetPopupProbe.setName("factoryPresetBrowser");
    presetPopupProbe.setSize(248, 31);
    juce::Label popupLabel;
    const auto popupOptions = lookAndFeel.getOptionsForComboBoxPopupMenu(
        presetPopupProbe, popupLabel);
    require(popupOptions.getMinimumWidth() >= 320
                && popupOptions.getMaximumNumColumns() == 3
                && popupOptions.getStandardItemHeight() == 23,
            "Factory preset popup is not scaled for the complete bank");

    gp2::PluginProcessor processor;
    std::unique_ptr<juce::AudioProcessorEditor> editor(processor.createEditorAndMakeActive());
    require(editor != nullptr, "Editor construction returned null");
    require(editor->getWidth() >= 1120 && editor->getHeight() >= 560,
            "Editor does not honour its minimum usable dimensions");
    require(editor->getWidth() <= 1260 && editor->getHeight() <= 820,
            "Editor default size should stay compact on smaller displays");

    auto foundMotionControl = false;
    const juce::ComboBox* factoryBrowser = nullptr;
    auto foundProgramCountTag = false;
    std::vector<juce::Component*> pendingComponents { editor.get() };
    while (! pendingComponents.empty())
    {
        auto* component = pendingComponents.back();
        pendingComponents.pop_back();
        if (const auto* button = dynamic_cast<const juce::TextButton*>(component);
            button != nullptr && button->getButtonText().startsWith("MOTION:"))
            foundMotionControl = true;
        if (const auto* comboBox = dynamic_cast<const juce::ComboBox*>(component);
            comboBox != nullptr && comboBox->getName() == "factoryPresetBrowser")
            factoryBrowser = comboBox;
        if (const auto* label = dynamic_cast<const juce::Label*>(component);
            label != nullptr
            && label->getText().contains("PROGRAM 1 OF "
                                         + juce::String(gp2::PluginProcessor::factoryPresetCount)))
            foundProgramCountTag = true;
        for (int child = 0; child < component->getNumChildComponents(); ++child)
            pendingComponents.push_back(component->getChildComponent(child));
    }
    require(foundMotionControl, "Editor does not expose the UI motion control");
    require(factoryBrowser != nullptr
                && factoryBrowser->getNumItems() == gp2::PluginProcessor::factoryPresetCount
                && factoryBrowser->getSelectedId() == processor.getCurrentProgram() + 1,
            "Factory preset browser does not expose or select the complete bank");
    require(foundProgramCountTag, "Factory preset tag does not expose bank position");

    for (const auto size : { juce::Point<int> { 1260, 820 },
                             juce::Point<int> { 1400, 900 },
                             juce::Point<int> { 1960, 1260 } })
    {
        editor->setSize(size.x, size.y);
        juce::Image renderedEditor(juce::Image::ARGB, size.x, size.y, true);
        juce::Graphics graphics(renderedEditor);
        editor->paintEntireComponent(graphics, true);
        bool hasOpaquePixel = false;
        for (int x = size.x / 2 - 10; x <= size.x / 2 + 10; ++x)
        {
            if (renderedEditor.getPixelAt(x, size.y / 2).getAlpha() > 0)
            {
                hasOpaquePixel = true;
                break;
            }
        }
        require(renderedEditor.isValid() && hasOpaquePixel,
                "Editor render smoke test produced an invalid image");
    }
    processor.editorBeingDeleted(editor.get());
    editor.reset();
}

void testUiMotionSanitization()
{
    using gp2::ui_motion::Level;
    require(gp2::ui_motion::sanitizeLevel(0) == Level::off,
            "UI motion off level was not preserved");
    require(gp2::ui_motion::sanitizeLevel(1) == Level::reduced,
            "UI motion reduced level was not preserved");
    require(gp2::ui_motion::sanitizeLevel(2) == Level::full,
            "UI motion full level was not preserved");
    require(gp2::ui_motion::sanitizeLevel(-1) == Level::full,
            "Invalid negative UI motion level did not default to full");
    require(gp2::ui_motion::sanitizeLevel(99) == Level::full,
            "Invalid positive UI motion level did not default to full");
    require(juce::String(gp2::ui_motion::stateProperty) == "uiMotionLevel",
            "UI motion state property changed");
}

void testUiMotionDeterminism()
{
    using gp2::ui_motion::Level;
    for (int slot = 0; slot < gp2::PatchSlotBank::maximumSlots; ++slot)
    {
        const auto first = gp2::ui_motion::sampleCable(slot, 12.375, Level::full);
        const auto second = gp2::ui_motion::sampleCable(slot, 12.375, Level::full);
        require(first.weaveOffset == second.weaveOffset
                    && first.sagOffset == second.sagOffset
                    && first.highlightPhase == second.highlightPhase,
                "UI cable motion is not deterministic");
    }
}

void testUiMotionBounds()
{
    using gp2::ui_motion::Level;
    for (int slot = -3; slot < gp2::PatchSlotBank::maximumSlots + 3; ++slot)
    {
        for (int frame = -40; frame <= 400; ++frame)
        {
            const auto sample = gp2::ui_motion::sampleCable(
                slot, static_cast<double>(frame) * 0.137, Level::full);
            require(std::isfinite(sample.weaveOffset)
                        && std::abs(sample.weaveOffset) <= 1.5f,
                    "UI cable weave exceeded its contract");
            require(std::isfinite(sample.sagOffset)
                        && std::abs(sample.sagOffset) <= 0.9f,
                    "UI cable sag exceeded its contract");
            require(std::isfinite(sample.highlightPhase)
                        && sample.highlightPhase >= 0.0f
                        && sample.highlightPhase < 1.0f,
                    "UI cable highlight phase exceeded its contract");
        }
    }
}

void testUiMotionDesynchronization()
{
    using gp2::ui_motion::Level;
    const auto firstSlot = gp2::ui_motion::sampleCable(0, 4.25, Level::full);
    const auto secondSlot = gp2::ui_motion::sampleCable(1, 4.25, Level::full);
    require(firstSlot.weaveOffset != secondSlot.weaveOffset
                || firstSlot.sagOffset != secondSlot.sagOffset
                || firstSlot.highlightPhase != secondSlot.highlightPhase,
            "Adjacent UI cables share a synchronized motion phase");

    const auto later = gp2::ui_motion::sampleCable(0, 5.25, Level::full);
    require(firstSlot.weaveOffset != later.weaveOffset
                || firstSlot.sagOffset != later.sagOffset
                || firstSlot.highlightPhase != later.highlightPhase,
            "Full UI cable motion does not evolve over time");
}

void testUiMotionStaticLevels()
{
    for (const auto level : { gp2::ui_motion::Level::off,
                              gp2::ui_motion::Level::reduced })
    {
        for (const auto slot : { -1, 0, 7, 31 })
        {
            const auto sample = gp2::ui_motion::sampleCable(slot, 1234.5, level);
            require(sample.weaveOffset == 0.0f
                        && sample.sagOffset == 0.0f
                        && sample.highlightPhase == 0.0f,
                    "Reduced or disabled UI motion was not static");
        }
    }
}
} // namespace

int main()
{
    juce::ScopedJuceInitialiser_GUI initialiseJuce;
    using Test = std::pair<const char*, void (*)()>;
    const std::array<Test, 39> tests {
        Test { "Parameter layout", &testParameterLayout },
        Test { "Patch-port contract", &testPatchPortContract },
        Test { "Patch graph validation", &testPatchGraphValidation },
        Test { "Patch normalled filter route", &testPatchNormalledFilterRoute },
        Test { "Global mod-wheel patch route", &testGlobalModWheelPatchRoute },
        Test { "Per-voice velocity patch route", &testPerVoiceVelocityPatchRoute },
        Test { "Audio-rate oscillator patch route", &testAudioRateOscillatorPatchRoute },
        Test { "Dedicated filter feedback", &testDedicatedFilterFeedback },
        Test { "High-pass filter", &testHighPassFilter },
        Test { "Filter routing modes", &testFilterRoutingModes },
        Test { "Per-voice LFO", &testPerVoiceLfo },
        Test { "Global LFO", &testGlobalLfo },
        Test { "Auxiliary envelope", &testAuxiliaryEnvelope },
        Test { "Poly Mod", &testPolyMod },
        Test { "M4 patch routes", &testM4PatchRoutes },
        Test { "Performance tools", &testPerformanceTools },
        Test { "Performance processor integration", &testPerformanceProcessorIntegration },
        Test { "Effects and output protection", &testEffectsAndOutputProtection },
        Test { "Effect user path", &testEffectUserPath },
        Test { "Look-ahead limiter", &testLookAheadLimiter },
        Test { "Plate reverb tail", &testPlateReverbTail },
        Test { "Reverb tone darkens", &testReverbToneDarkens },
        Test { "Factory presets", &testFactoryPresets },
        Test { "Factory preset audibility", &testFactoryPresetAudibility },
        Test { "Patch automation and undo", &testPatchAutomationAndUndo },
        Test { "State round trip", &testStateRoundTripAndRejection },
        Test { "Audio rendering", &testAudioRendering },
        Test { "Dry voice controls", &testDryVoiceControls },
        Test { "Gain automation", &testGainAutomation },
        Test { "Polyphonic voice allocation", &testPolyphonicVoiceAllocation },
        Test { "Poly stress safety", &testPolyStressSafety },
        Test { "Performance modes", &testPerformanceModes },
        Test { "Performance MIDI edge cases", &testPerformanceMidiEdgeCases },
        Test { "Editor construction", &testEditorConstruction },
        Test { "UI motion sanitization", &testUiMotionSanitization },
        Test { "UI motion determinism", &testUiMotionDeterminism },
        Test { "UI motion bounds", &testUiMotionBounds },
        Test { "UI motion desynchronization", &testUiMotionDesynchronization },
        Test { "UI motion static levels", &testUiMotionStaticLevels },
    };

    try
    {
        for (const auto& [name, test] : tests)
        {
            test();
            std::cout << "PASS: " << name << '\n';
        }
    }
    catch (const std::exception& error)
    {
        std::cerr << "FAIL: " << error.what() << '\n';
        return 1;
    }

    return 0;
}

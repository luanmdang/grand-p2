#include "ParameterIds.h"
#include "PatchPort.h"
#include "PluginProcessor.h"

#include <array>
#include <cstddef>
#include <cmath>
#include <iostream>
#include <memory>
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
                                     parameter->convertTo0to1(-18.0f)),
            "Output gain default changed");
    require(static_cast<juce::AudioProcessor&>(processor).getParameters().size() == 35,
            "M2 parameter inventory changed unexpectedly");
    require(processor.getParameters().getParameter(gp2::parameter::osc1Waveform) != nullptr,
            "Oscillator 1 waveform parameter is missing");
    require(processor.getParameters().getParameter(gp2::parameter::filterCutoffHz) != nullptr,
            "Filter cutoff parameter is missing");
    require(processor.getParameters().getParameter(gp2::parameter::ampReleaseSeconds) != nullptr,
            "Amplifier release parameter is missing");
    require(processor.getParameters().getParameter(gp2::parameter::voicePanSpread) != nullptr,
            "Voice pan spread parameter is missing");
    require(processor.getParameters().getParameter(gp2::parameter::voicePlayMode) != nullptr,
            "Play mode parameter is missing");
}

void testPatchPortContract()
{
    const auto ports = gp2::getPatchPortDescriptors();
    require(ports.size() == 15, "Patch-port inventory changed unexpectedly");

    for (size_t index = 0; index < ports.size(); ++index)
    {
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
                == gp2::PatchConnectionValidity::valid,
            "Per-voice gate route is not valid");
    require(gp2::findPatchPort(gp2::PatchPortId::amplifierLevel)->inputMode
                == gp2::PatchInputMode::replaceNormal,
            "Normalled amplifier input contract changed");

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

void testStateRoundTripAndRejection()
{
    gp2::PluginProcessor source;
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

    juce::MemoryBlock state;
    source.getStateInformation(state);

    gp2::PluginProcessor restored;
    restored.setStateInformation(state.getData(), static_cast<int>(state.getSize()));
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
    require(! restoredPatches[5].active, "Rejected patch slot changed patch state");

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
    gp2::PluginProcessor processor;
    std::unique_ptr<juce::AudioProcessorEditor> editor(processor.createEditorAndMakeActive());
    require(editor != nullptr, "Editor construction returned null");
    require(editor->getWidth() >= 1020 && editor->getHeight() >= 560,
            "Editor does not honour its minimum usable dimensions");
    processor.editorBeingDeleted(editor.get());
    editor.reset();
}
} // namespace

int main()
{
    juce::ScopedJuceInitialiser_GUI initialiseJuce;
    using Test = std::pair<const char*, void (*)()>;
    const std::array<Test, 15> tests {
        Test { "Parameter layout", &testParameterLayout },
        Test { "Patch-port contract", &testPatchPortContract },
        Test { "Patch graph validation", &testPatchGraphValidation },
        Test { "Patch normalled filter route", &testPatchNormalledFilterRoute },
        Test { "Global mod-wheel patch route", &testGlobalModWheelPatchRoute },
        Test { "Per-voice velocity patch route", &testPerVoiceVelocityPatchRoute },
        Test { "Audio-rate oscillator patch route", &testAudioRateOscillatorPatchRoute },
        Test { "State round trip", &testStateRoundTripAndRejection },
        Test { "Audio rendering", &testAudioRendering },
        Test { "Dry voice controls", &testDryVoiceControls },
        Test { "Gain automation", &testGainAutomation },
        Test { "Polyphonic voice allocation", &testPolyphonicVoiceAllocation },
        Test { "Performance modes", &testPerformanceModes },
        Test { "Performance MIDI edge cases", &testPerformanceMidiEdgeCases },
        Test { "Editor construction", &testEditorConstruction },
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

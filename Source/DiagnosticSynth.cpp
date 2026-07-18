#include "DiagnosticSynth.h"

#include <cmath>
#include <limits>

namespace gp2
{
namespace
{
float polyBlep(double phase, double phaseIncrement) noexcept
{
    if (phase < phaseIncrement)
    {
        phase /= phaseIncrement;
        return static_cast<float>(phase + phase - phase * phase - 1.0);
    }

    if (phase > 1.0 - phaseIncrement)
    {
        phase = (phase - 1.0) / phaseIncrement;
        return static_cast<float>(phase * phase + phase + phase + 1.0);
    }

    return 0.0f;
}

float bandLimitedTriangle(double phase, double phaseIncrement) noexcept
{
    const auto maximumHarmonic = juce::jlimit(1,
                                              63,
                                              static_cast<int>(std::floor(0.49 / phaseIncrement)));
    auto value = 0.0;

    for (int harmonic = 1; harmonic <= maximumHarmonic; harmonic += 2)
    {
        const auto sign = ((harmonic - 1) / 2) % 2 == 0 ? 1.0 : -1.0;
        value += sign * std::sin(juce::MathConstants<double>::twoPi * phase * harmonic)
                 / static_cast<double>(harmonic * harmonic);
    }

    const auto pi = juce::MathConstants<double>::pi;
    return static_cast<float>(8.0 / (pi * pi) * value);
}
} // namespace

bool MonophonicVoice::Oscillator::advance(double frequencyHz,
                                          double sampleRate,
                                          OscillatorWaveform waveform,
                                          float pulseWidth,
                                          float& sample) noexcept
{
    const auto phaseIncrement = juce::jlimit(0.0, 0.49, frequencyHz / sampleRate);
    const auto safePulseWidth = juce::jlimit(0.05f, 0.95f, pulseWidth);

    switch (waveform)
    {
        case OscillatorWaveform::triangle:
            sample = bandLimitedTriangle(phase, phaseIncrement);
            break;

        case OscillatorWaveform::saw:
            sample = static_cast<float>(2.0 * phase - 1.0) - polyBlep(phase, phaseIncrement);
            break;

        case OscillatorWaveform::pulse:
        {
            sample = phase < safePulseWidth ? 1.0f : -1.0f;
            sample += polyBlep(phase, phaseIncrement);
            const auto fallingEdgePhase = std::fmod(phase + 1.0 - safePulseWidth, 1.0);
            sample -= polyBlep(fallingEdgePhase, phaseIncrement);
            break;
        }
    }

    phase += phaseIncrement;
    const auto wrapped = phase >= 1.0;

    if (wrapped)
        phase -= 1.0;

    return wrapped;
}

bool MonophonicVoice::canPlaySound(juce::SynthesiserSound* sound)
{
    return dynamic_cast<MonophonicSound*>(sound) != nullptr;
}

MonophonicVoice::MonophonicVoice(int voiceIndexToUse) : voiceIndex(voiceIndexToUse)
{
}

void MonophonicVoice::startNote(int midiNoteNumber,
                                float velocity,
                                juce::SynthesiserSound*,
                                int currentPitchWheelPosition)
{
    midiNote = midiNoteNumber;
    pitchWheel = currentPitchWheelPosition;
    noteLevel = juce::jlimit(0.0f, 1.0f, velocity);
    noiseState = 0x4c55534bu ^ static_cast<std::uint32_t>(midiNoteNumber * 7919)
                 ^ static_cast<std::uint32_t>(voiceIndex * 104729);
    const auto driftSeed = noiseState * 1664525u + 1013904223u;
    const auto normalisedDrift = static_cast<float>((driftSeed >> 8) & 0xffffu) / 65535.0f * 2.0f - 1.0f;
    currentDriftCents = normalisedDrift * settings.voiceDriftCents;
    oscillator1.reset();
    oscillator2.reset();
    lowPassFilter.reset();
    ampEnvelope.noteOn();
    filterEnvelope.noteOn();
}

void MonophonicVoice::stopNote(float, bool allowTailOff)
{
    if (allowTailOff)
    {
        ampEnvelope.noteOff();
        filterEnvelope.noteOff();
        return;
    }

    ampEnvelope.reset();
    filterEnvelope.reset();
    lowPassFilter.reset();
    clearCurrentNote();
}

void MonophonicVoice::pitchWheelMoved(int newPitchWheelValue)
{
    pitchWheel = newPitchWheelValue;
}

void MonophonicVoice::controllerMoved(int, int)
{
}

void MonophonicVoice::setCurrentPlaybackSampleRate(double newRate)
{
    if (newRate <= 0.0)
        return;

    juce::SynthesiserVoice::setCurrentPlaybackSampleRate(newRate);
    ampEnvelope.setSampleRate(newRate);
    filterEnvelope.setSampleRate(newRate);
    lowPassFilter.prepare({ newRate, 1, 2 });
    lowPassFilter.setType(juce::dsp::StateVariableTPTFilterType::lowpass);
    lowPassFilter.reset();
}

void MonophonicVoice::setSettings(const DryVoiceSettings& newSettings)
{
    settings = newSettings;
    updateEnvelopeParameters();
}

void MonophonicVoice::renderNextBlock(juce::AudioBuffer<float>& outputBuffer,
                                      int startSample,
                                      int numSamples)
{
    if (getSampleRate() <= 0.0)
        return;

    const auto oscillator1Frequency = getOscillatorFrequency(settings.osc1Octave,
                                                              settings.osc1Semitone,
                                                              settings.osc1FineCents);
    const auto oscillator2Frequency = settings.osc2LowFrequency
                                          ? static_cast<double>(settings.osc2LowFrequencyRateHz)
                                          : getOscillatorFrequency(settings.osc2Octave,
                                                                   settings.osc2Semitone,
                                                                   settings.osc2FineCents);
    const auto oscillator1Gain = juce::Decibels::decibelsToGain(settings.osc1LevelDb);
    const auto oscillator2Gain = juce::Decibels::decibelsToGain(settings.osc2LevelDb);
    const auto subGain = juce::Decibels::decibelsToGain(settings.subLevelDb);
    const auto noiseGain = juce::Decibels::decibelsToGain(settings.noiseLevelDb);
    const auto drive = juce::jmax(1.0f, settings.drive);
    const auto driveNormaliser = 1.0f / std::tanh(drive);
    const auto keyTrackingOctaves = settings.filterKeyTracking
                                    * static_cast<float>(midiNote - 60) / 12.0f;
    const auto resonance = juce::jmap(settings.filterResonance, 1.0f, 0.12f);
    const auto pan = juce::jlimit(-1.0f,
                                  1.0f,
                                  (static_cast<float>(voiceIndex) / 5.0f * 2.0f - 1.0f)
                                      * settings.voicePanSpread);
    const auto leftGain = std::sqrt(0.5f * (1.0f - pan));
    const auto rightGain = std::sqrt(0.5f * (1.0f + pan));

    lowPassFilter.setResonance(resonance);

    for (int sampleOffset = 0; sampleOffset < numSamples; ++sampleOffset)
    {
        float oscillator1Sample = 0.0f;
        const auto oscillator1Wrapped = oscillator1.advance(
            oscillator1Frequency,
            getSampleRate(),
            settings.osc1Waveform,
            settings.osc1PulseWidth,
            oscillator1Sample);

        if (settings.osc2HardSync && oscillator1Wrapped)
            oscillator2.reset();

        float oscillator2Sample = 0.0f;
        oscillator2.advance(oscillator2Frequency,
                            getSampleRate(),
                            settings.osc2Waveform,
                            settings.osc2PulseWidth,
                            oscillator2Sample);

        const auto subSample = oscillator1.getPhase() < 0.5 ? 1.0f : -1.0f;
        const auto mixedSample = oscillator1Sample * oscillator1Gain
                                 + oscillator2Sample * oscillator2Gain + subSample * subGain
                                 + nextNoise() * noiseGain;
        const auto drivenSample = std::tanh(mixedSample * drive) * driveNormaliser;
        const auto envelopeOctaves = settings.filterEnvelopeAmount * filterEnvelope.getNextSample() * 5.0f;
        const auto cutoff = juce::jlimit(20.0f,
                                         static_cast<float>(getSampleRate() * 0.45),
                                         settings.filterCutoffHz
                                             * std::pow(2.0f, envelopeOctaves + keyTrackingOctaves));
        const auto ampSample = noteLevel * ampEnvelope.getNextSample();
        const auto outputSample = drivenSample * ampSample;

        lowPassFilter.setCutoffFrequency(cutoff);

        for (int channel = 0; channel < outputBuffer.getNumChannels(); ++channel)
        {
            const auto filteredSample = lowPassFilter.processSample(channel, outputSample);
            const auto panGain = channel == 0 ? leftGain : rightGain;
            outputBuffer.addSample(channel, startSample + sampleOffset, filteredSample * panGain);
        }
    }

    if (! ampEnvelope.isActive())
    {
        lowPassFilter.reset();
        clearCurrentNote();
    }
}

void MonophonicVoice::updateEnvelopeParameters()
{
    ampEnvelope.setParameters(settings.ampEnvelope);
    filterEnvelope.setParameters(settings.filterEnvelope);
}

double MonophonicVoice::getOscillatorFrequency(float octave, float semitone, float fineCents) const
{
    const auto pitchWheelSemitones = (static_cast<double>(pitchWheel) - 8192.0) / 8192.0 * 2.0;
    const auto midiPitch = static_cast<double>(midiNote) + pitchWheelSemitones + octave * 12.0
                           + semitone + fineCents / 100.0 + currentDriftCents / 100.0;
    return 440.0 * std::pow(2.0, (midiPitch - 69.0) / 12.0);
}

float MonophonicVoice::nextNoise() noexcept
{
    noiseState ^= noiseState << 13;
    noiseState ^= noiseState >> 17;
    noiseState ^= noiseState << 5;
    return static_cast<float>(noiseState) / static_cast<float>(std::numeric_limits<std::uint32_t>::max())
           * 2.0f
           - 1.0f;
}

PolyphonicSynth::PolyphonicSynth()
{
    synth.setNoteStealingEnabled(true);

    for (int index = 0; index < static_cast<int>(voices.size()); ++index)
    {
        voices[static_cast<size_t>(index)] = new MonophonicVoice(index);
        synth.addVoice(voices[static_cast<size_t>(index)]);
    }

    synth.addSound(new MonophonicSound());
}

void PolyphonicSynth::prepare(double sampleRate)
{
    synth.setCurrentPlaybackSampleRate(sampleRate);
}

void PolyphonicSynth::setSettings(const DryVoiceSettings& settings)
{
    for (auto* voice : voices)
        voice->setSettings(settings);
}

void PolyphonicSynth::render(juce::AudioBuffer<float>& audio, juce::MidiBuffer& midi)
{
    synth.renderNextBlock(audio, midi, 0, audio.getNumSamples());
}
} // namespace gp2

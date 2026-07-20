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
                                          float shape,
                                          float& sample) noexcept
{
    const auto phaseIncrement = juce::jlimit(0.0, 0.49, frequencyHz / sampleRate);
    const auto safePulseWidth = juce::jlimit(0.05f, 0.95f, pulseWidth);
    const auto sampleWaveform = [this, phaseIncrement, safePulseWidth](OscillatorWaveform waveformToSample)
    {
        switch (waveformToSample)
        {
            case OscillatorWaveform::triangle:
                return bandLimitedTriangle(phase, phaseIncrement);

            case OscillatorWaveform::saw:
                return static_cast<float>(2.0 * phase - 1.0) - polyBlep(phase, phaseIncrement);

            case OscillatorWaveform::pulse:
            {
                auto pulseSample = phase < safePulseWidth ? 1.0f : -1.0f;
                pulseSample += polyBlep(phase, phaseIncrement);
                const auto fallingEdgePhase = std::fmod(phase + 1.0 - safePulseWidth, 1.0);
                pulseSample -= polyBlep(fallingEdgePhase, phaseIncrement);
                return pulseSample;
            }
        }

        return 0.0f;
    };

    sample = sampleWaveform(waveform);
    const auto safeShape = juce::jlimit(-1.0f, 1.0f, shape);

    if (safeShape > 0.0f)
    {
        const auto brighterWaveform = waveform == OscillatorWaveform::triangle
                                          ? OscillatorWaveform::saw
                                          : OscillatorWaveform::pulse;
        sample += (sampleWaveform(brighterWaveform) - sample) * safeShape;
    }
    else if (safeShape < 0.0f)
    {
        const auto softerWaveform = waveform == OscillatorWaveform::pulse
                                        ? OscillatorWaveform::saw
                                        : OscillatorWaveform::triangle;
        sample += (sampleWaveform(softerWaveform) - sample) * -safeShape;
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

float MonophonicVoice::OneSampleFeedback::addDelayedSample(int channel,
                                                            float input,
                                                            float depth) const noexcept
{
    if (std::abs(depth) < 0.000001f)
        return input;

    const auto delayedSample = delayedSamples[static_cast<size_t>(channel % 2)];
    return juce::jlimit(-2.0f, 2.0f, input + delayedSample * depth);
}

void MonophonicVoice::OneSampleFeedback::pushSample(int channel, float sample) noexcept
{
    delayedSamples[static_cast<size_t>(channel % 2)] = std::isfinite(sample) ? std::tanh(sample) : 0.0f;
}

void MonophonicVoice::LoopableAdEnvelope::setSampleRate(double newSampleRate) noexcept
{
    sampleRate = newSampleRate > 0.0 ? newSampleRate : 44100.0;
}

void MonophonicVoice::LoopableAdEnvelope::setParameters(float attackSeconds,
                                                         float decaySeconds,
                                                         bool shouldLoop) noexcept
{
    attack = juce::jlimit(0.001f, 5.0f, attackSeconds);
    decay = juce::jlimit(0.001f, 5.0f, decaySeconds);
    loopEnabled = shouldLoop;
}

void MonophonicVoice::LoopableAdEnvelope::noteOn() noexcept
{
    value = 0.0f;
    gateHeld = true;
    stage = Stage::attack;
}

void MonophonicVoice::LoopableAdEnvelope::noteOff() noexcept
{
    gateHeld = false;
}

void MonophonicVoice::LoopableAdEnvelope::reset() noexcept
{
    value = 0.0f;
    gateHeld = false;
    stage = Stage::idle;
}

float MonophonicVoice::LoopableAdEnvelope::getNextSample() noexcept
{
    switch (stage)
    {
        case Stage::idle:
            return 0.0f;

        case Stage::attack:
            value += static_cast<float>(1.0 / juce::jmax(1.0, sampleRate * static_cast<double>(attack)));

            if (value >= 1.0f)
            {
                value = 1.0f;
                stage = Stage::decay;
            }

            break;

        case Stage::decay:
            value -= static_cast<float>(1.0 / juce::jmax(1.0, sampleRate * static_cast<double>(decay)));

            if (value <= 0.0f)
            {
                value = 0.0f;
                stage = loopEnabled && gateHeld ? Stage::attack : Stage::idle;
            }

            break;
    }

    return value;
}

void MonophonicVoice::startNote(int midiNoteNumber,
                                float velocity,
                                juce::SynthesiserSound*,
                                int currentPitchWheelPosition)
{
    // A voice that is still sounding is being stolen or retriggered: keep the
    // oscillator phases and filter state running so the transition cannot
    // click, and let the envelopes re-attack from their current level.
    const auto wasActive = ampEnvelope.isActive();
    setPitchTarget(midiNoteNumber, velocity, currentPitchWheelPosition);

    if (! wasActive)
    {
        // Randomised start phases keep simultaneous chord onsets from
        // phase-aligning into one summed spike, and mimic the free-running
        // oscillators of a hardware analog polysynth.
        const auto phase1 = static_cast<double>(nextNoise()) * 0.5 + 0.5;
        const auto phase2 = static_cast<double>(nextNoise()) * 0.5 + 0.5;
        oscillator1.setPhase(phase1);
        oscillator2.setPhase(phase2);
        subPhase = phase1 * 0.5;
        lastOscillator2Sample = 0.0f;
        voiceLfoPhase = 0.0;
        lowPassFilter.reset();
        highPassFilter.reset();
        ladderFilter.reset();
        filterFeedback.reset();
        drift1State = 0.0f;
        drift2State = 0.0f;
    }

    ampEnvelope.noteOn();
    filterEnvelope.noteOn();
    auxEnvelope.noteOn();
}

void MonophonicVoice::retargetNote(int midiNoteNumber,
                                   float velocity,
                                   int currentPitchWheelPosition)
{
    setPitchTarget(midiNoteNumber, velocity, currentPitchWheelPosition);
}

void MonophonicVoice::stopNote(float, bool allowTailOff)
{
    if (allowTailOff)
    {
        ampEnvelope.noteOff();
        filterEnvelope.noteOff();
        auxEnvelope.noteOff();
        return;
    }

    ampEnvelope.reset();
    filterEnvelope.reset();
    auxEnvelope.reset();
    lowPassFilter.reset();
    highPassFilter.reset();
    ladderFilter.reset();
    filterFeedback.reset();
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
    auxEnvelope.setSampleRate(newRate);
    midiPitch.reset(newRate, settings.voiceGlideSeconds);
    midiPitch.setCurrentAndTargetValue(lastMidiPitch);
    configuredGlideSeconds = settings.voiceGlideSeconds;
    lowPassFilter.prepare({ newRate, 1, 2 });
    lowPassFilter.setType(juce::dsp::StateVariableTPTFilterType::lowpass);
    lowPassFilter.reset();
    highPassFilter.prepare({ newRate, 1, 2 });
    highPassFilter.setType(juce::dsp::StateVariableTPTFilterType::highpass);
    highPassFilter.reset();
    ladderFilter.prepare(newRate);
    filterFeedback.reset();
    // Slow random-walk drift: one-pole filtered noise at ~0.4 Hz, normalised
    // so the walk keeps roughly the amplitude of the raw noise source.
    driftCoefficient = static_cast<float>(
        1.0 - std::exp(-juce::MathConstants<double>::twoPi * 0.4 / newRate));
    driftNormaliser = std::sqrt(2.0f / juce::jmax(1.0e-6f, driftCoefficient));
}

void MonophonicVoice::setSettings(const DryVoiceSettings& newSettings)
{
    const auto glideChanged = newSettings.voiceGlideSeconds != configuredGlideSeconds;
    settings = newSettings;

    if (glideChanged)
    {
        midiPitch.reset(getSampleRate(), settings.voiceGlideSeconds);
        midiPitch.setCurrentAndTargetValue(lastMidiPitch);
        configuredGlideSeconds = settings.voiceGlideSeconds;
    }

    updateEnvelopeParameters();
}

void MonophonicVoice::renderNextBlock(juce::AudioBuffer<float>& outputBuffer,
                                      int startSample,
                                      int numSamples)
{
    if (getSampleRate() <= 0.0)
        return;

    const auto oscillator1Gain = juce::Decibels::decibelsToGain(settings.osc1LevelDb);
    const auto oscillator2Gain = juce::Decibels::decibelsToGain(settings.osc2LevelDb);
    const auto subGain = juce::Decibels::decibelsToGain(settings.subLevelDb);
    const auto noiseGain = juce::Decibels::decibelsToGain(settings.noiseLevelDb);
    const auto drive = juce::jmax(1.0f, settings.drive);
    const auto driveNormaliser = 1.0f / std::tanh(drive);
    const auto keyTrackingOctaves = settings.filterKeyTracking
                                    * static_cast<float>(midiNote - 60) / 12.0f;
    const auto svfResonance = juce::jmap(settings.filterResonance, 1.0f, 0.12f);
    const auto ladderResonance = settings.filterResonance * 1.1f;
    const auto useLadder = settings.filterModel == FilterModel::ladder;
    static constexpr std::array<float, 6> unisonFan { -1.0f, 1.0f, -0.62f, 0.62f, -0.25f, 0.25f };
    const auto unisonOffsetCents = settings.voicePlayMode == VoicePlayMode::unison
                                       ? unisonFan[static_cast<size_t>(voiceIndex)
                                                   % unisonFan.size()]
                                             * settings.unisonDetuneCents
                                       : 0.0f;
    const auto driftLimit = 2.0f * juce::jmax(0.0f, settings.voiceDriftCents);
    const auto pan = juce::jlimit(-1.0f,
                                  1.0f,
                                  (static_cast<float>(voiceIndex) / 5.0f * 2.0f - 1.0f)
                                      * settings.voicePanSpread);
    const auto leftGain = std::sqrt(0.5f * (1.0f - pan));
    const auto rightGain = std::sqrt(0.5f * (1.0f + pan));

    lowPassFilter.setResonance(svfResonance);
    highPassFilter.setResonance(0.7f);

    for (int sampleOffset = 0; sampleOffset < numSamples; ++sampleOffset)
    {
        const auto safeGlobalPhase = std::isfinite(settings.globalLfoPhase)
                                         ? settings.globalLfoPhase
                                         : 0.0f;
        const auto safeGlobalRate = std::isfinite(settings.globalLfoRateHz)
                                        ? settings.globalLfoRateHz
                                        : 0.0f;
        const auto voiceLfo = static_cast<float>(std::sin(
            juce::MathConstants<double>::twoPi * voiceLfoPhase));
        const auto globalLfo = static_cast<float>(std::sin(juce::MathConstants<double>::twoPi
            * (safeGlobalPhase + static_cast<float>(sampleOffset) * safeGlobalRate
               / static_cast<float>(getSampleRate()))));
        const auto voiceLfoPitch = settings.voiceLfoPitchSemitones == 0.0f
                                       ? 0.0f
                                       : voiceLfo * settings.voiceLfoPitchSemitones;
        const auto globalLfoPitch = settings.globalLfoPitchSemitones == 0.0f
                                        ? 0.0f
                                        : globalLfo * settings.globalLfoPitchSemitones;
        const auto voiceLfoFilter = settings.voiceLfoFilterAmount == 0.0f
                                        ? 0.0f
                                        : voiceLfo * settings.voiceLfoFilterAmount * 5.0f;
        const auto globalLfoFilter = settings.globalLfoFilterAmount == 0.0f
                                         ? 0.0f
                                         : globalLfo * settings.globalLfoFilterAmount * 5.0f;
        const auto auxEnvelopeValue = auxEnvelope.getNextSample();
        const auto auxEnvelopePitch = auxEnvelopeValue * settings.auxEnvelopePitchSemitones;
        const auto auxEnvelopeFilter = auxEnvelopeValue * settings.auxEnvelopeFilterAmount * 5.0f;
        const auto filterEnvelopeValue = filterEnvelope.getNextSample();
        const auto oscillator2PolyPitch = lastOscillator2Sample
                                          * settings.polyModOscillator2PitchSemitones;
        const auto filterEnvelopePolyPitch = filterEnvelopeValue
                                              * settings.polyModFilterEnvelopePitchSemitones;
        const auto patchOscillator2Pitch = lastOscillator2Sample
                                           * settings.patchOscillator2PitchSemitones;
        const auto patchFilterEnvelopePitch = filterEnvelopeValue
                                              * settings.patchFilterEnvelopePitchSemitones;
        const auto patchAuxiliaryEnvelopePitch = auxEnvelopeValue
                                                 * settings.patchAuxiliaryEnvelopePitchSemitones;
        const auto patchVoiceLfoPitch = voiceLfo * settings.patchVoiceLfoPitchSemitones;
        const auto patchGlobalLfoPitch = globalLfo * settings.patchGlobalLfoPitchSemitones;
        const auto oscillator1PulseWidth = juce::jlimit(
            0.05f,
            0.95f,
            settings.osc1PulseWidth + lastOscillator2Sample * settings.polyModOscillator2PulseWidth
                + filterEnvelopeValue * settings.polyModFilterEnvelopePulseWidth
                + lastOscillator2Sample * settings.patchOscillator2PulseWidth
                + filterEnvelopeValue * settings.patchFilterEnvelopePulseWidth
                + auxEnvelopeValue * settings.patchAuxiliaryEnvelopePulseWidth
                + voiceLfo * settings.patchVoiceLfoPulseWidth
                + globalLfo * settings.patchGlobalLfoPulseWidth);
        const auto oscillator1Shape = juce::jlimit(
            -1.0f,
            1.0f,
            settings.osc1Shape + lastOscillator2Sample * settings.polyModOscillator2Shape
                + filterEnvelopeValue * settings.polyModFilterEnvelopeShape
                + lastOscillator2Sample * settings.patchOscillator2Shape
                + filterEnvelopeValue * settings.patchFilterEnvelopeShape
                + auxEnvelopeValue * settings.patchAuxiliaryEnvelopeShape
                + voiceLfo * settings.patchVoiceLfoShape + globalLfo * settings.patchGlobalLfoShape);
        voiceLfoPhase = std::fmod(voiceLfoPhase + settings.voiceLfoRateHz / getSampleRate(), 1.0);
        // Continuous per-oscillator drift: independent slow random walks make
        // the two oscillators beat against each other like free-running VCOs.
        drift1State += driftCoefficient * (nextNoise() - drift1State);
        drift2State += driftCoefficient * (nextNoise() - drift2State);
        const auto drift1Cents = juce::jlimit(-driftLimit,
                                              driftLimit,
                                              drift1State * driftNormaliser
                                                  * settings.voiceDriftCents);
        const auto drift2Cents = juce::jlimit(-driftLimit,
                                              driftLimit,
                                              drift2State * driftNormaliser
                                                  * settings.voiceDriftCents);
        const auto currentMidiPitch = midiPitch.getNextValue();
        lastMidiPitch = currentMidiPitch;
        hasLastMidiPitch = true;
        const auto oscillator1Frequency = getOscillatorFrequency(currentMidiPitch + voiceLfoPitch
                                                                      + globalLfoPitch + auxEnvelopePitch
                                                                      + oscillator2PolyPitch
                                                                      + filterEnvelopePolyPitch
                                                                      + patchOscillator2Pitch
                                                                      + patchFilterEnvelopePitch
                                                                      + patchAuxiliaryEnvelopePitch
                                                                      + patchVoiceLfoPitch
                                                                      + patchGlobalLfoPitch
                                                                      + settings.sequencerPitchSemitones,
                                                                  settings.osc1Octave,
                                                                  settings.osc1Semitone,
                                                                  settings.osc1FineCents,
                                                                  drift1Cents + unisonOffsetCents);
        const auto oscillator2Frequency = settings.osc2LowFrequency
                                              ? static_cast<double>(settings.osc2LowFrequencyRateHz)
                                              : getOscillatorFrequency(currentMidiPitch + voiceLfoPitch
                                                                           + globalLfoPitch + auxEnvelopePitch,
                                                                       settings.osc2Octave,
                                                                       settings.osc2Semitone,
                                                                       settings.osc2FineCents,
                                                                       drift2Cents + unisonOffsetCents);
        float oscillator1Sample = 0.0f;
        const auto oscillator1Wrapped = oscillator1.advance(
            oscillator1Frequency,
            getSampleRate(),
            settings.osc1Waveform,
            oscillator1PulseWidth,
            oscillator1Shape,
            oscillator1Sample);

        if (settings.osc2HardSync && oscillator1Wrapped)
        {
            // Reset to the exact sub-sample wrap position of the master
            // oscillator so the sync pitch stays jitter-free.
            const auto increment1 = juce::jlimit(0.0,
                                                 0.49,
                                                 oscillator1Frequency / getSampleRate());
            const auto wrapFraction = increment1 > 0.0
                                          ? oscillator1.getPhase() / increment1
                                          : 0.0;
            oscillator2.syncReset(wrapFraction, oscillator2Frequency, getSampleRate());
        }

        float oscillator2Sample = 0.0f;
        oscillator2.advance(oscillator2Frequency,
                            getSampleRate(),
                            settings.osc2Waveform,
                            settings.osc2PulseWidth,
                            0.0f,
                            oscillator2Sample);
        lastOscillator2Sample = oscillator2Sample;

        // Band-limited sub oscillator: a polyBLEP square one octave below
        // oscillator 1, phase-locked like an analog divide-down sub.
        const auto subIncrement = juce::jlimit(0.0,
                                               0.49,
                                               oscillator1Frequency * 0.5 / getSampleRate());
        auto subSample = subPhase < 0.5 ? 1.0f : -1.0f;
        subSample += polyBlep(subPhase, subIncrement);
        subSample -= polyBlep(std::fmod(subPhase + 0.5, 1.0), subIncrement);
        subPhase += subIncrement;

        if (subPhase >= 1.0)
            subPhase -= 1.0;

        const auto mixedSample = oscillator1Sample * oscillator1Gain
                                 + oscillator2Sample * oscillator2Gain + subSample * subGain
                                 + nextNoise() * noiseGain;
        const auto drivenSample = useLadder
                                      ? mixedSample
                                      : std::tanh(mixedSample * drive) * driveNormaliser;
        auto filterEnvelopeAmount = settings.filterEnvelopeAmount
                                    + settings.filterEnvelopeCutoffAdditiveAmount;

        if (std::isfinite(settings.filterEnvelopeCutoffReplaceAmount))
            filterEnvelopeAmount = settings.filterEnvelopeCutoffAdditiveAmount
                                   + settings.filterEnvelopeCutoffReplaceAmount;

        const auto envelopeOctaves = filterEnvelopeAmount * filterEnvelopeValue * 5.0f;
        const auto oscillator2PolyLowPass = oscillator2Sample
                                             * settings.polyModOscillator2LowPassAmount * 5.0f;
        const auto filterEnvelopePolyLowPass = filterEnvelopeValue
                                                * settings.polyModFilterEnvelopeLowPassAmount * 5.0f;
        const auto oscillator2PolyHighPass = oscillator2Sample
                                              * settings.polyModOscillator2HighPassAmount * 5.0f;
        const auto filterEnvelopePolyHighPass = filterEnvelopeValue
                                                 * settings.polyModFilterEnvelopeHighPassAmount * 5.0f;
        const auto patchOscillator2HighPass = oscillator2Sample
                                              * settings.patchOscillator2HighPassAmount * 5.0f;
        const auto patchFilterEnvelopeHighPass = filterEnvelopeValue
                                                 * settings.patchFilterEnvelopeHighPassAmount * 5.0f;
        const auto patchAuxiliaryEnvelopeLowPass = auxEnvelopeValue
                                                    * settings.patchAuxiliaryEnvelopeLowPassAmount * 5.0f;
        const auto patchAuxiliaryEnvelopeHighPass = auxEnvelopeValue
                                                     * settings.patchAuxiliaryEnvelopeHighPassAmount * 5.0f;
        const auto patchVoiceLfoLowPass = voiceLfo * settings.patchVoiceLfoLowPassAmount * 5.0f;
        const auto patchVoiceLfoHighPass = voiceLfo * settings.patchVoiceLfoHighPassAmount * 5.0f;
        const auto patchGlobalLfoLowPass = globalLfo * settings.patchGlobalLfoLowPassAmount * 5.0f;
        const auto patchGlobalLfoHighPass = globalLfo * settings.patchGlobalLfoHighPassAmount * 5.0f;
        const auto modWheelOctaves = settings.modWheel * settings.modWheelCutoffAmount * 5.0f;
        const auto audioRateOctaves = juce::jlimit(-2.0f,
                                                   2.0f,
                                                   oscillator2Sample
                                                       * settings.oscillator2AudioCutoffAmount * 2.0f);
        const auto rawCutoff = settings.filterCutoffHz
                               * std::pow(2.0f,
                                          envelopeOctaves + keyTrackingOctaves + modWheelOctaves
                                              + audioRateOctaves + voiceLfoFilter + globalLfoFilter
                                              + auxEnvelopeFilter + oscillator2PolyLowPass
                                              + filterEnvelopePolyLowPass + patchAuxiliaryEnvelopeLowPass
                                              + patchVoiceLfoLowPass + patchGlobalLfoLowPass
                                              + settings.sequencerFilterOctaves);
        const auto cutoff = std::isfinite(rawCutoff)
                                ? juce::jlimit(20.0f,
                                               static_cast<float>(getSampleRate() * 0.45),
                                               rawCutoff)
                                : 20.0f;
        const auto rawHighPassCutoff = settings.highPassCutoffHz
                                       * std::pow(2.0f,
                                                  oscillator2PolyHighPass
                                                      + filterEnvelopePolyHighPass
                                                      + patchOscillator2HighPass
                                                      + patchFilterEnvelopeHighPass
                                                      + patchAuxiliaryEnvelopeHighPass
                                                      + patchVoiceLfoHighPass
                                                      + patchGlobalLfoHighPass);
        const auto highPassCutoff = std::isfinite(rawHighPassCutoff)
                                        ? juce::jlimit(20.0f,
                                                       static_cast<float>(getSampleRate() * 0.45),
                                                       rawHighPassCutoff)
                                        : 20.0f;
        const auto ampLevel = std::isfinite(settings.velocityAmpAmount)
                                  ? noteLevel * settings.velocityAmpAmount
                                  : noteLevel;
        const auto ampSample = juce::jlimit(0.0f, 1.0f, ampLevel)
                               * ampEnvelope.getNextSample();
        const auto outputSample = drivenSample * ampSample;

        if (! useLadder)
            lowPassFilter.setCutoffFrequency(cutoff);

        highPassFilter.setCutoffFrequency(highPassCutoff);

        // The ladder applies the mixer drive internally at 2x, so its input is
        // the undriven mix; the SVF keeps the legacy pre-driven signal.
        const auto processLowPass = [this, useLadder, cutoff, ladderResonance, drive](
                                        int channel, float input)
        {
            return useLadder ? ladderFilter.processSample(channel,
                                                          input,
                                                          cutoff,
                                                          ladderResonance,
                                                          drive)
                             : lowPassFilter.processSample(channel, input);
        };

        for (int channel = 0; channel < outputBuffer.getNumChannels(); ++channel)
        {
            const auto filterInput = filterFeedback.addDelayedSample(channel,
                                                                      outputSample,
                                                                      settings.filterFeedback);
            auto lowPassedSample = 0.0f;
            auto highPassedSample = 0.0f;

            switch (settings.filterRouting)
            {
                case FilterRoutingMode::serial:
                    lowPassedSample = processLowPass(channel, filterInput);
                    highPassedSample = highPassFilter.processSample(channel, lowPassedSample);
                    break;

                case FilterRoutingMode::reverseSerial:
                    highPassedSample = highPassFilter.processSample(channel, filterInput);
                    lowPassedSample = processLowPass(
                        channel,
                        useLadder ? highPassedSample : std::tanh(highPassedSample * 1.25f));
                    highPassedSample = lowPassedSample;
                    break;

                case FilterRoutingMode::parallel:
                    lowPassedSample = processLowPass(channel, filterInput);
                    highPassedSample = highPassFilter.processSample(channel, filterInput);
                    highPassedSample = 0.5f * (lowPassedSample + highPassedSample);
                    break;
            }

            filterFeedback.pushSample(channel, lowPassedSample);
            const auto panGain = channel == 0 ? leftGain : rightGain;
            outputBuffer.addSample(channel,
                                   startSample + sampleOffset,
                                   highPassedSample * panGain * settings.voiceOutputGain);
        }
    }

    if (! ampEnvelope.isActive())
    {
        lowPassFilter.reset();
        highPassFilter.reset();
        ladderFilter.reset();
        filterFeedback.reset();
        clearCurrentNote();
    }
}

void MonophonicVoice::updateEnvelopeParameters()
{
    ampEnvelope.setParameters({ settings.ampEnvelope.attack,
                                settings.ampEnvelope.decay,
                                settings.ampEnvelope.sustain,
                                settings.ampEnvelope.release });
    filterEnvelope.setParameters({ settings.filterEnvelope.attack,
                                   settings.filterEnvelope.decay,
                                   settings.filterEnvelope.sustain,
                                   settings.filterEnvelope.release });
    auxEnvelope.setParameters(settings.auxEnvelopeAttackSeconds,
                              settings.auxEnvelopeDecaySeconds,
                              settings.auxEnvelopeLoop);
}

double MonophonicVoice::getOscillatorFrequency(double midiPitchToUse,
                                               float octave,
                                               float semitone,
                                               float fineCents,
                                               float extraCents) const
{
    const auto pitchWheelSemitones = (static_cast<double>(pitchWheel) - 8192.0) / 8192.0 * 2.0;
    const auto oscillatorMidiPitch = midiPitchToUse + pitchWheelSemitones + octave * 12.0
                                     + semitone + fineCents / 100.0 + currentDriftCents / 100.0
                                     + extraCents / 100.0;
    return 440.0 * std::pow(2.0, (oscillatorMidiPitch - 69.0) / 12.0);
}

void MonophonicVoice::setPitchTarget(int midiNoteNumber,
                                     float velocity,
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

    midiPitch.reset(getSampleRate(), settings.voiceGlideSeconds);

    if (! hasLastMidiPitch || settings.voiceGlideSeconds <= 0.0f)
        midiPitch.setCurrentAndTargetValue(static_cast<double>(midiNoteNumber));
    else
    {
        midiPitch.setCurrentAndTargetValue(lastMidiPitch);
        midiPitch.setTargetValue(static_cast<double>(midiNoteNumber));
    }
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

class PerformanceSynthesiser final : public juce::Synthesiser
{
public:
    explicit PerformanceSynthesiser(const std::array<MonophonicVoice*, 6>& voicePoolToUse)
        : voicePool(voicePoolToUse)
    {
        setNoteStealingEnabled(true);
    }

    void setUnisonVoiceCount(int newCount)
    {
        unisonVoiceCount = juce::jlimit(1, static_cast<int>(voicePool.size()), newCount);
    }

    void setPlayMode(VoicePlayMode newMode)
    {
        if (mode == newMode)
            return;

        juce::Synthesiser::allNotesOff(0, false);
        clearHeldNotes();
        sustainPedals.fill(false);
        activeNote = -1;
        activeSustainHold = false;
        mode = newMode;
    }

    void noteOn(int midiChannel, int midiNoteNumber, float velocity) override
    {
        if (mode == VoicePlayMode::poly)
        {
            juce::Synthesiser::noteOn(midiChannel, midiNoteNumber, velocity);
            return;
        }

        rememberNote(midiChannel, midiNoteNumber, velocity);

        if (mode == VoicePlayMode::unison)
        {
            startUnison(midiChannel, midiNoteNumber, velocity);
            activeSustainHold = false;
            return;
        }

        if (activeNote < 0)
        {
            startPrimary(midiChannel, midiNoteNumber, velocity);
            activeSustainHold = false;
            return;
        }

        if (mode == VoicePlayMode::legato)
            primaryVoice()->retargetNote(midiNoteNumber, velocity, lastPitchWheelValues[midiChannel - 1]);
        else
            startPrimary(midiChannel, midiNoteNumber, velocity);

        activeChannel = midiChannel;
        activeNote = midiNoteNumber;
        activeSustainHold = false;
    }

    void noteOff(int midiChannel, int midiNoteNumber, float velocity, bool allowTailOff) override
    {
        if (mode == VoicePlayMode::poly)
        {
            juce::Synthesiser::noteOff(midiChannel, midiNoteNumber, velocity, allowTailOff);
            return;
        }

        const auto noteRemainsHeld = forgetNote(midiChannel, midiNoteNumber);

        if (noteRemainsHeld)
            return;

        if (midiChannel != activeChannel || midiNoteNumber != activeNote)
            return;

        if (sustainPedals[static_cast<size_t>(midiChannel - 1)])
        {
            activeSustainHold = true;
            return;
        }

        releaseOrRestoreHeldNote(velocity, allowTailOff);
    }

    void handleController(int midiChannel, int controllerNumber, int controllerValue) override
    {
        if (mode == VoicePlayMode::poly)
        {
            juce::Synthesiser::handleController(midiChannel, controllerNumber, controllerValue);
            return;
        }

        if (controllerNumber != 64)
        {
            juce::Synthesiser::handleController(midiChannel, controllerNumber, controllerValue);
            return;
        }

        const auto channel = juce::jlimit(1, 16, midiChannel);
        const auto wasDown = sustainPedals[static_cast<size_t>(channel - 1)];
        const auto isDown = controllerValue >= 64;
        sustainPedals[static_cast<size_t>(channel - 1)] = isDown;

        if (wasDown && ! isDown && activeSustainHold && activeChannel == channel)
            releaseOrRestoreHeldNote(0.0f, true);
    }

    void allNotesOff(int midiChannel, bool allowTailOff) override
    {
        juce::Synthesiser::allNotesOff(midiChannel, allowTailOff);

        if (midiChannel <= 0 || midiChannel == activeChannel)
        {
            clearHeldNotes();
            sustainPedals.fill(false);
            activeNote = -1;
            activeSustainHold = false;
        }
    }

private:
    struct HeldNote
    {
        int count = 0;
        float velocity = 0.0f;
        std::uint64_t order = 0;
    };

    struct NoteSelection
    {
        int channel = 1;
        int note = -1;
        float velocity = 0.0f;
        std::uint64_t order = 0;
    };

    static constexpr int heldNoteCount = 16 * 128;

    static int heldNoteIndex(int midiChannel, int midiNoteNumber)
    {
        return (juce::jlimit(1, 16, midiChannel) - 1) * 128 + juce::jlimit(0, 127, midiNoteNumber);
    }

    MonophonicVoice* primaryVoice() const noexcept
    {
        return voicePool.front();
    }

    void rememberNote(int midiChannel, int midiNoteNumber, float velocity)
    {
        auto& held = heldNotes[static_cast<size_t>(heldNoteIndex(midiChannel, midiNoteNumber))];
        ++held.count;
        held.velocity = velocity;
        held.order = ++noteOrder;
    }

    bool forgetNote(int midiChannel, int midiNoteNumber)
    {
        auto& held = heldNotes[static_cast<size_t>(heldNoteIndex(midiChannel, midiNoteNumber))];

        if (held.count > 0)
            --held.count;

        return held.count > 0;
    }

    NoteSelection newestHeldNote() const
    {
        NoteSelection newest;

        for (int channel = 1; channel <= 16; ++channel)
        {
            for (int note = 0; note < 128; ++note)
            {
                const auto& held = heldNotes[static_cast<size_t>(heldNoteIndex(channel, note))];

                if (held.count > 0 && held.order > newest.order)
                    newest = { channel, note, held.velocity, held.order };
            }
        }

        return newest;
    }

    void clearHeldNotes()
    {
        heldNotes.fill({});
    }

    void releaseOrRestoreHeldNote(float velocity, bool allowTailOff)
    {
        const auto fallback = newestHeldNote();

        if (fallback.note >= 0)
        {
            if (mode == VoicePlayMode::unison)
                startUnison(fallback.channel, fallback.note, fallback.velocity);
            else if (mode == VoicePlayMode::legato)
                primaryVoice()->retargetNote(fallback.note,
                                             fallback.velocity,
                                             lastPitchWheelValues[fallback.channel - 1]);
            else
                startPrimary(fallback.channel, fallback.note, fallback.velocity);

            activeChannel = fallback.channel;
            activeNote = fallback.note;
            activeSustainHold = false;
            return;
        }

        if (mode == VoicePlayMode::unison)
            stopUnison(velocity, allowTailOff);
        else
            stopVoice(primaryVoice(), velocity, allowTailOff);

        activeNote = -1;
        activeSustainHold = false;
    }

    void startPrimary(int midiChannel, int midiNoteNumber, float velocity)
    {
        if (primaryVoice()->isVoiceActive())
            stopVoice(primaryVoice(), 0.0f, false);

        startVoice(primaryVoice(), getSound(0).get(), midiChannel, midiNoteNumber, velocity);
        activeChannel = midiChannel;
        activeNote = midiNoteNumber;
    }

    void startUnison(int midiChannel, int midiNoteNumber, float velocity)
    {
        stopUnison(0.0f, false);

        for (int index = 0; index < unisonVoiceCount; ++index)
            startVoice(voicePool[static_cast<size_t>(index)],
                       getSound(0).get(),
                       midiChannel,
                       midiNoteNumber,
                       velocity);

        activeChannel = midiChannel;
        activeNote = midiNoteNumber;
    }

    void stopUnison(float velocity, bool allowTailOff)
    {
        for (auto* voice : voicePool)
        {
            if (voice->isVoiceActive())
                stopVoice(voice, velocity, allowTailOff);
        }
    }

    VoicePlayMode mode = VoicePlayMode::poly;
    int unisonVoiceCount = 6;
    int activeChannel = 1;
    int activeNote = -1;
    bool activeSustainHold = false;
    std::uint64_t noteOrder = 0;
    std::array<HeldNote, heldNoteCount> heldNotes {};
    std::array<bool, 16> sustainPedals {};
    const std::array<MonophonicVoice*, 6>& voicePool;
};

PolyphonicSynth::PolyphonicSynth()
{
    for (int index = 0; index < static_cast<int>(voices.size()); ++index)
        voices[static_cast<size_t>(index)] = new MonophonicVoice(index);

    synth = std::make_unique<PerformanceSynthesiser>(voices);

    for (auto* voice : voices)
        synth->addVoice(voice);

    synth->addSound(new MonophonicSound());
}

PolyphonicSynth::~PolyphonicSynth() = default;

void PolyphonicSynth::prepare(double sampleRate)
{
    synth->setCurrentPlaybackSampleRate(sampleRate);
}

void PolyphonicSynth::setSettings(const DryVoiceSettings& newSettings)
{
    synth->setPlayMode(newSettings.voicePlayMode);
    auto settings = newSettings;
    settings.unisonVoiceCount = juce::jlimit(1,
                                             static_cast<int>(voices.size()),
                                             settings.unisonVoiceCount);
    synth->setUnisonVoiceCount(settings.unisonVoiceCount);
    // Every play mode reserves full-polyphony headroom so simultaneous voices
    // sum toward unity instead of stacking to several times full scale.
    settings.voiceOutputGain = settings.voicePlayMode == VoicePlayMode::unison
                                  ? 1.0f / std::sqrt(static_cast<float>(settings.unisonVoiceCount))
                                  : 1.0f / std::sqrt(static_cast<float>(voices.size()));

    for (auto* voice : voices)
        voice->setSettings(settings);
}

void PolyphonicSynth::render(juce::AudioBuffer<float>& audio, juce::MidiBuffer& midi)
{
    synth->renderNextBlock(audio, midi, 0, audio.getNumSamples());
}
} // namespace gp2

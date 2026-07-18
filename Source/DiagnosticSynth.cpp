#include "DiagnosticSynth.h"

#include <cmath>

namespace gp2
{
bool DiagnosticSineVoice::canPlaySound(juce::SynthesiserSound* sound)
{
    return dynamic_cast<DiagnosticSineSound*>(sound) != nullptr;
}

void DiagnosticSineVoice::startNote(int midiNoteNumber,
                                    float velocity,
                                    juce::SynthesiserSound*,
                                    int currentPitchWheelPosition)
{
    midiNote = midiNoteNumber;
    pitchWheel = currentPitchWheelPosition;
    noteLevel = juce::jlimit(0.0f, 1.0f, velocity) * 0.15f;
    currentAngle = 0.0;
    updateAngleDelta();

    envelope.setSampleRate(getSampleRate());
    envelope.setParameters({ 0.005f, 0.0f, 1.0f, 0.030f });
    envelope.noteOn();
}

void DiagnosticSineVoice::stopNote(float, bool allowTailOff)
{
    if (allowTailOff)
    {
        envelope.noteOff();
    }
    else
    {
        envelope.reset();
        clearCurrentNote();
    }
}

void DiagnosticSineVoice::pitchWheelMoved(int newPitchWheelValue)
{
    pitchWheel = newPitchWheelValue;
    updateAngleDelta();
}

void DiagnosticSineVoice::controllerMoved(int, int)
{
}

void DiagnosticSineVoice::renderNextBlock(juce::AudioBuffer<float>& outputBuffer,
                                          int startSample,
                                          int numSamples)
{
    if (angleDelta == 0.0)
        return;

    for (int sample = 0; sample < numSamples; ++sample)
    {
        const auto value = noteLevel * envelope.getNextSample()
                           * static_cast<float>(std::sin(currentAngle));
        currentAngle += angleDelta;

        if (currentAngle >= juce::MathConstants<double>::twoPi)
            currentAngle -= juce::MathConstants<double>::twoPi;

        for (int channel = 0; channel < outputBuffer.getNumChannels(); ++channel)
            outputBuffer.addSample(channel, startSample + sample, value);
    }

    if (! envelope.isActive())
    {
        clearCurrentNote();
        angleDelta = 0.0;
    }
}

void DiagnosticSineVoice::updateAngleDelta()
{
    if (getSampleRate() <= 0.0)
        return;

    const auto pitchWheelSemitones = (static_cast<double>(pitchWheel) - 8192.0) / 8192.0 * 2.0;
    const auto frequency = 440.0 * std::pow(2.0,
                                            (static_cast<double>(midiNote) + pitchWheelSemitones - 69.0)
                                                / 12.0);
    angleDelta = juce::MathConstants<double>::twoPi * frequency / getSampleRate();
}

DiagnosticSynth::DiagnosticSynth()
{
    synth.setNoteStealingEnabled(true);

    for (int index = 0; index < 8; ++index)
        synth.addVoice(new DiagnosticSineVoice());

    synth.addSound(new DiagnosticSineSound());
}

void DiagnosticSynth::prepare(double sampleRate)
{
    synth.setCurrentPlaybackSampleRate(sampleRate);
}

void DiagnosticSynth::render(juce::AudioBuffer<float>& audio, juce::MidiBuffer& midi)
{
    synth.renderNextBlock(audio, midi, 0, audio.getNumSamples());
}
} // namespace gp2

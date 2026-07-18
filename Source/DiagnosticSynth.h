#pragma once

#include <juce_audio_processors/juce_audio_processors.h>

namespace gp2
{
class DiagnosticSineSound final : public juce::SynthesiserSound
{
public:
    bool appliesToNote(int) override { return true; }
    bool appliesToChannel(int) override { return true; }
};

class DiagnosticSineVoice final : public juce::SynthesiserVoice
{
public:
    bool canPlaySound(juce::SynthesiserSound* sound) override;
    void startNote(int midiNoteNumber,
                   float velocity,
                   juce::SynthesiserSound* sound,
                   int currentPitchWheelPosition) override;
    void stopNote(float velocity, bool allowTailOff) override;
    void pitchWheelMoved(int newPitchWheelValue) override;
    void controllerMoved(int controllerNumber, int newControllerValue) override;
    void renderNextBlock(juce::AudioBuffer<float>& outputBuffer,
                         int startSample,
                         int numSamples) override;

private:
    void updateAngleDelta();

    juce::ADSR envelope;
    double currentAngle = 0.0;
    double angleDelta = 0.0;
    float noteLevel = 0.0f;
    int midiNote = 69;
    int pitchWheel = 8192;
};

class DiagnosticSynth
{
public:
    DiagnosticSynth();

    void prepare(double sampleRate);
    void render(juce::AudioBuffer<float>& audio, juce::MidiBuffer& midi);

private:
    juce::Synthesiser synth;
};
} // namespace gp2

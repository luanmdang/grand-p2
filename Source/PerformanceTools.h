#pragma once

#include <juce_audio_processors/juce_audio_processors.h>

#include <array>
#include <atomic>
#include <cstdint>
#include <limits>

namespace gp2
{
enum class ArpeggiatorDirection : int
{
    up,
    down,
    upDown,
    random
};

struct PerformanceToolSettings
{
    bool arpeggiatorEnabled = false;
    bool arpeggiatorLatch = false;
    ArpeggiatorDirection arpeggiatorDirection = ArpeggiatorDirection::up;
    int arpeggiatorOctaves = 1;
    float arpeggiatorGate = 0.55f;
    float arpeggiatorSwing = 0.0f;
    bool sequencerEnabled = false;
    int sequencerLength = 16;
    float sequencerGate = 0.55f;
    float sequencerSwing = 0.0f;
};

struct PerformanceFrame
{
    float sequencerPitchSemitones = 0.0f;
    float sequencerFilterOctaves = 0.0f;
};

class PerformanceTools
{
public:
    static constexpr int maximumSteps = 64;
    static constexpr int notesPerStep = 4;

    PerformanceTools();

    void prepare(double sampleRate);
    PerformanceFrame process(const juce::MidiBuffer& input,
                             juce::MidiBuffer& output,
                             int numSamples,
                             const juce::AudioPlayHead::PositionInfo* position,
                             const PerformanceToolSettings& settings);

    juce::ValueTree createState() const;
    bool restore(const juce::ValueTree& state);
    bool setStep(int index, const std::array<int, notesPerStep>& notes, float pitchLane, float filterLane) noexcept;
    std::array<int, notesPerStep> getStepNotes(int index) const noexcept;
    void reset() noexcept;

private:
    struct Step
    {
        std::array<int, notesPerStep> notes { -1, -1, -1, -1 };
        float lanePitchSemitones = 0.0f;
        float laneFilterOctaves = 0.0f;
    };

    struct ClockFrame
    {
        double startPpq = 0.0;
        double ppqPerSample = 0.0;
        bool playing = true;
        bool transportJumped = false;
    };

    ClockFrame updateClock(int numSamples, const juce::AudioPlayHead::PositionInfo* position);
    void handleInput(const juce::MidiBuffer& input,
                     juce::MidiBuffer& output,
                     bool arpeggiatorEnabled);
    void renderArpeggiator(juce::MidiBuffer& output,
                           int numSamples,
                           const ClockFrame& clock,
                           const PerformanceToolSettings& settings);
    PerformanceFrame renderSequencer(juce::MidiBuffer& output,
                                     int numSamples,
                                     const ClockFrame& clock,
                                     const PerformanceToolSettings& settings);
    int chooseArpeggiatorNote(const PerformanceToolSettings& settings) noexcept;
    bool hasActiveSequencerNotes() const noexcept;
    void addNoteOff(juce::MidiBuffer& output, int note, int sampleOffset) noexcept;
    void addNoteOn(juce::MidiBuffer& output, int note, float velocity, int sampleOffset) noexcept;
    static int sampleOffsetForPpq(double ppq, const ClockFrame& clock, int numSamples) noexcept;
    static int wrapStep(int step, int length) noexcept;
    static std::uint64_t packStep(const Step& step) noexcept;
    static Step unpackStep(std::uint64_t packedStep) noexcept;

    std::array<std::atomic<std::uint64_t>, maximumSteps> packedSteps {};
    std::array<float, 128> heldVelocities {};
    std::array<float, 128> latchedVelocities {};
    double sampleRate = 44100.0;
    double fallbackPpq = 0.0;
    double lastHostPpq = 0.0;
    int lastArpeggiatorStep = std::numeric_limits<int>::min();
    int lastSequencerStep = std::numeric_limits<int>::min();
    int activeArpeggiatorNote = -1;
    std::array<int, notesPerStep> activeSequencerNotes { -1, -1, -1, -1 };
    double arpeggiatorNoteOffPpq = -1.0;
    double sequencerNoteOffPpq = -1.0;
    int arpeggiatorCursor = 0;
    int sequencerLength = 16;
    std::uint32_t randomState = 0x47503235u;
    bool wasPlaying = true;
};
} // namespace gp2

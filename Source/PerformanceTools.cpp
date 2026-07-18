#include "PerformanceTools.h"

#include <algorithm>
#include <cmath>
#include <limits>

namespace gp2
{
namespace
{
constexpr auto performanceState = "performanceTools";
constexpr auto sequenceLength = "sequenceLength";
constexpr auto sequenceStep = "step";
constexpr auto stepIndex = "index";
constexpr auto stepNotes = "notes";
constexpr auto stepPitchLane = "pitchLane";
constexpr auto stepFilterLane = "filterLane";
constexpr auto sixteenthPpq = 0.25;

double swingOffsetPpq(int step, float swing) noexcept
{
    return step % 2 == 0 ? 0.0 : sixteenthPpq * juce::jlimit(0.0f, 0.5f, swing) * 0.5;
}
} // namespace

PerformanceTools::PerformanceTools()
{
    constexpr std::array notes { 60, 64, 67, 72, 67, 64, 62, 65,
                                 69, 74, 69, 65, 62, 65, 69, 72 };

    for (int index = 0; index < static_cast<int>(notes.size()); ++index)
    {
        Step step;
        step.notes[0] = notes[static_cast<size_t>(index)];
        step.lanePitchSemitones = index % 8 == 0 ? 0.5f : 0.0f;
        step.laneFilterOctaves = index % 4 == 0 ? 0.25f : 0.0f;
        packedSteps[static_cast<size_t>(index)].store(packStep(step), std::memory_order_relaxed);
    }
}

std::uint64_t PerformanceTools::packStep(const Step& step) noexcept
{
    auto packed = std::uint64_t {};

    for (int index = 0; index < notesPerStep; ++index)
    {
        const auto encodedNote = static_cast<std::uint64_t>(step.notes[static_cast<size_t>(index)] + 1);
        packed |= encodedNote << (index * 8);
    }

    const auto pitch = static_cast<std::uint16_t>(juce::jlimit(
        -24576, 24576, static_cast<int>(std::round(step.lanePitchSemitones * 1024.0f))));
    const auto filter = static_cast<std::uint16_t>(juce::jlimit(
        -16384, 16384, static_cast<int>(std::round(step.laneFilterOctaves * 8192.0f))));
    packed |= static_cast<std::uint64_t>(pitch) << 32u;
    packed |= static_cast<std::uint64_t>(filter) << 48u;
    return packed;
}

PerformanceTools::Step PerformanceTools::unpackStep(std::uint64_t packedStep) noexcept
{
    Step step;

    for (int index = 0; index < notesPerStep; ++index)
        step.notes[static_cast<size_t>(index)] = static_cast<int>((packedStep >> (index * 8)) & 0xffu) - 1;

    step.lanePitchSemitones = static_cast<float>(static_cast<std::int16_t>(packedStep >> 32u)) / 1024.0f;
    step.laneFilterOctaves = static_cast<float>(static_cast<std::int16_t>(packedStep >> 48u)) / 8192.0f;
    return step;
}

void PerformanceTools::prepare(double newSampleRate)
{
    sampleRate = newSampleRate > 0.0 ? newSampleRate : 44100.0;
    reset();
}

void PerformanceTools::reset() noexcept
{
    fallbackPpq = 0.0;
    lastHostPpq = 0.0;
    lastArpeggiatorStep = std::numeric_limits<int>::min();
    lastSequencerStep = std::numeric_limits<int>::min();
    activeArpeggiatorNote = -1;
    activeSequencerNotes.fill(-1);
    arpeggiatorNoteOffPpq = -1.0;
    sequencerNoteOffPpq = -1.0;
    arpeggiatorCursor = 0;
    wasPlaying = true;
}

PerformanceTools::ClockFrame PerformanceTools::updateClock(
    int numSamples,
    const juce::AudioPlayHead::PositionInfo* position)
{
    ClockFrame frame;
    auto bpm = 120.0;

    if (position != nullptr)
        if (const auto hostBpm = position->getBpm())
            bpm = juce::jlimit(20.0, 300.0, *hostBpm);

    frame.ppqPerSample = bpm / 60.0 / sampleRate;

    if (position != nullptr && position->getPpqPosition().hasValue())
    {
        frame.startPpq = *position->getPpqPosition();
        frame.playing = position->getIsPlaying();
        frame.transportJumped = std::abs(frame.startPpq - lastHostPpq) > 0.5;
        lastHostPpq = frame.startPpq + frame.ppqPerSample * static_cast<double>(numSamples);
        fallbackPpq = lastHostPpq;
    }
    else
    {
        frame.startPpq = fallbackPpq;
        frame.playing = true;
        fallbackPpq += frame.ppqPerSample * static_cast<double>(numSamples);
    }

    if (frame.playing != wasPlaying)
        frame.transportJumped = true;

    wasPlaying = frame.playing;
    return frame;
}

void PerformanceTools::addNoteOff(juce::MidiBuffer& output, int note, int sampleOffset) noexcept
{
    if (note >= 0 && note <= 127)
        output.addEvent(juce::MidiMessage::noteOff(1, note), juce::jmax(0, sampleOffset));
}

void PerformanceTools::addNoteOn(juce::MidiBuffer& output,
                                 int note,
                                 float velocity,
                                 int sampleOffset) noexcept
{
    if (note >= 0 && note <= 127)
        output.addEvent(juce::MidiMessage::noteOn(1, note, juce::jlimit(0.0f, 1.0f, velocity)),
                        juce::jmax(0, sampleOffset));
}

void PerformanceTools::handleInput(const juce::MidiBuffer& input,
                                   juce::MidiBuffer& output,
                                   bool arpeggiatorEnabled)
{
    for (const auto metadata : input)
    {
        const auto& message = metadata.getMessage();

        if (message.isNoteOn())
        {
            const auto note = message.getNoteNumber();
            heldVelocities[static_cast<size_t>(note)] = message.getFloatVelocity();
            latchedVelocities[static_cast<size_t>(note)] = message.getFloatVelocity();
        }
        else if (message.isNoteOff())
            heldVelocities[static_cast<size_t>(message.getNoteNumber())] = 0.0f;

        if (! arpeggiatorEnabled || ! message.isNoteOnOrOff())
            output.addEvent(message, metadata.samplePosition);
    }
}

int PerformanceTools::sampleOffsetForPpq(double ppq,
                                          const ClockFrame& clock,
                                          int numSamples) noexcept
{
    if (clock.ppqPerSample <= 0.0)
        return 0;

    return juce::jlimit(0,
                        juce::jmax(0, numSamples - 1),
                        static_cast<int>(std::round((ppq - clock.startPpq) / clock.ppqPerSample)));
}

int PerformanceTools::chooseArpeggiatorNote(const PerformanceToolSettings& settings) noexcept
{
    std::array<int, 128> notes {};
    auto count = 0;
    const auto& velocities = settings.arpeggiatorLatch ? latchedVelocities : heldVelocities;

    for (int note = 0; note < 128; ++note)
        if (velocities[static_cast<size_t>(note)] > 0.0f)
            notes[static_cast<size_t>(count++)] = note;

    if (count == 0)
        return -1;

    const auto octaveCount = juce::jlimit(1, 4, settings.arpeggiatorOctaves);
    const auto countWithOctaves = count * octaveCount;
    auto selection = arpeggiatorCursor++;

    switch (settings.arpeggiatorDirection)
    {
        case ArpeggiatorDirection::up: break;
        case ArpeggiatorDirection::down: selection = countWithOctaves - 1 - selection; break;
        case ArpeggiatorDirection::upDown:
        {
            const auto span = juce::jmax(1, countWithOctaves * 2 - 2);
            selection %= span;
            if (selection >= countWithOctaves)
                selection = span - selection;
            break;
        }
        case ArpeggiatorDirection::random:
            randomState = randomState * 1664525u + 1013904223u;
            selection = static_cast<int>(randomState % static_cast<std::uint32_t>(countWithOctaves));
            break;
    }

    selection = ((selection % countWithOctaves) + countWithOctaves) % countWithOctaves;
    return juce::jlimit(0, 127, notes[static_cast<size_t>(selection % count)] + 12 * (selection / count));
}

bool PerformanceTools::hasActiveSequencerNotes() const noexcept
{
    return std::any_of(activeSequencerNotes.begin(), activeSequencerNotes.end(),
                       [](int note) { return note >= 0; });
}

int PerformanceTools::wrapStep(int step, int length) noexcept
{
    const auto safeLength = juce::jmax(1, length);
    const auto wrapped = step % safeLength;
    return wrapped < 0 ? wrapped + safeLength : wrapped;
}

void PerformanceTools::renderArpeggiator(juce::MidiBuffer& output,
                                          int numSamples,
                                          const ClockFrame& clock,
                                          const PerformanceToolSettings& settings)
{
    if (! settings.arpeggiatorEnabled || ! clock.playing)
    {
        if (activeArpeggiatorNote >= 0)
            addNoteOff(output, activeArpeggiatorNote, 0);
        activeArpeggiatorNote = -1;
        return;
    }

    const auto endPpq = clock.startPpq + clock.ppqPerSample * static_cast<double>(numSamples);

    if (arpeggiatorNoteOffPpq >= clock.startPpq && arpeggiatorNoteOffPpq < endPpq
        && activeArpeggiatorNote >= 0)
    {
        addNoteOff(output,
                   activeArpeggiatorNote,
                   sampleOffsetForPpq(arpeggiatorNoteOffPpq, clock, numSamples));
        activeArpeggiatorNote = -1;
    }

    const auto firstStep = static_cast<int>(std::floor(clock.startPpq / sixteenthPpq));
    const auto finalStep = static_cast<int>(std::floor((endPpq - 0.0000001) / sixteenthPpq));

    for (int step = firstStep; step <= finalStep; ++step)
    {
        const auto eventPpq = static_cast<double>(step) * sixteenthPpq
                              + swingOffsetPpq(step, settings.arpeggiatorSwing);

        if (eventPpq < clock.startPpq || eventPpq >= endPpq || step == lastArpeggiatorStep)
            continue;

        lastArpeggiatorStep = step;
        const auto sampleOffset = sampleOffsetForPpq(eventPpq, clock, numSamples);

        if (activeArpeggiatorNote >= 0)
            addNoteOff(output, activeArpeggiatorNote, sampleOffset);

        const auto note = chooseArpeggiatorNote(settings);
        activeArpeggiatorNote = note;

        if (note >= 0)
        {
            addNoteOn(output, note, 0.8f, sampleOffset);
            arpeggiatorNoteOffPpq = eventPpq
                                    + sixteenthPpq * juce::jlimit(0.05f, 1.0f, settings.arpeggiatorGate);
        }
    }
}

PerformanceFrame PerformanceTools::renderSequencer(juce::MidiBuffer& output,
                                                     int numSamples,
                                                     const ClockFrame& clock,
                                                     const PerformanceToolSettings& settings)
{
    PerformanceFrame frame;

    if (! settings.sequencerEnabled || ! clock.playing)
    {
        for (const auto note : activeSequencerNotes)
            addNoteOff(output, note, 0);
        activeSequencerNotes.fill(-1);
        return frame;
    }

    const auto endPpq = clock.startPpq + clock.ppqPerSample * static_cast<double>(numSamples);

    if (sequencerNoteOffPpq >= clock.startPpq && sequencerNoteOffPpq < endPpq
        && hasActiveSequencerNotes())
    {
        for (const auto note : activeSequencerNotes)
            addNoteOff(output, note, sampleOffsetForPpq(sequencerNoteOffPpq, clock, numSamples));
        activeSequencerNotes.fill(-1);
    }

    const auto currentStep = static_cast<int>(std::floor(clock.startPpq / sixteenthPpq));
    const auto currentPatternStep = unpackStep(packedSteps[static_cast<size_t>(wrapStep(currentStep, sequencerLength))].load(
        std::memory_order_acquire));
    frame.sequencerPitchSemitones = currentPatternStep.lanePitchSemitones;
    frame.sequencerFilterOctaves = currentPatternStep.laneFilterOctaves;
    const auto firstStep = currentStep;
    const auto finalStep = static_cast<int>(std::floor((endPpq - 0.0000001) / sixteenthPpq));

    for (int step = firstStep; step <= finalStep; ++step)
    {
        const auto eventPpq = static_cast<double>(step) * sixteenthPpq
                              + swingOffsetPpq(step, settings.sequencerSwing);

        if (eventPpq < clock.startPpq || eventPpq >= endPpq || step == lastSequencerStep)
            continue;

        lastSequencerStep = step;
        const auto patternStep = unpackStep(packedSteps[static_cast<size_t>(wrapStep(step, sequencerLength))].load(
            std::memory_order_acquire));
        frame.sequencerPitchSemitones = patternStep.lanePitchSemitones;
        frame.sequencerFilterOctaves = patternStep.laneFilterOctaves;
        const auto sampleOffset = sampleOffsetForPpq(eventPpq, clock, numSamples);

        for (const auto note : activeSequencerNotes)
            addNoteOff(output, note, sampleOffset);
        activeSequencerNotes.fill(-1);

        for (int noteIndex = 0; noteIndex < notesPerStep; ++noteIndex)
            if (const auto note = patternStep.notes[static_cast<size_t>(noteIndex)]; note >= 0)
            {
                addNoteOn(output, note, 0.8f, sampleOffset);
                activeSequencerNotes[static_cast<size_t>(noteIndex)] = note;
            }

        if (hasActiveSequencerNotes())
            sequencerNoteOffPpq = eventPpq
                                   + sixteenthPpq * juce::jlimit(0.05f, 1.0f, settings.sequencerGate);
    }

    return frame;
}

PerformanceFrame PerformanceTools::process(const juce::MidiBuffer& input,
                                            juce::MidiBuffer& output,
                                            int numSamples,
                                            const juce::AudioPlayHead::PositionInfo* position,
                                            const PerformanceToolSettings& settings)
{
    output.clear();
    sequencerLength = juce::jlimit(1, maximumSteps, settings.sequencerLength);
    const auto clock = updateClock(numSamples, position);

    if (clock.transportJumped)
    {
        if (activeArpeggiatorNote >= 0)
            addNoteOff(output, activeArpeggiatorNote, 0);
        for (const auto note : activeSequencerNotes)
            addNoteOff(output, note, 0);
        activeArpeggiatorNote = -1;
        activeSequencerNotes.fill(-1);
        lastArpeggiatorStep = std::numeric_limits<int>::min();
        lastSequencerStep = std::numeric_limits<int>::min();
    }

    handleInput(input, output, settings.arpeggiatorEnabled);
    renderArpeggiator(output, numSamples, clock, settings);
    return renderSequencer(output, numSamples, clock, settings);
}

bool PerformanceTools::setStep(int index,
                               const std::array<int, notesPerStep>& notes,
                               float pitchLane,
                               float filterLane) noexcept
{
    if (index < 0 || index >= maximumSteps || ! std::isfinite(pitchLane) || ! std::isfinite(filterLane)
        || std::abs(pitchLane) > 24.0f || std::abs(filterLane) > 2.0f)
        return false;

    for (const auto note : notes)
        if (note < -1 || note > 127)
            return false;

    Step step;
    step.notes = notes;
    step.lanePitchSemitones = pitchLane;
    step.laneFilterOctaves = filterLane;
    packedSteps[static_cast<size_t>(index)].store(packStep(step), std::memory_order_release);
    return true;
}

std::array<int, PerformanceTools::notesPerStep> PerformanceTools::getStepNotes(int index) const noexcept
{
    return index >= 0 && index < maximumSteps
        ? unpackStep(packedSteps[static_cast<size_t>(index)].load(std::memory_order_acquire)).notes
        : std::array<int, notesPerStep> { -1, -1, -1, -1 };
}

juce::ValueTree PerformanceTools::createState() const
{
    juce::ValueTree state(performanceState);
    state.setProperty(sequenceLength, sequencerLength, nullptr);

    for (int index = 0; index < maximumSteps; ++index)
    {
        const auto step = unpackStep(packedSteps[static_cast<size_t>(index)].load(std::memory_order_acquire));
        juce::ValueTree child(sequenceStep);
        child.setProperty(stepIndex, index, nullptr);
        juce::StringArray notes;

        for (const auto note : step.notes)
            notes.add(juce::String(note));

        child.setProperty(stepNotes, notes.joinIntoString(","), nullptr);
        child.setProperty(stepPitchLane, step.lanePitchSemitones, nullptr);
        child.setProperty(stepFilterLane, step.laneFilterOctaves, nullptr);
        state.addChild(child, -1, nullptr);
    }

    return state;
}

bool PerformanceTools::restore(const juce::ValueTree& state)
{
    if (! state.isValid() || ! state.hasType(performanceState) || ! state.hasProperty(sequenceLength)
        || state.getNumChildren() != maximumSteps)
        return false;

    const auto restoredLength = static_cast<int>(state.getProperty(sequenceLength));

    if (restoredLength < 1 || restoredLength > maximumSteps)
        return false;

    std::array<Step, maximumSteps> restoredSteps {};
    std::array<bool, maximumSteps> found {};

    for (const auto child : state)
    {
        if (! child.hasType(sequenceStep) || ! child.hasProperty(stepIndex)
            || ! child.hasProperty(stepNotes) || ! child.hasProperty(stepPitchLane)
            || ! child.hasProperty(stepFilterLane))
            return false;

        const auto index = static_cast<int>(child.getProperty(stepIndex));

        if (index < 0 || index >= maximumSteps || found[static_cast<size_t>(index)])
            return false;

        const auto noteText = juce::StringArray::fromTokens(child.getProperty(stepNotes).toString(), ",", "");

        if (noteText.size() != notesPerStep)
            return false;

        auto& step = restoredSteps[static_cast<size_t>(index)];

        for (int noteIndex = 0; noteIndex < notesPerStep; ++noteIndex)
        {
            const auto note = noteText[noteIndex].getIntValue();

            if (note < -1 || note > 127)
                return false;

            step.notes[static_cast<size_t>(noteIndex)] = note;
        }

        step.lanePitchSemitones = static_cast<float>(child.getProperty(stepPitchLane));
        step.laneFilterOctaves = static_cast<float>(child.getProperty(stepFilterLane));

        if (! std::isfinite(step.lanePitchSemitones) || ! std::isfinite(step.laneFilterOctaves)
            || std::abs(step.lanePitchSemitones) > 24.0f || std::abs(step.laneFilterOctaves) > 2.0f)
            return false;

        found[static_cast<size_t>(index)] = true;
    }

    if (std::find(found.begin(), found.end(), false) != found.end())
        return false;

    for (int index = 0; index < maximumSteps; ++index)
        packedSteps[static_cast<size_t>(index)].store(
            packStep(restoredSteps[static_cast<size_t>(index)]), std::memory_order_release);
    sequencerLength = restoredLength;
    return true;
}
} // namespace gp2

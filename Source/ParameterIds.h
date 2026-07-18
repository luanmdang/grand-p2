#pragma once

#include <juce_audio_processors/juce_audio_processors.h>

namespace gp2::parameter
{
inline constexpr auto stateRoot = "GrandProphet2State";
inline constexpr auto schemaVersion = "schemaVersion";
inline constexpr auto pluginVersion = "pluginVersion";
inline constexpr auto outputGainDb = "master.outputGainDb";
inline constexpr int currentStateSchemaVersion = 1;
inline constexpr int outputGainVersionHint = 1;

inline juce::AudioProcessorValueTreeState::ParameterLayout createLayout()
{
    juce::AudioProcessorValueTreeState::ParameterLayout layout;
    layout.add(std::make_unique<juce::AudioParameterFloat>(
        juce::ParameterID { outputGainDb, outputGainVersionHint },
        "Output Gain",
        juce::NormalisableRange<float> { -60.0f, 0.0f, 0.01f },
        -18.0f,
        juce::AudioParameterFloatAttributes().withLabel("dB")));
    return layout;
}
} // namespace gp2::parameter

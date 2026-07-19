// SPDX-License-Identifier: GPL-3.0-or-later
//
// Scalar port of the Huovilainen-model vintage ladder filter from Surge XT
// (surge-synthesizer/surge, src/common/dsp/filters/VintageLadders.cpp), which
// builds on Antti Huovilainen's non-linear Moog ladder model (DAFx-04) and the
// moogladders reference collection. Surge XT is GPL-3.0-or-later; see
// THIRD_PARTY_NOTICES.md.

#pragma once

#include <algorithm>
#include <array>
#include <cmath>

namespace gp2
{
inline float clampValue(float value, float low, float high) noexcept
{
    return std::min(std::max(value, low), high);
}

// Padé 7,8 tanh approximation, monotonic and bounded on the clamped range.
inline float fastTanh(float x) noexcept
{
    const auto clamped = clampValue(x, -4.0f, 4.0f);
    const auto squared = clamped * clamped;
    return clamped * (135135.0f + squared * (17325.0f + squared * (378.0f + squared)))
           / (135135.0f + squared * (62370.0f + squared * (3150.0f + 28.0f * squared)));
}

// Four-stage transistor ladder with per-stage tanh saturation. The core runs
// twice per sample (2x oversampled) on linearly interpolated input, so the
// drive nonlinearity applied at the filter input is oversampled as well.
class LadderFilter
{
public:
    void prepare(double newSampleRate) noexcept
    {
        sampleRate = newSampleRate > 0.0 ? newSampleRate : 44100.0;
        lastCutoff = -1.0f;
        lastResonance = -1.0f;
        reset();
    }

    void reset() noexcept
    {
        for (auto& channel : channels)
            channel = {};
    }

    float processSample(int channelIndex,
                        float input,
                        float cutoffHz,
                        float resonance,
                        float driveAmount) noexcept
    {
        updateCoefficients(cutoffHz, resonance);
        auto& state = channels[static_cast<size_t>(channelIndex) & 1u];
        const auto drive = std::max(1.0f, driveAmount);
        const auto driveNormaliser = 1.0f / fastTanh(drive);
        auto output = 0.0f;

        for (const auto position : { 0.5f, 1.0f })
        {
            const auto interpolated = state.lastInput + (input - state.lastInput) * position;
            const auto driven = fastTanh(interpolated * drive) * driveNormaliser;
            const auto feedbackInput = driven - resonanceQuad * state.delay[5];
            state.stage[0] = state.delay[0] + tune * (fastTanh(feedbackInput) - state.stageTanh[0]);
            state.delay[0] = state.stage[0];

            for (int stageIndex = 1; stageIndex < 4; ++stageIndex)
            {
                state.stageTanh[stageIndex - 1] = fastTanh(state.stage[stageIndex - 1]);
                state.stage[stageIndex] = state.delay[stageIndex]
                                          + tune
                                                * (state.stageTanh[stageIndex - 1]
                                                   - (stageIndex != 3
                                                          ? state.stageTanh[stageIndex]
                                                          : fastTanh(state.delay[stageIndex])));
                state.delay[stageIndex] = state.stage[stageIndex];
            }

            // Half-sample delay for phase compensation; also acts as the
            // decimation average for the internal 2x pass.
            state.delay[5] = (state.stage[3] + state.delay[4]) * 0.5f;
            state.delay[4] = state.stage[3];
            output = state.delay[5];
        }

        state.lastInput = input;

        if (! std::isfinite(output))
        {
            state = {};
            output = 0.0f;
        }

        return output * makeupGain;
    }

private:
    struct ChannelState
    {
        std::array<float, 4> stage {};
        std::array<float, 3> stageTanh {};
        std::array<float, 6> delay {};
        float lastInput = 0.0f;
    };

    void updateCoefficients(float cutoffHz, float resonance) noexcept
    {
        if (cutoffHz == lastCutoff && resonance == lastResonance)
            return;

        lastCutoff = cutoffHz;
        lastResonance = resonance;
        const auto clampedCutoff = clampValue(cutoffHz,
                                              20.0f,
                                              static_cast<float>(sampleRate) * 0.45f);
        // The core runs twice per sample, so the normalised frequency halves.
        const auto frequency = clampedCutoff / static_cast<float>(sampleRate) * 0.5f;
        const auto frequencyCorrection = ((1.8730f * frequency + 0.4955f) * frequency - 0.6490f)
                                             * frequency
                                         + 0.9988f;
        const auto resonanceCorrection = (-3.9364f * frequency + 1.8409f) * frequency + 0.9968f;
        constexpr auto twoPi = 6.283185307179586f;
        tune = 1.0f - std::exp(-twoPi * frequency * frequencyCorrection);
        const auto clampedResonance = clampValue(resonance, 0.0f, 1.1f);
        resonanceQuad = 4.0f * clampedResonance * resonanceCorrection;
        makeupGain = 1.0f + clampedResonance * 0.9f;
    }

    double sampleRate = 44100.0;
    float tune = 0.1f;
    float resonanceQuad = 0.0f;
    float makeupGain = 1.0f;
    float lastCutoff = -1.0f;
    float lastResonance = -1.0f;
    std::array<ChannelState, 2> channels {};
};
} // namespace gp2

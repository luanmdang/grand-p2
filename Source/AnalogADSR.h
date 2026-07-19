#pragma once

#include <algorithm>
#include <cmath>

namespace gp2
{
// Exponential-segment ADSR with analog RC-style curves (target-ratio design).
// API-compatible with the juce::ADSR usage in the voice: noteOn continues from
// the current level, so retriggers and voice steals do not click.
class AnalogADSR
{
public:
    struct Parameters
    {
        float attack = 0.01f;
        float decay = 0.12f;
        float sustain = 0.8f;
        float release = 0.3f;
    };

    void setSampleRate(double newSampleRate) noexcept
    {
        sampleRate = newSampleRate > 0.0 ? newSampleRate : 44100.0;
        recalculate();
    }

    void setParameters(const Parameters& newParameters) noexcept
    {
        parameters = newParameters;
        recalculate();
    }

    void noteOn() noexcept { stage = Stage::attack; }

    void noteOff() noexcept
    {
        if (stage != Stage::idle)
            stage = Stage::release;
    }

    void reset() noexcept
    {
        stage = Stage::idle;
        value = 0.0f;
    }

    bool isActive() const noexcept { return stage != Stage::idle; }

    float getNextSample() noexcept
    {
        switch (stage)
        {
            case Stage::attack:
                value = attackBase + value * attackCoefficient;

                if (value >= 1.0f)
                {
                    value = 1.0f;
                    stage = Stage::decay;
                }

                break;

            case Stage::decay:
                value = decayBase + value * decayCoefficient;

                if (value <= parameters.sustain)
                {
                    value = parameters.sustain;
                    stage = Stage::sustain;
                }

                break;

            case Stage::sustain:
                value = parameters.sustain;
                break;

            case Stage::release:
                value = releaseBase + value * releaseCoefficient;

                if (value <= 0.0f)
                {
                    value = 0.0f;
                    stage = Stage::idle;
                }

                break;

            case Stage::idle:
                break;
        }

        return value;
    }

private:
    enum class Stage
    {
        idle,
        attack,
        decay,
        sustain,
        release
    };

    float segmentCoefficient(float timeSeconds, float targetRatio) const noexcept
    {
        const auto samples = std::max(1.0,
                                      static_cast<double>(std::max(0.0f, timeSeconds))
                                          * sampleRate);
        return static_cast<float>(
            std::exp(-std::log((1.0 + static_cast<double>(targetRatio))
                               / static_cast<double>(targetRatio))
                     / samples));
    }

    void recalculate() noexcept
    {
        constexpr auto attackRatio = 0.3f;
        constexpr auto decayRatio = 0.0001f;
        attackCoefficient = segmentCoefficient(parameters.attack, attackRatio);
        attackBase = (1.0f + attackRatio) * (1.0f - attackCoefficient);
        decayCoefficient = segmentCoefficient(parameters.decay, decayRatio);
        decayBase = (parameters.sustain - decayRatio) * (1.0f - decayCoefficient);
        releaseCoefficient = segmentCoefficient(parameters.release, decayRatio);
        releaseBase = -decayRatio * (1.0f - releaseCoefficient);
    }

    Parameters parameters;
    double sampleRate = 44100.0;
    float value = 0.0f;
    float attackCoefficient = 0.0f;
    float attackBase = 0.0f;
    float decayCoefficient = 0.0f;
    float decayBase = 0.0f;
    float releaseCoefficient = 0.0f;
    float releaseBase = 0.0f;
    Stage stage = Stage::idle;
};
} // namespace gp2

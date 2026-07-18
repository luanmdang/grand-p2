#pragma once

#include <cmath>
#include <cstdint>

namespace gp2::ui_motion
{
enum class Level
{
    off = 0,
    reduced = 1,
    full = 2
};

inline constexpr auto stateProperty = "uiMotionLevel";

constexpr Level sanitizeLevel(int value) noexcept
{
    switch (value)
    {
        case static_cast<int>(Level::off): return Level::off;
        case static_cast<int>(Level::reduced): return Level::reduced;
        case static_cast<int>(Level::full): return Level::full;
        default: return Level::full;
    }
}

struct CableSample
{
    float weaveOffset = 0.0f;
    float sagOffset = 0.0f;
    float highlightPhase = 0.0f;
};

namespace detail
{
constexpr std::uint32_t mix(std::uint32_t value) noexcept
{
    value += 0x9e3779b9u;
    value = (value ^ (value >> 16u)) * 0x85ebca6bu;
    value = (value ^ (value >> 13u)) * 0xc2b2ae35u;
    return value ^ (value >> 16u);
}

constexpr double unit(std::uint32_t value) noexcept
{
    return static_cast<double>(value & 0x00ffffffu) / 16777216.0;
}

inline double wrapUnit(double value) noexcept
{
    value -= std::floor(value);
    return value < 0.0 ? value + 1.0 : value;
}
} // namespace detail

inline CableSample sampleCable(int slotIndex,
                               double elapsedSeconds,
                               Level level) noexcept
{
    if (level != Level::full)
        return {};

    const auto slot = static_cast<std::uint32_t>(slotIndex);
    const auto hashA = detail::mix(slot);
    const auto hashB = detail::mix(hashA ^ 0xa511e9b3u);
    const auto hashC = detail::mix(hashB ^ 0x63d83595u);
    const auto time = std::isfinite(elapsedSeconds) ? elapsedSeconds : 0.0;

    constexpr auto twoPi = 6.28318530717958647692;
    const auto phaseA = twoPi * (detail::unit(hashA) + time * (0.29 + 0.08 * detail::unit(hashB)));
    const auto phaseB = twoPi * (detail::unit(hashB) + time * (0.17 + 0.06 * detail::unit(hashC)));
    const auto phaseC = twoPi * (detail::unit(hashC) + time * (0.11 + 0.04 * detail::unit(hashA)));

    CableSample sample;
    sample.weaveOffset = static_cast<float>(1.08 * std::sin(phaseA)
                                             + 0.34 * std::sin(phaseB));
    sample.sagOffset = static_cast<float>(0.58 * std::sin(phaseB)
                                          + 0.24 * std::cos(phaseC));

    const auto highlight = detail::wrapUnit(detail::unit(hashC)
                                             + time * (0.13 + 0.04 * detail::unit(hashA)));
    sample.highlightPhase = static_cast<float>(highlight * 0.999999);
    return sample;
}
} // namespace gp2::ui_motion

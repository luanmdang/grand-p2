#pragma once

#include "PatchPort.h"
#include "PatchSlots.h"

#include <span>

namespace gp2
{
// A factory preset is a flat list of explicit real-world parameter values
// (only the ones that differ from the APVTS defaults) plus up to sixteen
// patch cables. Every cable must use a route accepted by
// validatePatchConnection; the test suite verifies this for the whole bank.
struct FactoryPresetParameter
{
    const char* id;
    float value;
};

struct FactoryPresetPatch
{
    PatchPortId source;
    PatchPortId destination;
    float amount;
    PatchConnectionMode mode;
};

struct FactoryPreset
{
    const char* name;
    const char* category;
    std::span<const FactoryPresetParameter> parameters;
    std::span<const FactoryPresetPatch> patches;
};

inline constexpr int factoryPresetCount = 31;

std::span<const FactoryPreset> getFactoryPresets() noexcept;
} // namespace gp2

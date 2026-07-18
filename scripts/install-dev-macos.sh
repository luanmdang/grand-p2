#!/usr/bin/env bash
set -euo pipefail

build_preset="${1:-macos-arm64-debug}"
configuration="${2:-Debug}"
artefacts_dir="build/${build_preset}/GrandProphet2_artefacts/${configuration}"
vst3_source="${artefacts_dir}/VST3/GRAND P2.vst3"
au_source="${artefacts_dir}/AU/GRAND P2.component"

if [[ ! -d "${vst3_source}" ]]; then
    vst3_source="$(find "${artefacts_dir}/VST3" -maxdepth 1 -type d -name '*.vst3' -print -quit 2>/dev/null || true)"
fi

if [[ ! -d "${au_source}" ]]; then
    au_source="$(find "${artefacts_dir}/AU" -maxdepth 1 -type d -name '*.component' -print -quit 2>/dev/null || true)"
fi
plugin_root="${HOME}/Library/Audio/Plug-Ins"

if [[ -z "${vst3_source}" || -z "${au_source}" || ! -d "${vst3_source}" || ! -d "${au_source}" ]]; then
    echo "Missing plug-in artifacts. Build ${build_preset} (${configuration}) first." >&2
    exit 1
fi

mkdir -p "${plugin_root}/VST3" "${plugin_root}/Components"
rm -rf "${plugin_root}/VST3/GRAND P2.vst3"
rm -rf "${plugin_root}/Components/GRAND P2.component"
rm -rf "${plugin_root}/VST3/Grand Prophet 2.vst3"
rm -rf "${plugin_root}/Components/Grand Prophet 2.component"
ditto "${vst3_source}" "${plugin_root}/VST3/GRAND P2.vst3"
ditto "${au_source}" "${plugin_root}/Components/GRAND P2.component"
killall -9 AudioComponentRegistrar >/dev/null 2>&1 || true

echo "Installed development VST3 and AU bundles to ${plugin_root}."

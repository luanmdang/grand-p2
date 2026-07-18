#!/usr/bin/env bash
set -euo pipefail

build_preset="${1:-macos-arm64-debug}"
configuration="${2:-Debug}"
artefacts_dir="build/${build_preset}/GrandProphet2_artefacts/${configuration}"
vst3_source="${artefacts_dir}/VST3/Grand Prophet 2.vst3"
au_source="${artefacts_dir}/AU/Grand Prophet 2.component"
plugin_root="${HOME}/Library/Audio/Plug-Ins"

if [[ ! -d "${vst3_source}" || ! -d "${au_source}" ]]; then
    echo "Missing plug-in artifacts. Build ${build_preset} (${configuration}) first." >&2
    exit 1
fi

mkdir -p "${plugin_root}/VST3" "${plugin_root}/Components"
rm -rf "${plugin_root}/VST3/Grand Prophet 2.vst3"
rm -rf "${plugin_root}/Components/Grand Prophet 2.component"
ditto "${vst3_source}" "${plugin_root}/VST3/Grand Prophet 2.vst3"
ditto "${au_source}" "${plugin_root}/Components/Grand Prophet 2.component"
killall -9 AudioComponentRegistrar >/dev/null 2>&1 || true

echo "Installed development VST3 and AU bundles to ${plugin_root}."

#!/usr/bin/env bash
set -euo pipefail

build_preset="${1:-macos-universal-release}"
configuration="Release"
identity="${GP2_CODESIGN_IDENTITY:-}"
notary_profile="${GP2_NOTARY_PROFILE:-}"
artefacts="build/${build_preset}/GrandProphet2_artefacts/${configuration}"
release_dir="build/${build_preset}/release"

if [[ -z "${identity}" || -z "${notary_profile}" ]]; then
  echo "Set GP2_CODESIGN_IDENTITY and GP2_NOTARY_PROFILE before signing a release." >&2
  exit 2
fi

cmake --preset "${build_preset}"
cmake --build --preset "${build_preset}" --parallel 2
ctest --preset "${build_preset}" --output-on-failure

mkdir -p "${release_dir}"
vst3_bundle="${artefacts}/VST3/GRAND P2.vst3"
au_bundle="${artefacts}/AU/GRAND P2.component"
standalone_bundle="${artefacts}/Standalone/GRAND P2.app"

if [[ ! -d "${vst3_bundle}" ]]; then vst3_bundle="$(find "${artefacts}/VST3" -maxdepth 1 -type d -name '*.vst3' -print -quit)"; fi
if [[ ! -d "${au_bundle}" ]]; then au_bundle="$(find "${artefacts}/AU" -maxdepth 1 -type d -name '*.component' -print -quit)"; fi
if [[ ! -d "${standalone_bundle}" ]]; then standalone_bundle="$(find "${artefacts}/Standalone" -maxdepth 1 -type d -name '*.app' -print -quit)"; fi

for bundle in "${vst3_bundle}" "${au_bundle}" "${standalone_bundle}"; do
  codesign --force --deep --options runtime --timestamp --sign "${identity}" "${bundle}"
  codesign --verify --deep --strict --verbose=2 "${bundle}"
done

ditto -c -k --keepParent "${vst3_bundle}" "${release_dir}/GRAND-P2-VST3-macos.zip"
ditto -c -k --keepParent "${au_bundle}" "${release_dir}/GRAND-P2-AU-macos.zip"
xcrun notarytool submit "${release_dir}/GRAND-P2-VST3-macos.zip" --keychain-profile "${notary_profile}" --wait
xcrun notarytool submit "${release_dir}/GRAND-P2-AU-macos.zip" --keychain-profile "${notary_profile}" --wait
xcrun stapler staple "${vst3_bundle}"
xcrun stapler staple "${au_bundle}"
(cd "${release_dir}" && shasum -a 256 *.zip > SHA256SUMS.txt)

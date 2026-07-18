# GRAND P2 release procedure

## Release gate

1. Run every configured unit test and stress render.
2. Build macOS universal Release and Windows x64 Release artifacts from the release tag.
3. Run pluginval at strictness 5 for every distributed VST3 and `auval` for the macOS AU.
4. Verify code signatures and architectures after packaging.
5. Run the documented clean-install, update, and rollback checks in the supported-host matrix.
6. Archive the exact unsigned and signed artifacts, their SHA-256 manifests, validation logs, and source commit.

## Signing

`scripts/release-macos.sh` expects a Developer ID Application identity and an existing notarytool keychain profile. It refuses to proceed without both values. `scripts/release-windows.ps1` expects a code-signing certificate thumbprint available to SignTool.

Signing credentials, notarization credentials, and customer telemetry are never stored in this repository.

## Rollback

Keep the previous signed installer and SHA-256 manifest available beside each release. Never reuse parameter IDs or lower the state schema. A previous plug-in binary may be reissued for rollback; newer sessions may not load into an older binary when their schema is newer.

# Compatibility matrix

| Platform | Architecture | Formats | Automated validation | Manual host smoke test |
| --- | --- | --- | --- | --- |
| macOS 13+ | arm64, x86_64 | VST3, AU, Standalone | CTest, pluginval 5, auval | Pending per release |
| Windows 10+ | x86_64 | VST3, Standalone | CTest, pluginval 5 | Pending per release |

The CI workflow builds and validates the matrix where runners provide the required platform. Manual DAW validation must cover scan, MIDI playback, automation, state recall, transport sync, and a clean reinstall before a public release.

Supported plug-in formats are intentionally limited to VST3, AU on macOS, and Standalone. AAX and CLAP are not release formats for 1.0.

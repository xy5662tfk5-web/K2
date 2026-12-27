# K2000 Reborn — macOS AU

An independent macOS build of [K2000 Reborn](https://github.com/rommix0/kurzweil-k2000-reborn), focused on Audio Units for Logic Pro on Intel Macs running macOS Monterey 12.7.6.

## Target

- Audio Unit v2 (`.component`) for Logic Pro.
- Intel x86_64; minimum macOS 12.0 (Monterey).
- Standalone and VST3 build targets retained where practical.
- Original K2000 emulation engine, front panel, MIDI, effects and five stereo outputs.
- ROM images are **not** included. Supply your own legally obtained K2000 ROM dumps.

## Build locally

Requires Xcode Command Line Tools, CMake 3.20+, and a C++17-capable Apple Clang toolchain. JUCE 8.0.16-security is fetched by CMake unless supplied locally.

```sh
cmake -S . -B build-mac -G Xcode \
  -DK2_BUILD_APP=ON \
  -DCMAKE_OSX_ARCHITECTURES=x86_64 \
  -DCMAKE_OSX_DEPLOYMENT_TARGET=12.0

cmake --build build-mac --config Release --target K2000Reborn_AU K2000Reborn_Standalone
```

The AU bundle is produced under `build-mac/app/K2000Reborn_artefacts/Release/AU/`. Copy `K2000 Reborn.component` to `~/Library/Audio/Plug-Ins/Components/`, then rescan Audio Units in Logic Pro.

## ROM setup

Open the plugin's **Settings** page and choose a folder containing your own K2000 ROM dumps. ROMs are not distributed with this repository.

## CI

GitHub Actions builds the Intel AU and Standalone artifacts for Monterey-compatible deployment. The CI artifact is a build package, not a signed/notarized installer.

## Upstream and licensing

This repository is based on the upstream project by Anthony C. Bartman:
https://github.com/rommix0/kurzweil-k2000-reborn

The upstream project is licensed under **GNU AGPL v3**. See [LICENSE](LICENSE) and retain the upstream notices. This independent build is not affiliated with Kurzweil or Young Chang.

## Status

The repository was created for the macOS port. Build and host-validation status will be recorded by GitHub Actions; do not treat an unrun or failed build as a working release.

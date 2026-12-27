# K2000 Reborn — macOS AU

An independent macOS port of [K2000 Reborn](https://github.com/rommix0/kurzweil-k2000-reborn), focused on an Audio Unit instrument for Logic Pro on Intel Macs running macOS Monterey 12.7.6.

## Build targets

- **AUv2** (`.component`) for Logic Pro.
- **Intel x86_64** build with macOS 12.0 (Monterey) deployment target.
- Standalone and VST3 are also built by CI.
- Original K2000 emulation engine, front panel, MIDI input/output, effects, sequencer and five stereo outputs.
- ROM images are **not** included. Supply your own legally obtained K2000 ROM dumps.

## Install from a CI build

1. Open the latest successful run in the repository's **Actions** tab.
2. Download the `K2000-Reborn-macOS-Intel` artifact.
3. Unzip it and copy `K2000 Reborn.component` to `~/Library/Audio/Plug-Ins/Components/`.
4. Restart Logic Pro or rescan Audio Units.
5. Open the plugin's **Settings** page and choose the folder containing your own K2000 ROM dumps.

The build is not signed or notarized. On first launch, macOS may require you to approve the locally built component in Privacy & Security.

## Build locally

Requires Xcode Command Line Tools, CMake 3.20+, and Apple Clang with C++17 support. JUCE 8.0.16-security is fetched by CMake unless supplied locally.

```sh
cmake -S . -B build-mac -G Xcode \
  -DK2_BUILD_APP=ON \
  -DCMAKE_OSX_ARCHITECTURES=x86_64 \
  -DCMAKE_OSX_DEPLOYMENT_TARGET=12.0

cmake --build build-mac --config Release --target K2000Reborn_AU K2000Reborn_VST3 K2000Reborn_Standalone
```

The AU bundle is produced under `build-mac/app/K2000Reborn_artefacts/Release/AU/`. The exact bundle name is `K2000 Reborn.component`.

## ROM setup

This macOS AU boots **K2000 OS v3.87C by default and requires its ROM set**. OS v1.0C remains available only as a manual switch when its ROMs are present. ROMs are not distributed with this repository. See [the upstream guide](https://github.com/rommix0/kurzweil-k2000-reborn/blob/main/docs/guide.md#1-rom-files) for the expected ROM filenames and common sample/effects ROMs.

## CI and validation

GitHub Actions builds the Intel AU, VST3 and Standalone targets, runs the repository tests, and validates the AU with Apple's `auval`. Build artifacts are published only for successful builds.

## Upstream and licensing

This repository is based on the upstream project by Anthony C. Bartman:
https://github.com/rommix0/kurzweil-k2000-reborn

The upstream project is licensed under **GNU AGPL v3**. See [LICENSE](LICENSE) and retain the upstream notices. This independent build is not affiliated with Kurzweil or Young Chang.

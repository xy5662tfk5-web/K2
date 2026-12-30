# K2000 Reborn 1.2.1 — macOS Intel AU / VST3 / Standalone

This build updates the emulator to upstream **v1.2.1** and adds the macOS Audio Unit (AUv2) format while retaining Intel x86_64 support for macOS Monterey 12.0 and later.

## Download from GitHub Actions

Open the latest successful **macOS Intel AU, VST3 and Standalone** run in Actions and download the artifact named:

`K2000-Reborn-v1.2.1-macOS-Intel-AU-VST3-Standalone`

The artifact contains three separate ZIP files:
- `K2000-Reborn-AU-Intel.zip` — `K2000 Reborn.component`
- `K2000-Reborn-VST3-Intel.zip` — `K2000 Reborn.vst3`
- `K2000-Reborn-Standalone-Intel.zip` — `K2000 Reborn.app`

## Install in Logic Pro

1. Unzip `K2000-Reborn-AU-Intel.zip`.
2. Copy `K2000 Reborn.component` to `~/Library/Audio/Plug-Ins/Components/`.
3. Restart Logic Pro or rescan Audio Units.
4. Add **K2000 Reborn** as a software instrument.
5. Open Settings and choose the folder containing your own K2000 ROM dumps.
6. A clean first start selects **OS v3.87C with Setup ROM v1.2TS** when available. In Settings, choose **K2VX 5.00**, **v1.0**, **v1.2TS**, or **v6.0** for OS v3.87C, or **OS 1.0C** for the older firmware. Each choice has separate persistent memory.

VST3 installs to `~/Library/Audio/Plug-Ins/VST3/` (or `/Library/Audio/Plug-Ins/VST3/` for all users). The Standalone app can be copied to Applications.

## ROM files

ROM images are **not included**. Supply your own legally obtained K2000 ROM dumps. The updated v1.2.1 engine supports OS v3.87C setup ROM variants (including v1.2TS, K2VX v5.00, v1.0 and v6.0), the optional K2000 + ROM combination, and OS v1.0C. See [the ROM guide](guide.md#1-rom-files) for exact files and naming-independent detection.

## Build locally

Requires Xcode Command Line Tools, CMake 3.20+, and JUCE 8.0.16-security (fetched by CMake).

```sh
cmake -S . -B build-mac -G Xcode \
  -DK2_BUILD_APP=ON \
  -DCMAKE_OSX_ARCHITECTURES=x86_64 \
  -DCMAKE_OSX_DEPLOYMENT_TARGET=12.0

cmake --build build-mac --config Release --parallel 3 \
  --target K2000Reborn_AU K2000Reborn_VST3 K2000Reborn_Standalone
```

The bundles are under `build-mac/app/K2000Reborn_artefacts/Release/` in the `AU`, `VST3`, and `Standalone` subfolders.

## Validation

CI runs the CMake tests and Apple's `auval` against the AU type/subtype/manufacturer tuple `aumu K2rb K2re`. Builds are unsigned developer builds and are not notarized. On first launch, macOS may ask you to approve the app/plugin in Privacy & Security.

## Upstream and licensing

Based on [K2000 Reborn by Anthony C. Bartman](https://github.com/rommix0/kurzweil-k2000-reborn), release v1.2.1. Licensed under GNU AGPL v3; retain the upstream notices in [LICENSE](../LICENSE). Not affiliated with Kurzweil or Young Chang.

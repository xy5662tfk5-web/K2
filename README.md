# K2000 Reborn 1.3.0 — macOS Intel

An independent Intel macOS build of [K2000 Reborn](https://github.com/rommix0/kurzweil-k2000-reborn), focused on Logic Pro and macOS Monterey. The sound-chip corrections from upstream v1.3.0 are included while retaining this repository's K2000 OS **3.87C default** and Intel build configuration.

## Build targets

- **Audio Unit v2** (`K2000 Reborn.component`) for Logic Pro and GarageBand.
- **VST3** (`K2000 Reborn.vst3`) for compatible DAWs.
- **Standalone** (`K2000 Reborn.app`).
- Intel **x86_64**, with a macOS **12.0 Monterey** deployment target.
- Original K2000 engine, front panel, MIDI input/output, effects, sequencer, and five stereo outputs.
- ROM images are **not included**. Supply your own legally obtained K2000 ROM dumps.

## Download from GitHub Actions

Open the repository's **Actions** tab and download the latest successful **K2000-Reborn-macOS-Intel** artifact. It contains three separate ZIP files:

1. `K2000-Reborn-AU-Intel.zip` — extract the `.component` bundle and copy it to `~/Library/Audio/Plug-Ins/Components/`.
2. `K2000-Reborn-VST3-Intel.zip` — extract the `.vst3` bundle and copy it to `~/Library/Audio/Plug-Ins/VST3/`.
3. `K2000-Reborn-Standalone-Intel.zip` — extract and run `K2000 Reborn.app`.

Restart or rescan your DAW after installing a plug-in. The build is not signed or notarized; macOS may require approval in **System Settings → Privacy & Security** or removal of the quarantine attribute before opening it.

## ROM setup

The emulator boots **K2000 OS v3.87C by default**. The Setup ROM selects the factory program bank; v1.2TS is preferred when present, while K2VX v5.00, v1.0 and v6.0 can be selected in Settings. OS v1.0C remains an optional manual switch.

Optional sample expansion boards are supported:
- **RM-1 Orchestral**: four 2 MB ROM chips; provides the sample data used by Orchestral programs 900–999 when paired with a compatible Setup ROM.
- **RM-2 Contemporary**: four 2 MB ROM chips; provides the sample data used by Contemporary programs 800–899 with K2VX v5.00.
- **K2VX v5.00 Setup ROM** also makes programs 600–799 available. The base v1.2TS Setup ROM alone exposes programs 1–199; installing sample boards without a matching Setup ROM does not add program numbers. A partial four-chip board is rejected.

ROM dumps are **not included**. Supply your own legally obtained K2000 ROM files. The app detects ROMs by their contents, not their filenames. The upstream [ROM guide](https://github.com/rommix0/kurzweil-k2000-reborn/blob/v1.3.0/docs/guide.md#1-rom-files) lists the required dumps and compatible Setup ROM combinations. The repository also includes `tools/get_roms.py` for validating/copying your own dumps and `tools/build_k2000_plus_rom.py` for building a combined v1.2TS + K2VX Setup ROM.

## Build locally

Requires Xcode Command Line Tools, CMake 3.20+, and Apple Clang with C++17 support. JUCE 8.0.16-security is fetched by CMake unless supplied locally.

```sh
cmake -S . -B build-mac -G Xcode \
  -DK2_BUILD_APP=ON \
  -DCMAKE_OSX_ARCHITECTURES=x86_64 \
  -DCMAKE_OSX_DEPLOYMENT_TARGET=12.0

cmake --build build-mac --config Release --parallel 3
ctest --test-dir build-mac -C Release --output-on-failure
```

GitHub Actions builds all three formats, runs the automated tests, validates the AU with Apple's `auval`, and publishes the three Intel ZIP files as the `K2000-Reborn-macOS-Intel` artifact.

## Upstream and licensing

This repository is based on the upstream project by Anthony C. Bartman:
https://github.com/rommix0/kurzweil-k2000-reborn

The upstream project is licensed under **GNU AGPL v3**. See [LICENSE](LICENSE) and retain all upstream notices. This independent build is not affiliated with Kurzweil or Young Chang.

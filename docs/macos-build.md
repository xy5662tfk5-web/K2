# macOS Intel build notes

This port keeps the upstream K2000 machine, engine and panel code. The format-specific change is in `app/CMakeLists.txt`: JUCE adds AU only on Apple platforms, leaving Windows/Linux VST3 and Standalone configuration unchanged.

## Compatibility

- AUv2 component, Intel x86_64.
- Deployment target macOS 12.0.
- Tested by CI on an Intel macOS runner; the AU is checked with `auval`.
- Logic Pro can use the AU as a MIDI-playable software instrument.

## Local build

```sh
cmake -S . -B build-mac -G Xcode \
  -DK2_BUILD_APP=ON \
  -DCMAKE_OSX_ARCHITECTURES=x86_64 \
  -DCMAKE_OSX_DEPLOYMENT_TARGET=12.0
cmake --build build-mac --config Release --parallel 3
ctest --test-dir build-mac -C Release --output-on-failure
```

To validate the AU locally, copy the built `K2000 Reborn.component` into `~/Library/Audio/Plug-Ins/Components/`, then run:

```sh
auval -v aumu K2re K2rb
```

The CI workflow packages the AU, VST3 and Standalone app separately.

## Runtime requirements

The macOS build boots **K2000 OS v3.87C by default**, and the Settings panel rejects a ROM folder that does not contain the complete 3.87C engine ROM pair and its required shared ROMs. OS v1.0C remains an optional manual switch only after a valid 3.87C ROM set is present. The plugin does not bundle ROM images; supply your own dumps. The plugin state stores the emulator memory and inserted disk images in the DAW project as implemented upstream.

# Changelog

## 1.3.0

- Portamento now switches a running voice to the destination sample and its playback rate, avoiding incorrect pitches across keymap zones.
- Stereo samples start both paired voices, so both channels of stereo programs are audible.
- The sample playback filter follows the response measured from a K2000, with regression tests for its frequency response.
- Optional **RM-1 Orchestral** and **RM-2 Contemporary** sample ROM boards are detected and mapped to their original sample banks; each complete four-chip module is validated.
- Recognizes Setup ROM v1.2TS, K2VX v5.00, v1.0 and v6.0, with separate program memories and matching expansion-bank behavior.
- Adds the `K2000 + ROM` Setup ROM builder for combining user-supplied v1.2TS and K2VX dumps.
- The macOS AU is additionally checked through JUCE's Audio Unit plugin host and Apple's auval.

This repository's macOS build remains Intel x86_64 with a macOS 12.0 (Monterey) deployment target. CI packages AU, VST3, and Standalone separately.

## 1.0.0

The first release: a standalone app and a VST3 for Windows and Linux.

- Runs the K2000's own operating system, v3.87C or v1.0C, and the firmware of its effects unit, from your ROM files. One
  version's files are enough; with both, Settings switches.
- 24 voices, all 31 algorithms, effects, sequencer, MIDI in and out, the DAW's clock.
- The front panel with its display, five octaves of keys, wheels, pressure and pedals, lettered
  like the original. The display can be light or dark.
- A level boost for the mix, up to 18 dB, that holds the peaks below full scale.
- A floppy and two SCSI drives: floppy, hard disk and CD images, and loose K2000, MIDI, WAV and AIFF files.
- 64 MB of sample RAM. Samples are saved with the DAW's project.
- Five stereo outputs: the mix, and the output pairs A to D.

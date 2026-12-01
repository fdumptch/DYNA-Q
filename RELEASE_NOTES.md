# DYNA-Q v0.1.0

The first release of DYNA-Q by FishCow AudioLab.

DYNA-Q is an eight-band parametric and dynamic equaliser plugin built
with JUCE 8.0.10.

## macOS downloads

Two separate Universal plugin packages are provided:

- **DYNA-Q-macOS-Universal-AU.zip** — Audio Unit component.
- **DYNA-Q-macOS-Universal-VST3.zip** — VST3 plugin.

Both packages include the DYNA-Q User Guide.

The Universal binaries contain both Intel (`x86_64`) and Apple Silicon
(`arm64`) architectures.

## Features

- Eight-band parametric equaliser.
- Bell, Low Shelf, High Shelf, Low Pass, High Pass, Notch and Band Pass
  filters.
- Selectable 6, 12 and 24 dB/octave filter slopes.
- Interactive frequency-response graph and spectrum analyser.
- Dynamic EQ with adjustable threshold, range, attack, release and
  upward/downward operation.
- Independent A/B processing banks and copy operations.
- Separate output gain for each bank.
- Stereo input and output peak metering.
- Host automation and plugin-state save/restore.
- INIT function and ALT-click control resets.
- Resizable editor with window-size persistence.

## Installation

Extract the ZIP archive for the format you intend to use.

For AU, copy `DYNA-Q.component` to:

    ~/Library/Audio/Plug-Ins/Components/

For VST3, copy `DYNA-Q.vst3` to:

    ~/Library/Audio/Plug-Ins/VST3/

Restart your DAW or rescan its plugins.

Install the format supported by your DAW. Installing both formats may
cause the plugin to appear twice in some hosts.

Refer to `USER_GUIDE.md` inside each package for detailed instructions.

## Validation status

- Universal AU and VST3 builds completed successfully.
- Both bundles verified to contain `x86_64` and `arm64` architectures.
- AU validation succeeded using `auval` on an Intel Mac.
- Plugin functionality has been tested in THE_LAB.
- VST3 host validation remains outstanding.
- Apple Silicon runtime validation remains outstanding.

The presence of an Apple Silicon binary does not imply that runtime
testing on Apple Silicon has been completed.

## macOS security notice

The macOS AU and VST3 releases are **not signed with an Apple
Developer ID certificate and have not been notarised by Apple**.
macOS Gatekeeper may therefore display a security warning or prevent
the plugin from loading.

DYNA-Q is published by FishCow AudioLab under the MIT licence.
Users can inspect the source code and verify downloaded release
packages using the published SHA-256 checksums.

Users may choose to approve the plugin through macOS security settings
or remove its quarantine attribute manually. Only proceed if you trust
the download source and are comfortable allowing the software to run.

Installation and security approval are entirely at the user's
discretion.

## Licence

MIT Licence. Copyright 2026 FishCow AudioLab.

# DYNA-Q — FishCow AudioLab

An eight-band parametric and dynamic equaliser plugin built with JUCE 8.0.10.

## Features

- Eight-band parametric equaliser.
- Bell, Low Shelf, High Shelf, Low Pass, High Pass, Notch and Band Pass filter types.
- Selectable filter slopes: 6, 12 and 24 dB/octave.
- Interactive frequency-response graph with selectable and colour-coded bands.
- Dynamic EQ with adjustable threshold, range, attack, release and direction.
- Real-time spectrum analyser and level metering.
- A/B processing banks with copy operations.
- Independent output gain for each bank.
- Host automation and session-state save/restore.
- INIT function to restore default settings.
- ALT-click reset for frequency, gain, Q and output gain controls.
- Editor window-size persistence.

## Supported formats

| Platform | Plugin formats |
|---|---|
| Linux | VST3 |
| macOS Intel | AU, VST3 |
| macOS Universal | AU, VST3 |

Universal macOS builds are intended to support both Intel and Apple Silicon Macs.

## Build requirements

- CMake 3.22 or newer
- C++17 compiler
- Ninja (recommended)
- JUCE 8.0.10 (fetched automatically by CMake)

## Linux

### Build

Install the required JUCE Linux development dependencies, then run:

    cmake -S . -B build -G Ninja -DCMAKE_BUILD_TYPE=Release
    cmake --build build --config Release

The VST3 bundle is produced under:

    build/DYNAQ_artefacts/Release/VST3/DYNA-Q.vst3

### Install

Copy the VST3 bundle into your user plugin directory:

    mkdir -p ~/.vst3
    cp -r build/DYNAQ_artefacts/Release/VST3/DYNA-Q.vst3 ~/.vst3/

Restart or rescan plugins in your DAW.

## macOS

The macOS build supports both Audio Unit (AU) and VST3 formats.

### Universal build — AU and VST3

To build both formats for Intel and Apple Silicon, run:

    cmake -S . -B build-universal \
      -DCMAKE_BUILD_TYPE=Release \
      -DCMAKE_OSX_ARCHITECTURES="x86_64;arm64" \
      -DDYNAQ_BUILD_VST3=ON \
      -DDYNAQ_BUILD_AU=ON

    cmake --build build-universal --config Release -j2

The expected output locations are:

    build-universal/DYNAQ_artefacts/Release/AU/DYNA-Q.component
    build-universal/DYNAQ_artefacts/Release/VST3/DYNA-Q.vst3

Universal builds must be validated on both Intel and Apple Silicon systems before being considered release-ready.

### Install AU

Copy the AU component into:

    ~/Library/Audio/Plug-Ins/Components/

For example:

    mkdir -p ~/Library/Audio/Plug-Ins/Components
    ditto "build-universal/DYNAQ_artefacts/Release/AU/DYNA-Q.component" "$HOME/Library/Audio/Plug-Ins/Components/DYNA-Q.component"

### Install VST3

Copy the VST3 bundle into:

    ~/Library/Audio/Plug-Ins/VST3/

For example:

    mkdir -p ~/Library/Audio/Plug-Ins/VST3
    ditto "build-universal/DYNAQ_artefacts/Release/VST3/DYNA-Q.vst3" "$HOME/Library/Audio/Plug-Ins/VST3/DYNA-Q.vst3"

Back up an existing plugin bundle before replacing it. Restart or rescan plugins in your DAW after installation.

## Build automation

GitHub Actions runs a Linux VST3 configure and build on pushes and pull requests targeting `main`. Successful workflow runs publish the VST3 bundle as a workflow artifact.

## macOS Security Notice

The macOS AU and VST3 releases are **not signed with an Apple Developer ID certificate and have not been notarised by Apple**. macOS Gatekeeper may therefore display a security warning or prevent the plugin from loading.

DYNA-Q is published by FishCow AudioLab under the MIT licence. Users can inspect the source code and verify release packages using the published SHA-256 checksums.

Users may choose to approve the plugin through macOS security settings or remove its quarantine attribute manually. Only proceed if you trust the download source and are comfortable allowing the software to run.

Installation and security approval are entirely at the user's discretion.

## Validation status

### Linux

- VST3 build successful.
- Eight-band operation and filter selection tested.
- A/B switching and copy operations tested.
- INIT behaviour tested.
- ALT-click resets and normal rotary operation tested.
- Plugin state recall and editor window-size persistence tested.

### macOS

- Intel AU build successful.
- AU validation successful using `auval`.
- Plugin functionality tested in THE_LAB.
- Universal AU and VST3 builds successful.
- Both Universal bundles verified to contain `x86_64` and `arm64` architectures.
- Universal AU validation successful using `auval`.
- VST3 build successful; host validation remains outstanding.
- Apple Silicon runtime validation remains outstanding.

## Releases

Downloadable plugin packages will be made available through GitHub Releases once the corresponding builds have been completed and validated.

Planned release packages:

- macOS Universal AU
- macOS Universal VST3
- Linux VST3

## Licence

MIT Licence. Copyright 2026 FishCow AudioLab.

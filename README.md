# DYNA-Q — FishCow AudioLab

Standalone JUCE 8.0.10 eight-band parametric equaliser prototype. This project is independent of RUIN.

## Current prototype
- Eight parametric peak-EQ bands.
- Per-band enable, frequency, gain and Q parameters.
- Interactive frequency/gain graph with selectable bands.
- Host automation parameters and session-state save/restore.
- VST3 on Linux and macOS; AU + VST3 on macOS.
- CMake-based build using JUCE 8.0.10.

Dynamic EQ, spectrum analysis, selectable filter shapes, channel modes, preset management and production QA remain future development.

## Build requirements
- CMake 3.22 or newer
- C++17 compiler
- Ninja (recommended)
- JUCE 8.0.10 is fetched automatically by CMake

## Linux build
Install the JUCE Linux development dependencies, then run:
```bash
cmake -S . -B build -G Ninja -DCMAKE_BUILD_TYPE=Release
cmake --build build --config Release
```

The VST3 bundle is produced under `build/DYNAQ_artefacts/Release/VST3/`.

## Build automation
GitHub Actions runs a Linux VST3 configure/build on pushes and pull requests targeting `main`. A successful run publishes the VST3 bundle as a workflow artifact.

## Validation status
The source has been recovered and the previously missing `createEditor()` implementation has been added. A local configure attempt in the ChatGPT working environment could not download JUCE because outbound DNS/network access to GitHub is unavailable. The project is **not yet build-verified**; use the GitHub Actions result as the next compilation check. Host compatibility, audio behaviour and macOS builds still require validation.

DYNA-Q is provided as-is, without any guarantee of functionality, ongoing maintenance or support. The author is under no obligation to respond to questions, bug reports, feature requests or requests for assistance.

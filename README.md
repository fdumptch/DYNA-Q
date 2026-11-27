# DYNA-Q — FishCow AudioLab

Standalone JUCE 8.0.10 eight-band parametric equaliser prototype. This project is independent of RUIN.

The initial source recovery and Linux build workflow are being added. The current prototype includes eight peak-EQ bands, host parameters and state persistence, an interactive frequency/gain graph, and VST3 support. Dynamic EQ, spectrum analysis, selectable filter shapes, channel modes and production validation remain future work.

## Build requirements
- CMake 3.22 or newer
- C++17 compiler
- Ninja (recommended)
- JUCE 8.0.10 is fetched automatically by CMake

## Linux build
```bash
cmake -S . -B build -G Ninja -DCMAKE_BUILD_TYPE=Release
cmake --build build --config Release
```

The VST3 bundle is produced under `build/DYNAQ_artefacts/Release/VST3/`.

## Status
Source recovery is in progress. Build status will be reported from the GitHub Actions workflow; do not treat the prototype as release-ready until it passes host and audio validation.
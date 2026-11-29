# DYNA-Q

**Standalone JUCE 8.0.10 eight-band parametric equaliser prototype.**

DYNA-Q is an independent audio plugin project. It is not part of, or dependent on, RUIN.

## Project features

- Eight parametric peak-EQ bands.
- Individual band enable, frequency, gain and Q controls.
- Interactive frequency-response graph with selectable bands.
- Host automation parameters.
- Session-state saving and restoration.
- VST3 support on Linux and macOS.
- AU and VST3 support on macOS.
- CMake-based build system using JUCE 8.0.10.

Dynamic EQ, spectrum analysis, selectable filter shapes, channel modes, preset management and production-level quality assurance are outside the scope of this prototype.

## Build requirements

- CMake 3.22 or newer
- C++17-compatible compiler
- Ninja (recommended)
- JUCE 8.0.10 (fetched automatically by CMake)

## Building on Linux

Install the required JUCE Linux development dependencies.

Configure the project:

```bash
cmake -S . -B build -G Ninja -DCMAKE_BUILD_TYPE=Release
```

Build:

```bash
cmake --build build --config Release
```

The VST3 bundle is produced under:

```text
build/DYNAQ_artefacts/Release/VST3/
```

## Build automation

GitHub Actions is configured to run a Linux VST3 configure and build. Successful workflow runs publish the resulting VST3 bundle as a downloadable workflow artifact.

## Development status

DYNA-Q is a prototype and has not been fully validated for production use.

Compilation, host compatibility, audio behaviour and macOS builds require further validation. A successful automated build, where available, does not by itself establish full host compatibility or production readiness.

## Support and maintenance

DYNA-Q is provided **as-is**, without guarantees of functionality, ongoing maintenance or technical support.

The author does not provide user support and is under no obligation to respond to:

- Questions or requests for assistance.
- Bug reports or troubleshooting requests.
- Feature requests or enhancement suggestions.
- Pull requests or requests to modify the project.

Users are responsible for building, testing, modifying and using the software at their own discretion. The repository is published as a source-code release, not as a supported product or a commitment to ongoing development.

## Licence

The DYNA-Q project source code is released under the **MIT License**. See the [LICENSE](LICENSE) file for the full licence text.

The MIT License permits use, modification and redistribution, including commercial use, subject to its conditions. It does not create any obligation for the author to provide support, maintenance or updates.

Third-party components and dependencies, including JUCE, remain subject to their own licences and terms. The DYNA-Q licence does not replace or override those terms.

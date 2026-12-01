# DYNA-Q User Guide

**FishCow AudioLab — Version 0.1.0**

DYNA-Q is an eight-band parametric and dynamic equaliser plugin.
It is available in VST3 format for Linux and in AU and VST3 formats
for macOS.

## 1. Getting Started

DYNA-Q is designed for mixing, tone shaping and frequency-dependent
dynamic processing.

Insert the plugin on an audio track or bus in a compatible DAW.

The interface contains:

- An interactive frequency-response graph.
- Eight independently adjustable EQ bands.
- A/B processing banks.
- Input and output stereo peak meters.
- Output gain and bypass controls.
- Dynamic EQ controls for supported bands.

The editor can be resized. Its dimensions are saved with the plugin
state and restored when the project is reopened.

## 2. The Frequency-Response Graph

The main graph displays the frequency response from 20 Hz to 20 kHz
and gain from -18 dB to +18 dB.

Each EQ band has its own colour and node.

### Selecting a band

Move the pointer over the graph to reveal the band nodes.

Click a node to select its band. The selected band's controls are
displayed in the control section below the graph.

### Adjusting a band using the graph

- Drag horizontally to change the band's centre or cutoff frequency.
- Drag vertically to change gain, where the selected filter supports
  gain adjustment.
- Hold Shift while dragging for finer adjustment.

The graph uses a logarithmic frequency scale.

The response curves show the individual enabled bands and the
combined EQ response.

A live input spectrum is displayed behind the EQ curves.

### Frequency and gain controls

The numeric value boxes below the rotary controls allow precise
adjustments.

The available ranges are:

| Control | Range | Default |
|---|---:|---:|
| Frequency | 20 Hz – 20 kHz | Band-dependent |
| Gain | -18 dB – +18 dB | 0 dB |
| Q | 0.1 – 12.0 | 0.707 |
| Output | -24 dB – +24 dB | 0 dB |

## 3. The Eight EQ Bands

DYNA-Q provides eight independent filter bands.

Each band has:

- An enable control labelled BAND ACTIVE.
- A selectable filter type.
- A frequency control.
- Gain and Q controls where supported.
- A selectable filter slope for low-pass and high-pass filters.
- Dynamic EQ controls when using a Bell filter.

All eight bands are enabled by default.

### Available filter types

| Filter | Description |
|---|---|
| Bell | Boosts or cuts a selected frequency range. |
| Low Shelf | Boosts or cuts frequencies below the selected frequency. |
| High Shelf | Boosts or cuts frequencies above the selected frequency. |
| Low Pass | Attenuates frequencies above the cutoff. |
| High Pass | Attenuates frequencies below the cutoff. |
| Notch | Attenuates a narrow frequency range. |
| Band Pass | Allows a selected frequency range to pass. |

Gain adjustment is available for Bell, Low Shelf and High Shelf
filters.

### Filter slopes

Low-pass and high-pass filters offer three slope settings:

- 6 dB/octave
- 12 dB/octave
- 24 dB/octave

The slope control is enabled only when a low-pass or high-pass
filter is selected.

## 4. Dynamic EQ

Dynamic EQ changes a band's gain in response to the level of the
incoming signal around that band's frequency.

Dynamic processing is available on Bell filters only.

Select a Bell filter and enable DYNAMIC ON to activate the feature.

### Dynamic controls

| Control | Range | Default |
|---|---:|---:|
| Threshold | -60 dB to 0 dB | -24 dB |
| Range | 0 dB to 18 dB | 3 dB |
| Attack | 0.1 ms to 100 ms | 10 ms |
| Release | 10 ms to 1000 ms | 100 ms |
| Direction | Downward / Upward | Downward |

### Threshold

Sets the detector level at which the dynamic processor begins to respond to the incoming signal.

### Range

Sets the maximum amount of dynamic gain change.

### Attack

Controls how quickly the dynamic response reacts when the detector
signal crosses the threshold.

### Release

Controls how quickly the dynamic response recovers after the
detector signal falls below the threshold.

### Direction

**Downward** reduces the band's gain when the detector signal
exceeds the threshold.

**Upward** increases the band's gain when the detector signal
exceeds the threshold.

Dynamic EQ is independent for each band and each A/B bank.

## 5. A/B Processing Banks

DYNA-Q provides two independent processing banks, labelled A and B.

Each bank stores its own:

- Eight-band filter settings.
- Band enable states.
- Dynamic EQ settings.
- Output gain.

Select A or B to switch between the two configurations.

### Copying settings

Use the copy buttons to duplicate one bank into the other:

- COPY A TO B copies all settings from A into B.
- COPY B TO A copies all settings from B into A.

Copying replaces the destination bank's existing settings.

This makes it possible to compare two different EQ configurations
or maintain alternative processing approaches.

## 6. Input and Output Metering

The upper section of the interface displays stereo peak meters.

Separate left and right readings are provided for:

- INPUT
- OUTPUT

The meter bars use a visual scale from -36 dBFS to +6 dBFS, with a visible
0 dBFS reference. Numeric peak readings show the actual level, including
values above +6 dBFS.

Meter colours indicate signal level:

- Green: below -12 dBFS.
- Amber: from -12 dBFS to below 0 dBFS.
- Red: 0 dBFS and above.

### Headroom display

The headroom indicator reports the current output peak level.

- HEADROOM indicates the remaining margin below 0 dBFS.
- OVER indicates the amount above 0 dBFS.
- A reading of -- indicates no measurable output peak.

The output gain control can be used to adjust the final level.

## 7. Bypass and INIT

### BYPASS

The BYPASS button switches the EQ processing in and out.

Use it to compare the processed signal with the bypassed signal.

### INIT

INIT restores both A and B banks to the default configuration.

This includes:

- All eight bands enabled.
- Band 1 set to High Pass.
- Bands 2–7 set to Bell.
- Band 8 set to Low Pass.
- Default band frequencies restored.
- Gain set to 0 dB.
- Q set to 0.707.
- Filter slopes set to 12 dB/octave.
- Dynamic EQ disabled.
- Dynamic EQ parameters restored to their defaults.
- Both output gains set to 0 dB.
- Bypass switched off.

INIT preserves the currently selected A/B bank.

## 8. ALT-Click Reset

Hold the Alt key (Option on macOS) and click one of the supported
rotary controls to restore its default value.

| Control | Reset value |
|---|---:|
| Frequency | Default frequency for the selected band |
| Gain | 0 dB |
| Q | 0.707 |
| Output | 0 dB |

Normal dragging continues to work without the Alt key.

## 9. Saving and Recalling Settings

DYNA-Q uses the DAW's plugin-state system.

The plugin saves its parameter values, both A/B banks, selected
bank, bypass state and editor dimensions as part of its state.

Save the DAW project or use the DAW's preset system to retain and
recall plugin configurations.

## 10. macOS Installation

The macOS release packages contain Universal binaries supporting
Intel and Apple Silicon architectures.

### Audio Unit (AU)

Copy `DYNA-Q.component` into:

    ~/Library/Audio/Plug-Ins/Components/

### VST3

Copy `DYNA-Q.vst3` into:

    ~/Library/Audio/Plug-Ins/VST3/

Restart the DAW or rescan its plugins after installation.

### macOS Security Notice

DYNA-Q is distributed as a free, open-source audio plugin.

The macOS AU and VST3 releases are **not signed with an Apple
Developer ID certificate and have not been notarised by Apple**.

Consequently, macOS Gatekeeper may display a security warning or
prevent the plugin from loading.

DYNA-Q is published by FishCow AudioLab under the MIT licence.
Users can inspect the source code and verify downloaded release
packages using the published SHA-256 checksums.

If macOS blocks the plugin, an **Open Anyway** option may be available
under System Settings > Privacy & Security. Alternatively, users who
trust the download may remove its quarantine attribute manually after
extracting and installing the plugin.

For a trusted download, the quarantine attribute can be removed
from the extracted plugin bundle using Terminal:

For AU:

    xattr -dr com.apple.quarantine "$HOME/Library/Audio/Plug-Ins/Components/DYNA-Q.component"

For VST3:

    xattr -dr com.apple.quarantine "$HOME/Library/Audio/Plug-Ins/VST3/DYNA-Q.vst3"

These commands remove the quarantine attribute from the specified
plugin bundle. They do not disable Gatekeeper globally.

Only proceed if you trust the source of your download and are
comfortable allowing the software to run.

**Installation and security approval are entirely at the user's
discretion.**

## 11. Linux Installation

Copy the VST3 bundle into:

    ~/.vst3/

For example:

    mkdir -p ~/.vst3
    cp -r DYNA-Q.vst3 ~/.vst3/

Restart the DAW or rescan its plugins.

## 12. Project and Licence

DYNA-Q is developed by FishCow AudioLab.

The project is distributed under the MIT Licence.

Copyright 2026 FishCow AudioLab.

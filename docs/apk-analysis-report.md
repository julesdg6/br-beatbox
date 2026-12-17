# Rhythmo Lab APK Analysis Report

## Overview
Analysis of the official Rhythmo Lab Android app (io.rhythmo.rhythmolab) to understand the communication protocol between the BeatBox hardware and the companion app.

## APK Information
- **Package Name**: io.rhythmo.rhythmolab
- **Version**: 0.0.15 (version code 15)
- **Main Activity**: com.rmsl.juce.JuceActivity
- **Framework**: JUCE (C++ framework for audio applications)
- **File Size**: ~8MB (main APK), ~34MB (XAPK with config files)

## Key Findings

### 1. Architecture
The app is built using the **JUCE framework**, which is a popular C++ framework for creating cross-platform audio applications. This suggests:
- The app likely handles MIDI communication at the native C++ level
- Audio processing and sample management are handled natively
- The Android Java/Kotlin layer is minimal (mostly just the JUCE wrapper)

### 2. Permissions Analysis
The app requests these permissions:
- `android.permission.READ_EXTERNAL_STORAGE` - For loading samples
- `android.permission.WRITE_EXTERNAL_STORAGE` - For saving projects/presets
- `android.permission.INTERNET` - For cloud features/updates
- `android.permission.RECORD_AUDIO` - For sample recording feature
- `android.permission.CHANGE_WIFI_MULTICAST_STATE` - Possibly for device discovery

**Notable**: No explicit Bluetooth or MIDI permissions are requested, suggesting:
- MIDI communication might be handled via USB OTG (wired connection)
- Or BLE communication is handled through the JUCE native layer without explicit Android permissions

### 3. Content Analysis
The APK contains:
- **1 DEX file** (classes.dex) - Minimal Java/Kotlin code
- **22 WAV files** - Preloaded sample bank (bass, chord, hat samples)
- **5 XML files** - Standard Android config files
- **15 PNG files** - App icons and UI assets

**Sample Bank Structure**:
- bass_1.wav through bass_8.wav (8 bass samples)
- chord_1.wav through chord_4.wav (4 chord samples) 
- hat_1.wav through hat_3.wav (3 hi-hat samples)
- Plus additional samples for complete drum kit

### 4. MIDI Implementation Insights
Since the app uses JUCE framework and shows minimal Java MIDI code, the MIDI implementation is likely:
- Handled in native C++ code within the JUCE library
- Uses JUCE's built-in MIDI support (JUCE::MidiMessage, JUCE::MidiInput/Output)
- Communicates with BeatBox via USB MIDI class-compliant protocol

### 5. Feature Set (from website analysis)
Based on the Rhythmo website, the app provides:
- **Performance Page**: 64 programmable drum pads (4 groups × 16 pads)
- **Sequencer Page**: 16-step workflow, 64 patterns per project (16 patterns × 4 groups)
- **Sampler Page**: Record samples, basic editing (splicing, trimming)
- **File Management**: Upload samples, save pad layouts as presets
- **Layering Page**: (Coming soon) Stitch sequences together

## Implications for BR-BeatBox Web App

### 1. Communication Protocol
The official app likely uses standard USB MIDI protocol with:
- Note On/Off messages for pad triggering
- Control Change (CC) messages for encoders and joystick
- Possible SysEx messages for mode switching and configuration

### 2. State Synchronization
Since the hardware has no display, the app must:
- Send configuration commands to hardware (mode changes, pattern selection)
- Receive state updates from hardware (button presses, encoder movements)
- Maintain synchronized state between app UI and hardware

### 3. Sample Management
The app handles sample loading and management, suggesting:
- Hardware triggers MIDI notes/CC messages
- App maps these to specific samples or synthesizer parameters
- Sample banks can be loaded/unloaded dynamically

### 4. Web App Strategy
For our BR-BeatBox web companion app, we should:
- Use Web MIDI API for direct hardware communication
- Implement similar 4-group, 16-pad layout as official app
- Support pattern storage and recall (16-step sequencer)
- Provide sample management interface
- Handle mode switching via SysEx or CC messages

## Reverse Engineering Limitations
The analysis was limited by:
- JUCE framework hiding MIDI implementation in native C++ code
- Minimal Java/Kotlin layer to analyze
- No explicit MIDI protocol documentation in the APK
- Native libraries not included in the main APK (likely in config.arm64_v8a.apk)

## Recommended Next Steps
1. **Network Traffic Analysis**: Monitor USB/BLE traffic between official app and hardware
2. **MIDI Protocol Documentation**: Create specification based on observed behavior
3. **Web MIDI Implementation**: Build proof-of-concept web app using Web MIDI API
4. **State Sync Protocol**: Design robust state synchronization mechanism

## Conclusion
The Rhythmo Lab app uses a sophisticated JUCE-based architecture with native MIDI handling. While direct protocol extraction was limited, the analysis confirms that standard USB MIDI protocols are likely used, making it feasible to build a compatible web companion app using Web MIDI API.
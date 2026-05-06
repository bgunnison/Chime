# Chime

`Chime` is a VST3 instrument that physically models a struck bar.

This version has:

- MIDI note input
- a simple modal synthesis engine tuned like a struck cylindrical bar / chime
- long natural decay so notes continue to ring after note-off
- a UI logarithmic `DECAY` and per-note random `DETUNE` 
- CHARACTER selections produce different material emulations 


## Build

Requirements:

- Visual Studio with C++ build tools
- CMake 3.20+
- Steinberg VST3 SDK
- `VST3_SDK_ROOT` set, for example `C:\projects\ableplugs\vst3sdk`

Build both Debug and Release:

```bat
build.bat
```

Create a zip from the Release bundle:

```bat
release.bat
```

## VST3 Release Zip

`release.bat` creates `Chime.vst3.zip` in the project root from the Release VST3 bundle at:

```text
build\VST3\Release\Chime.vst3
```

The zip contains the complete `Chime.vst3` bundle, including the plugin binary, `chime.uidesc`, and `logo_strip.png`.

To install the release build, extract `Chime.vst3` from the zip and place it in your VST3 plugin folder, for example:

```text
C:\Program Files\Common Files\VST3
```

Then rescan plugins in your DAW.

# Chime

`Chime` is a minimal VST3 instrument scaffolded from the `C:\projects\ableplugs\breathalyzer` template and reduced to the smallest useful shape for a first-pass physical model.

This first version has:

- no custom UI yet
- no automatable parameters yet
- MIDI note input
- a simple modal synthesis engine tuned like a struck cylindrical bar / chime
- long natural decay so notes continue to ring after note-off
- a compact VSTGUI editor with logarithmic `DECAY` and per-note random `DETUNE` sliders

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

Deploy to `C:\ProgramData\vstplugins`:

```bat
deploy.bat
```

Create a zip from the Release bundle:

```bat
release.bat
```

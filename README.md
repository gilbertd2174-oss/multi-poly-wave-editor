# Multi/Poly Wave Editor (Windows Standalone & VST3)

A C++ / JUCE project for converting, slicing, drawing, and formatting `.WAV` files into **Korg Multi/Poly** wavetables (**2,048 samples per frame**, up to **64 frames**, exported as **16-bit mono PCM `.WAV`**).

## Features
- **Korg Multi/Poly Wavetable Geometry:** Enforces `2048` samples/frame and `1..64` frames (`<= 131,072` samples per wavetable).
- **Pitch-Cycle Detection & Zero-Crossing Slicing:** Estimates fundamental frequency via autocorrelation so frame boundaries align cleanly with waveform cycles.
- **Interactive Waveform Drawing & Morphing:** Click or drag directly on the canvas to sculpt the active frame, scrub `Morph Position` (`0.0–1.0`), and audition live MIDI notes.
- **Mono 16-Bit PCM Export:** Writes `.WAV` files ready for import via the **Korg multi/poly Editor/Librarian** (with hardware **USB Network** set to **NCM**).
- **Dual Targets & Automated Releases:** Builds both a Windows Standalone `.exe` and a `.vst3` plugin via GitHub Actions, and publishes downloadable `.zip` binaries automatically when a `v*` Git tag is pushed.

## Project Layout
```text
multipoly-wave-editor/
├── .github/workflows/build-windows.yml
├── CMakeLists.txt
├── README.md
└── Source/
    ├── WavetableBuffer.h
    ├── PluginProcessor.h
    ├── PluginProcessor.cpp
    ├── PluginEditor.h
    └── PluginEditor.cpp
```

## Building Locally on Windows
Requires **Visual Studio 2022** (Desktop development with C++) and **CMake 3.22+**.

```powershell
cmake -B build -G "Visual Studio 17 2022" -A x64
cmake --build build --config Release
```

### Build Outputs
- **Standalone `.exe`:** `build\MultiPolyWaveEditor_artefacts\Release\Standalone\MultiPolyWaveEditor.exe`
- **VST3 plugin:** `build\MultiPolyWaveEditor_artefacts\Release\VST3\MultiPolyWaveEditor.vst3`

Copy the `.vst3` folder to `C:\Program Files\Common Files\VST3\` (or add the build VST3 folder to your DAW's scan path).

## Pushing to GitHub & Creating a Release
```bash
git init
git add .
git commit -m "Add pitch-cycle slicing, waveform drawing, and release workflow"
git branch -M main
git remote add origin https://github.com/<your-username>/multipoly-wave-editor.git
git push -u origin main
```

To trigger a GitHub Release with attached Windows Standalone `.exe` and `.vst3` zip archives:
```bash
git tag v0.1.0
git push origin v0.1.0
```

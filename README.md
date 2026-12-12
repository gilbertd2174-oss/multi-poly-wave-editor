# Multi/Poly Wave Editor (Windows Standalone & VST3)

A C++ / JUCE project for converting, slicing, drawing, and formatting `.WAV` files into wavetables across multiple synthesizers—including **Korg** wavetable/modeling instruments (**2,048** samples/frame, up to **64** frames), **Ableton Wavetable** (**1,024** samples/frame), **Serum / Vital / Pigments / Hive** (**2,048** samples/frame), **Waldorf Blofeld / Retro 128** (**128** samples/frame), and custom sample-per-frame targets (**128**, **256**, **512**, **1024**, **2048**, **4096**).

## Features
- **Quick Instrument Selector:** Grouped or fast-filtered **Instrument Selection** dropdown with a target filter (**All**, **Korg**, **Soft Synths**, **Hardware & Eurorack**) and **Auto-Apply Frame Size & Max Frames** toggle so selecting an instrument sets frame size and frame cap immediately.
- **Pitch-Cycle Detection Slicing:** Estimates fundamental pitch period via autocorrelation (`45 Hz` to `1,200 Hz`) so slices align cleanly with waveform cycles.
- **Interactive Waveform Drawing & Morphing:** Click or drag directly on the canvas to edit the active frame, scrub `Morph Position` (`0.0–1.0`), and audition live MIDI notes.
- **Mono 16-Bit PCM Export:** Writes `.WAV` files sized at `activeFrames * samplesPerFrame` samples.
- **Dual Targets & Automated Releases:** Builds both a Windows Standalone `.exe` and a `.vst3` plugin via GitHub Actions, and publishes downloadable `.zip` binaries when a `v*` Git tag is pushed.

## Building Locally on Windows
Requires **Visual Studio 2022** (Desktop development with C++) and **CMake 3.22+**.

```powershell
cmake -B build -G "Visual Studio 17 2022" -A x64
cmake --build build --config Release
```

### Build Outputs
- **Standalone `.exe`:** `build\MultiPolyWaveEditor_artefacts\Release\Standalone\MultiPolyWaveEditor.exe`
- **VST3 plugin:** `build\MultiPolyWaveEditor_artefacts\Release\VST3\MultiPolyWaveEditor.vst3`

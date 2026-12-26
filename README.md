# MOD Studio — source project (0.1.0)

MOD Studio is an original cross-platform DAW project foundation for macOS and Windows.

## Included (0.1.0)

- Multitrack timeline: import audio, drag clips, delete, zoom, scroll, seek
- Track volume, pan, mute, solo and rename; master volume
- Project save/open (.modstudio, which links to your audio files rather than copying them)
- 24-bit 44.1 kHz stereo WAV export
- VST3/AU folder scanning (plug-ins cannot be loaded yet)

Not yet: recording, MIDI, piano roll, effects, undo, unsaved-changes warning.

## Build without installing tools on your Mac

See [README-CLOUD-BUILD.md](README-CLOUD-BUILD.md) for the GitHub Actions workflow. It compiles the macOS app on a hosted Mac runner and provides a downloadable artifact.

## Requirements

- CMake 3.22+
- Git
- A C++17 toolchain
- macOS: Xcode command-line tools (AU support is macOS-only)
- Windows: Visual Studio 2022 with C++ desktop workload

JUCE 8.0.6 is fetched from its official Git repository at configure time. An internet connection is required for the first configure unless JUCE is supplied locally.

## Build on macOS

```bash
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build --config Release
```

Open the generated `MOD Studio.app` from the build products.

## Build on Windows

Open a Developer PowerShell for Visual Studio 2022:

```powershell
cmake -S . -B build -G "Visual Studio 17 2022" -A x64
cmake --build build --config Release
```

Run the generated `MODStudio.exe` from the Release build directory.

## Plugin format notes

- VST3 is the intended cross-platform plug-in format.
- AU is available only on macOS.
- The actual formats available depend on the host OS and JUCE build configuration.
- Only scan plug-ins you trust. Third-party plug-ins execute native code in the host process.

## Next milestones

1. Undo and unsaved-changes warning
2. Recording
3. MIDI tracks and piano roll
4. Plug-in loading and insert effects

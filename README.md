# Briiz

A monophonic synthesizer in classic 70s analog style, as **AU**, **VST3** and a **standalone** app for macOS.
The architecture follows the classic three-oscillator monosynth: 3 VCOs + noise → mixer → 4-pole transistor ladder filter → VCA.

![Briiz](docs/briiz.png)

## Download
Share this link with others: **https://github.com/bhojland-dev/briiz-download**. It is a public
download page with install instructions, so no GitHub login is needed.

Every push to `main` is built by GitHub Actions. The first time a new version number (`project(Briiz VERSION …)`
in `CMakeLists.txt`) reaches `main`, the installer is published on the download page with the notes from
[CHANGELOG.md](CHANGELOG.md). This needs the secret `DOWNLOAD_REPO_TOKEN`: a token with *Contents: Read and write*
access to briiz-download. Each build can also be downloaded as `Briiz-macOS` under **Actions → Build**. See [INSTALL.md](INSTALL.md).

## How it works
| Section | Controls |
|---|---|
| **Controllers** | Tune (±2 semitones), Glide, Mod Mix (Osc 3 ↔ noise), Bend Range, Osc Mod switch |
| **Oscillator Bank** | Range LO / 32' / 16' / 8' / 4' / 2', Frequency (osc 2 and 3, ±7 semitones), 6 waveforms per oscillator, Osc 3 Kbd Ctrl |
| **Mixer** | Level and on/off for Osc 1–3 and noise, white/pink noise. High levels overdrive the filter |
| **Modifiers** | Cutoff, Emphasis (self-oscillates at max), Contour Amount, Filter Mod, Keyboard Control 1 (⅓) and 2 (⅔), filter and loudness contours (Attack / Decay / Sustain) |
| **Output** | Volume, A-440 reference tone |
| **Keyboard** | Glide and Decay switches, pitch and mod wheels. The mod wheel also follows MIDI CC1 |

Behaves like the original:
- Monophonic with **low-note priority** and **single trigger**: the contours only restart once all keys have been released.
- **Decay switch**: when on, the note rings out with the Decay time after you release the key. When off, it stops quickly.
- **Modulation** comes from Osc 3 and/or noise (Mod Mix) and is controlled with the mod wheel. Turn off Osc 3 Kbd Ctrl and set its Range to LO to use Osc 3 as an LFO.
- The voice runs with 2× oversampling for clean oscillators and a filter that self-oscillates stably.

10 factory presets: Classic Bass, Fat Lead, Squelch Bass, Taurus Sub, Brass, Vibrato Flute, Whistle (Self-Osc), Wind, Pluck and Sync-ish Sweep.

Click the preset name to choose a preset. **Save As…** in the same menu saves the current sound under a name of your own;
your presets are listed under **User**, where you can also rename and delete them. They are stored as small files in
`~/Library/Audio/Presets/Briiz`, shared by the plug-ins and the app.

## Build it yourself
Needs CMake 3.22+ and a C++17 compiler (Xcode on macOS). JUCE 8.0.4 is downloaded automatically.
```
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build --config Release
```
The result is in `build/Briiz_artefacts/Release/`. The sound engine can be tested without a DAW:
```
cmake --build build --target BriizRenderTest
./build/BriizRenderTest_artefacts/Release/BriizRenderTest demo.wav
```

## Licences
Briiz is built on [JUCE](https://juce.com) (check JUCE's licence terms before selling a version). The
Barlow Condensed typeface is used under the SIL Open Font License (`Resources/Fonts/OFL.txt`).
Briiz is an independent instrument and is not affiliated with or endorsed by any synthesizer manufacturer.

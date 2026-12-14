# Briiz

Monofonisk synthesizer i klassisk 70'er-analog stil som **AU**, **VST3** og **standalone** til macOS.
Arkitekturen følger den klassiske tre-oscillator-monosynth: 3 VCO'er + støj → mixer → 4-polet transistor-ladder-filter → VCA.

![Briiz](docs/briiz.png)

## Hent den
Del dette link med andre: **https://github.com/bhojland-dev/briiz-download**. Det er en offentlig
download-side med vejledning, så det kræver ikke GitHub-login.

Hvert push til `main` bygges af GitHub Actions. Første gang et nyt versionsnummer (`project(Briiz VERSION …)`
i `CMakeLists.txt`) når `main`, lægges installeren på download-siden med noterne fra
[CHANGELOG.md](CHANGELOG.md). Det kræver secret'en `DOWNLOAD_REPO_TOKEN`: en nøgle med *Contents: Read and write*
til briiz-download. Hver build kan også hentes som `Briiz-macOS` under **Actions → Build**. Se [INSTALL.md](INSTALL.md).

## Sådan virker den
| Sektion | Kontroller |
|---|---|
| **Controllers** | Tune (±2 halvtoner), Glide, Mod Mix (Osc 3 ↔ støj), Bend Range, Osc Mod-kontakt |
| **Oscillator Bank** | Range LO / 32' / 16' / 8' / 4' / 2', Frequency (osc 2 og 3, ±7 halvtoner), 6 bølgeformer pr. oscillator, Osc 3 Kbd Ctrl |
| **Mixer** | Niveau og tænd/sluk for Osc 1-3 og støj, hvid/pink støj. Høje niveauer overstyrer filteret |
| **Modifiers** | Cutoff, Emphasis (selvsvinger ved max), Contour Amount, Filter Mod, Keyboard Control 1 (⅓) og 2 (⅔), filter- og loudness-kontur (Attack / Decay / Sustain) |
| **Output** | Volume, A-440 referencetone |
| **Tastatur** | Glide- og Decay-kontakter, pitch- og mod-hjul. Mod-hjulet følger også MIDI CC1 |

Opførsel som originalen:
- Monofonisk med **prioritet til laveste tone** og **single trigger**: konturerne starter kun forfra, når alle tangenter har været sluppet.
- **Decay-kontakten**: når den er slået til, klinger tonen ud med Decay-tiden efter du slipper tangenten. Ellers stopper den hurtigt.
- **Modulation** kommer fra Osc 3 og/eller støj (Mod Mix) og styres med mod-hjulet. Slå Osc 3 Kbd Ctrl fra og sæt Range på LO for at bruge Osc 3 som LFO.
- Stemmen kører med 2× oversampling for rene oscillatorer og et filter, der selvsvinger stabilt.

10 factory-presets: Classic Bass, Fat Lead, Squelch Bass, Taurus Sub, Brass, Vibrato Flute, Whistle (Self-Osc), Wind, Pluck og Sync-ish Sweep.

## Byg selv
Kræver CMake 3.22+ og en C++17-compiler (Xcode på macOS). JUCE 8.0.4 hentes automatisk.
```
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build --config Release
```
Resultatet ligger i `build/Briiz_artefacts/Release/`. Lydmotoren kan testes uden en DAW:
```
cmake --build build --target BriizRenderTest
./build/BriizRenderTest_artefacts/Release/BriizRenderTest demo.wav
```

## Licenser
Briiz bygger på [JUCE](https://juce.com) (se JUCE's licensbetingelser, før en version sælges). Skrifttypen
Barlow Condensed bruges under SIL Open Font License (`Resources/Fonts/OFL.txt`).
Briiz er et selvstændigt instrument og er ikke tilknyttet eller godkendt af nogen synthesizer-producent.

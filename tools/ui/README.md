# Panelet (fotorealistisk UI)

Pluginets panel er et billede af designet, plus det der bevæger sig, tegnet ovenpå i koden
(`Source/PluginEditor.cpp`): knappernes visere, de orange værdier, kontakter der er tændt,
hjulene, nedtrykkede tangenter og preset-navnet.

- `panel.html` er et statisk øjebliksbillede af v0.5-designet (tavlen *Version05* på
  design-lærredet), uden scripts og med skrifterne fra `Resources/Fonts`.
- `render-assets.js` åbner det i Chromium og laver
  - `Resources/UI/panel.jpg` (alt der står stille, i 3x opløsning),
  - `Resources/UI/rocker-<parameter>.png` (hver kontakt i tændt stilling),
  - `Source/PanelGeometry.h` (hvor hver knap, kontakt, hjul og tangent er, med panelets
    hældning og perspektiv målt i browseren).

Kør det igen, når designet ændres, og byg pluginet:

```
node tools/ui/render-assets.js
```

`make-static.py` laver `panel.html` ud fra tavlens gengivne DOM. `BarlowCondensed-Medium.ttf`
(OFL, se `OFL.txt`) bruges kun til gengivelsen.

Skærmbilleder tages altid af hele siden og klippes bagefter. Med et udsnit (`clip`) udelader
Chromium dele af det drejede 3D-instrument.

# The panel (photorealistic UI)

The plugin's panel is an image of the design, plus the parts that move, drawn on top in code
(`Source/PluginEditor.cpp`): the knob pointers, the orange values, switches that are on,
the wheels, pressed keys and the preset name.

- `panel.html` is a static snapshot of the v0.5 design (the *Version05* board on the
  design canvas), without scripts and with the fonts from `Resources/Fonts`.
- `render-assets.js` opens it in Chromium and makes
  - `Resources/UI/panel.jpg` (everything that stays still, at 3x resolution),
  - `Resources/UI/rocker-<parameter>.png` (each switch in its on position),
  - `Source/PanelGeometry.h` (where each knob, switch, wheel and key is, with the panel's
    tilt and perspective measured in the browser).

Run it again when the design changes, then build the plugin:

```
node tools/ui/render-assets.js
```

`make-static.py` makes `panel.html` from the board's rendered DOM. `BarlowCondensed-Medium.ttf`
(OFL, see `OFL.txt`) is only used for rendering.

Screenshots are always taken of the whole page and cropped afterwards. With a clip region (`clip`),
Chromium leaves out parts of the rotated 3D instrument.

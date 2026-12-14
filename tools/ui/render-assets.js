// Renders the photorealistic panel (panel.html, the v0.5 design) into the images and the
// geometry the plugin's editor draws from:
//   Resources/UI/panel.jpg          everything that never moves (knob pointers, value texts,
//                                   preset name hidden; every switch off)
//   Resources/UI/rocker-<param>.png each switch in its "on" position, cropped to the switch
//   Source/PanelGeometry.h          where every control is, in panel units (the board's CSS px)
//
// Usage: node tools/ui/render-assets.js       (needs Playwright with Chromium)
const { chromium } = require('playwright');
const fs = require('fs');
const path = require('path');

const here = __dirname;
const root = path.resolve(here, '../..');
const outImages = path.join(root, 'Resources/UI');
const outHeader = path.join(root, 'Source/PanelGeometry.h');
const DPR = 3;          // image pixels per panel unit
const PAD = 14;         // dark margin around the instrument, panel units

// Knobs in the order they appear in the design, with the parameter each one drives. 'legend': the
// orange text under that knob is a fixed legend, so it stays in the background image.
const KNOBS = [
  ['Tune', 'tune'], ['Glide', 'glide'], ['Mod Mix', 'modMix', 'legend'], ['Bend Range', 'bendRange'],
  ['Range', 'osc1Range'], ['Waveform', 'osc1Wave'],
  ['Range', 'osc2Range'], ['Frequency', 'osc2Freq'], ['Waveform', 'osc2Wave'],
  ['Range', 'osc3Range'], ['Frequency', 'osc3Freq'], ['Waveform', 'osc3Wave'],
  ['OSC 1', 'mix1'], ['OSC 2', 'mix2'], ['OSC 3', 'mix3'], ['NOISE', 'mixNoise'],
  ['Cutoff', 'cutoff'], ['Emphasis', 'emphasis'], ['Contour', 'contour'],
  ['Attack', 'fAttack'], ['Decay', 'fDecay'], ['Sustain', 'fSustain'],
  ['Attack', 'lAttack'], ['Decay', 'lDecay'], ['Sustain', 'lSustain'],
  ['Volume', 'volume'],
];

const ROCKERS = {
  'Osc Mod': 'oscMod', 'Osc 3 keyboard control': 'osc3Ctrl',
  'OSC 1 til/fra': 'mix1On', 'OSC 2 til/fra': 'mix2On', 'OSC 3 til/fra': 'mix3On', 'NOISE til/fra': 'mixNoiseOn',
  'Pink noise': 'noiseColor', 'FILTER MOD': 'filterMod', 'KBD 1': 'kbd1', 'KBD 2': 'kbd2',
  'A-440 referencetone': 'a440', 'Glide': 'glideOn', 'Decay': 'decayOn',
};

(async () => {
  const browser = await chromium.launch();
  const page = await browser.newPage({ viewport: { width: 1440, height: 700 }, deviceScaleFactor: DPR });
  page.on('pageerror', e => { throw e; });
  await page.goto('file://' + path.join(here, 'panel.html'));
  await page.evaluate(() => document.fonts.ready);
  await page.waitForTimeout(400);

  const geo = await page.evaluate(({ PAD }) => {
    const column = [...document.querySelectorAll('div')].find(d => /rotateY\(/.test(d.style.transform));
    const container = column.parentElement;   // scale(.86) and the camera (perspective)
    const scale = parseFloat(getComputedStyle(container).transform.split('(')[1]) || 1;

    // Bounding box of the whole instrument, as drawn (3D included), plus a margin.
    let x0 = 1e9, y0 = 1e9, x1 = -1e9, y1 = -1e9;
    const grow = (x, y) => { x0 = Math.min(x0, x); y0 = Math.min(y0, y); x1 = Math.max(x1, x); y1 = Math.max(y1, y); };
    const clipped = [...container.querySelectorAll('*')].filter(el => getComputedStyle(el).clipPath.startsWith('polygon('));
    for (const el of container.querySelectorAll('*')) {
      if (el === column || clipped.some(c => c.contains(el))) continue;   // the turned box itself draws nothing
      const r = el.getBoundingClientRect();
      if (r.width === 0 || r.height === 0) continue;
      grow(r.left, r.top); grow(r.right, r.bottom);
    }
    for (const el of clipped) {                 // its outline, as drawn
      const pts = getComputedStyle(el).clipPath.slice(8, -1).split(',').map(p => p.trim().split(/\s+/).map(parseFloat));
      for (const [x, y] of pts) {
        const m = document.createElement('i');
        m.style.cssText = `position:absolute;left:${x}px;top:${y}px;width:0;height:0`;
        el.appendChild(m); const r = m.getBoundingClientRect(); m.remove();
        grow(r.left, r.top);
      }
    }
    const crop = { x: Math.floor(x0 - PAD), y: Math.floor(y0 - PAD) };
    crop.w = Math.ceil(x1 + PAD) - crop.x;
    crop.h = Math.ceil(y1 + PAD + 6) - crop.y;

    const rel = r => ({ x: r.left - crop.x, y: r.top - crop.y, w: r.width, h: r.height });
    // Where a point given in an element's own CSS pixels lands on screen (3D transforms included).
    const proj = (el, x, y) => {
      const wasStatic = getComputedStyle(el).position === 'static';
      if (wasStatic) el.style.position = 'relative';   // so the marker is placed inside el
      const m = document.createElement('i');
      m.style.cssText = `position:absolute;left:${x - 0.5}px;top:${y - 0.5}px;width:1px;height:1px;margin:0;padding:0;border:0`;
      el.appendChild(m);
      const r = m.getBoundingClientRect();
      m.remove();
      if (wasStatic) el.style.position = '';
      return [r.left + r.width / 2 - crop.x, r.top + r.height / 2 - crop.y];
    };
    const projZ = (el, x, y, z) => {
      const m = document.createElement('i');
      m.style.cssText = `position:absolute;left:${x - 0.5}px;top:${y - 0.5}px;width:1px;height:1px;margin:0;padding:0;border:0;transform:translateZ(${z}px)`;
      el.appendChild(m);
      const r = m.getBoundingClientRect();
      m.remove();
      return [r.left + r.width / 2 - crop.x, r.top + r.height / 2 - crop.y];
    };
    // Convex hull (monotone chain), clockwise on screen.
    const hull = pts => {
      const p = [...pts].sort((a, b) => a[0] - b[0] || a[1] - b[1]);
      const cross = (o, a, b) => (a[0] - o[0]) * (b[1] - o[1]) - (a[1] - o[1]) * (b[0] - o[0]);
      const lower = [], upper = [];
      for (const q of p) { while (lower.length >= 2 && cross(lower[lower.length - 2], lower[lower.length - 1], q) <= 0) lower.pop(); lower.push(q); }
      for (const q of p.reverse()) { while (upper.length >= 2 && cross(upper[upper.length - 2], upper[upper.length - 1], q) <= 0) upper.pop(); upper.push(q); }
      return lower.slice(0, -1).concat(upper.slice(0, -1));
    };
    // An affine frame: origin, and where one local pixel along x and along y goes.
    const frame = (el, ox, oy) => {
      const o = proj(el, ox, oy), ux = proj(el, ox + 10, oy), uy = proj(el, ox, oy + 10);
      return { o, ux: [(ux[0] - o[0]) / 10, (ux[1] - o[1]) / 10], uy: [(uy[0] - o[0]) / 10, (uy[1] - o[1]) / 10] };
    };

    const knobs = [...document.querySelectorAll('.dial')].map(dial => {
      const cell = dial.closest('.cell');
      const label = (cell && cell.contains(dial) && cell.querySelector('.lbl')) || dial.parentElement.querySelector('.lbl');
      const ctop = dial.querySelector('.ctop');
      const val = cell ? cell.querySelector('.val') : null;
      const k = {
        label: label ? label.textContent.trim() : '',
        cap: frame(ctop, 18, 18),
        hit: rel(dial.querySelector('.k3d').getBoundingClientRect()),
      };
      if (val) {
        const cs = getComputedStyle(val);
        k.value = { frame: frame(val, val.offsetWidth / 2, val.offsetHeight / 2), size: parseFloat(cs.fontSize),
                    colour: cs.color, tracking: parseFloat(cs.letterSpacing) / parseFloat(cs.fontSize) };
      }
      return k;
    });

    const rockers = [...document.querySelectorAll('.rocker')].map(b => {
      const r = b.getBoundingClientRect();
      return { label: b.getAttribute('aria-label'), rect: rel(r) };
    });

    // A quad: the four corners of an element's box (or of a part of it) as drawn.
    const quad = (el, x, y, w, h) => [proj(el, x, y), proj(el, x + w, y), proj(el, x + w, y + h), proj(el, x, y + h)];

    // Wheels: the ribbed top of each drum (it stands up out of its slot) as a quad, plus its frame.
    const wheels = ['PITCH', 'MOD'].map(name => {
      const cell = [...document.querySelectorAll('.cell')].find(c => [...c.children].some(e => e.classList.contains('lbl') && e.textContent.trim() === name));
      const w = [...cell.querySelectorAll('div')].find(d => /translateZ/.test(d.style.transform));
      return { quad: quad(w, 0, 0, w.offsetWidth, w.offsetHeight), frame: frame(w, 0, 0), w: w.offsetWidth, h: w.offsetHeight };
    });

    const kb = document.querySelector('[aria-label^="Tastatur"]');
    const keyEls = [...kb.children].filter(e => e.getBoundingClientRect().width > 0);
    const keyQuad = e => quad(e, 0, 0, e.offsetWidth, e.offsetHeight);
    const front = e => [...e.children].find(c => /rotateX\(-90deg\)/.test(c.style.transform));
    const whiteEls = keyEls.filter(e => getComputedStyle(e).position !== 'absolute');
    const white = whiteEls.map(keyQuad);
    const whiteFronts = whiteEls.map(e => { const f = front(e); return quad(f, 0, 0, f.offsetWidth, f.offsetHeight); });
    const black = keyEls.filter(e => getComputedStyle(e).position === 'absolute').map(e => {
      const w = e.offsetWidth, h = e.offsetHeight, depth = front(e).offsetHeight;
      const corners = [[0, 0], [w, 0], [w, h], [0, h]];
      return hull(corners.map(([x, y]) => proj(e, x, y)).concat(corners.map(([x, y]) => projZ(e, x, y, -depth))));
    });

    const presetBox = [...document.querySelectorAll('label')].find(l => l.textContent.includes('Classic Bass'));
    const pcs = getComputedStyle(presetBox);
    const preset = { rect: rel(presetBox.getBoundingClientRect()), size: parseFloat(pcs.fontSize),
                     text: frame(presetBox, parseFloat(pcs.paddingLeft), presetBox.clientHeight / 2), colour: pcs.color };

    return { scale, crop, knobs, rockers, wheels, white, whiteFronts, black, preset };
  }, { PAD });

  // ---- check the design still matches the parameter list
  if (geo.knobs.length !== KNOBS.length)
    throw new Error(`design has ${geo.knobs.length} knobs, expected ${KNOBS.length}: ` + geo.knobs.map(k => k.label).join(', '));
  geo.knobs.forEach((k, i) => {
    if (k.label.toUpperCase() !== KNOBS[i][0].toUpperCase())
      throw new Error(`knob ${i} is "${k.label}", expected "${KNOBS[i][0]}"`);
    k.param = KNOBS[i][1];
    if (KNOBS[i][2] === 'legend') delete k.value;
  });
  geo.rockers.forEach(r => {
    r.param = ROCKERS[r.label];
    if (!r.param) throw new Error('unknown switch ' + r.label);
  });
  if (geo.white.length !== 29 || geo.black.length !== 20) throw new Error('keyboard is not C2..C6');

  // ---- background: hide what moves, switch everything off
  const legends = KNOBS.map((k, i) => k[2] === 'legend' ? i : -1).filter(i => i >= 0);
  await page.evaluate(legends => {
    const keep = legends.map(i => document.querySelectorAll('.dial')[i].closest('.cell').querySelector('.val'));
    for (const el of document.querySelectorAll('.bar, .val')) if (!keep.includes(el)) el.style.visibility = 'hidden';
    for (const el of document.querySelectorAll('.rocker')) el.classList.remove('on');
    const presetBox = [...document.querySelectorAll('label')].find(l => l.textContent.includes('Classic Bass'));
    for (const n of presetBox.childNodes) if (n.nodeType === Node.TEXT_NODE) n.textContent = '';
  }, legends);
  await page.waitForTimeout(300);
  fs.mkdirSync(outImages, { recursive: true });

  // Screenshots are always of the whole page, cut afterwards: with a clip, Chromium leaves parts of
  // the turned (3D) instrument out.
  const cutter = await browser.newPage();
  const cut = async (png, r, type, quality) => Buffer.from(await cutter.evaluate(async ({ b64, r, type, quality }) => {
    const img = new Image();
    img.src = 'data:image/png;base64,' + b64;
    await img.decode();
    const c = document.createElement('canvas');
    c.width = r.w; c.height = r.h;
    c.getContext('2d').drawImage(img, -r.x, -r.y);
    return c.toDataURL(type, quality).split(',')[1];
  }, { b64: png.toString('base64'), r, type, quality }), 'base64');
  const device = r => ({ x: Math.round(r.x * DPR), y: Math.round(r.y * DPR), w: Math.round(r.w * DPR), h: Math.round(r.h * DPR) });

  const whole = await page.screenshot({ type: 'png' });
  fs.writeFileSync(path.join(outImages, 'panel.jpg'), await cut(whole, device(geo.crop), 'image/jpeg', 0.9));

  // ---- each switch on, one at a time, cropped tightly to the switch
  for (const [i, r] of geo.rockers.entries()) {
    const box = { x: Math.floor(r.rect.x) - 1, y: Math.floor(r.rect.y) - 1 };
    box.w = Math.ceil(r.rect.x + r.rect.w) + 1 - box.x;
    box.h = Math.ceil(r.rect.y + r.rect.h) + 1 - box.y;
    r.crop = box;
    await page.evaluate(i => document.querySelectorAll('.rocker')[i].classList.add('on'), i);
    await page.waitForTimeout(100);
    const shot = await page.screenshot({ type: 'png' });
    fs.writeFileSync(path.join(outImages, `rocker-${r.param}.png`),
                     await cut(shot, device({ x: geo.crop.x + box.x, y: geo.crop.y + box.y, w: box.w, h: box.h }), 'image/png'));
    await page.evaluate(i => document.querySelectorAll('.rocker')[i].classList.remove('on'), i);
  }
  await browser.close();

  // ---- C++ header
  const f = v => (Math.round(v * 100) / 100).toFixed(2) + 'f';
  const colour = css => {
    const m = css.match(/[\d.]+/g).map(Number);
    const hex = n => Math.round(n).toString(16).padStart(2, '0');
    return '0xff' + hex(m[0]) + hex(m[1]) + hex(m[2]);
  };
  const frameStr = fr => `{ ${f(fr.o[0])}, ${f(fr.o[1])}, ${f(fr.ux[0])}, ${f(fr.ux[1])}, ${f(fr.uy[0])}, ${f(fr.uy[1])} }`;
  const rect = r => `{ ${f(r.x)}, ${f(r.y)}, ${f(r.w)}, ${f(r.h)} }`;
  const quadStr = q => `{ ${q.map(p => `${f(p[0])}, ${f(p[1])}`).join(', ')} }`;
  let h = `// Generated by tools/ui/render-assets.js from tools/ui/panel.html. Do not edit by hand.
// Units: panel units (the design's CSS pixels); the images are ${DPR}x that.
#pragma once

namespace briiz::ui::geometry
{
    // Origin and where one local design pixel along x and along y lands on the panel.
    struct Frame { float ox, oy, xx, xy, yx, yy; };
    struct Rect { float x, y, w, h; };
    struct Quad { float x0, y0, x1, y1, x2, y2, x3, y3; };   // top-left, top-right, bottom-right, bottom-left

    struct Knob
    {
        const char* param;
        Frame cap;           // the knob's black centre cap; local origin at its centre (cap radius 18)
        Rect hit;            // where the mouse grabs it
        bool hasValue;       // prints its value underneath
        Frame value;         // centre of the value text
        float valueSize, valueTracking;
        unsigned int valueColour;
    };

    struct Switch { const char* param; Rect area; const char* image; };

    inline constexpr float width = ${f(geo.crop.w)}, height = ${f(geo.crop.h)};
    inline constexpr float imageScale = ${DPR}.0f;
    inline constexpr float designScale = ${f(geo.scale)};  // the design draws the instrument at this scale

    inline constexpr Knob knobs[] {
`;
  for (const k of geo.knobs) {
    const v = k.value;
    h += `        { "${k.param}", ${frameStr(k.cap)}, ${rect(k.hit)}, ${v ? 'true' : 'false'}, ` +
         (v ? `${frameStr(v.frame)}, ${f(v.size)}, ${f(v.tracking)}, ${colour(v.colour)} },\n`
            : `{}, 0.0f, 0.0f, 0 },\n`);
  }
  h += `    };

    inline constexpr Switch switches[] {
`;
  for (const r of geo.rockers)
    h += `        { "${r.param}", ${rect(r.crop)}, "rocker-${r.param}.png" },\n`;
  h += `    };

    // Pitch and mod wheel: the ribbed face inside the frame (local size faceWidth x faceHeight).
    struct Wheel { Quad face; Frame frame; };
    inline constexpr float wheelFaceWidth = ${f(geo.wheels[0].w)}, wheelFaceHeight = ${f(geo.wheels[0].h)};
    inline constexpr Wheel wheels[] {
${geo.wheels.map(w => `        { ${quadStr(w.quad)}, ${frameStr(w.frame)} },`).join('\n')}
    };

    // Keyboard, C2 (MIDI 36) to C6 (MIDI 84). White keys: the top and the front face.
    // Black keys stand up above the white ones: their whole outline (top, front and sides).
    inline constexpr int lowestNote = 36;
    inline constexpr Quad whiteKeys[] {
${geo.white.map(q => '        ' + quadStr(q) + ',').join('\n')}
    };
    inline constexpr Quad whiteKeyFronts[] {
${geo.whiteFronts.map(q => '        ' + quadStr(q) + ',').join('\n')}
    };
    struct Point { float x, y; };
    struct Outline { int size; Point points[8]; };
    inline constexpr Outline blackKeys[] {
${geo.black.map(o => `        { ${o.length}, { ${o.map(p => `{ ${f(p[0])}, ${f(p[1])} }`).join(', ')} } },`).join('\n')}
    };

    // Preset name in the name plate: the box you click, and where the text starts (left end, middle).
    inline constexpr Rect presetBox ${rect(geo.preset.rect)};
    inline constexpr Frame presetText ${frameStr(geo.preset.text)};
    inline constexpr float presetTextSize = ${f(geo.preset.size)};
    inline constexpr unsigned int presetColour = ${colour(geo.preset.colour)};
}
`;
  fs.writeFileSync(outHeader, h);
  console.log(`panel ${geo.crop.w} x ${geo.crop.h} units, ${geo.knobs.length} knobs, ${geo.rockers.length} switches`);
})().catch(e => { console.error(e); process.exit(1); });

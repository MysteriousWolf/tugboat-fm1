/* SPDX-License-Identifier: GPL-3.0-only */
/* The FM-1 in 3D: put into the overview (web/site/index.html) and the editor's demo (web/editor.html) by web/make_site.py,
 * at their FM1-MODEL marks. It needs the page's SEA (the logo's sea). */
/* ---- what each control does (from the firmware: panel.c, ui_input.c, params.c) ---- */
const CONTROLS = {
  MASTER:    { turn: "The volume. It stops at both ends; the other knobs turn endlessly." },
  SELECT:    { turn: "Next or previous page. On the main screen: the tempo." },
  ALGORITHM: { turn: "Jump to another kind of sound: pad, bass, lead, keys, pluck…" },
  PRESETS:   { turn: "Browse every sound, the factory ones and your own." },
  "KNOB 1":  { turn: "The first value on the screen. On the main screen: the sound's key control." },
  "KNOB 2":  { turn: "The second value on the screen." },
  "KNOB 3":  { turn: "The third value on the screen." },
  "KNOB 4":  { turn: "The fourth value on the screen." },
  FX:   { tap: "Effects: sends, filter, insert, delay, reverb, chorus, EQ." },
  SEL:  { tap: "Scale and chord pages.", hold: "Pick the key and chords on the keys." },
  ENV:  { tap: "Envelope pages." },
  LFO:  { tap: "LFOs, the modulation matrix and the MOD SEQ." },
  EDIT: { tap: "The sound itself: engine, voice, macros, layer, morph, random, undo.",
          hold: "Erase: press a key to remove that note. With OCT− / OCT+: undo / redo." },
  GLO:  { tap: "Tempo, master, tuning, MIDI and system.", hold: "Perform: fill (key 9), tap tempo (key 16), level." },
  HOME: { tap: "The main screen: sound, engine and a live scope.", hold: "MENU: system settings, ABOUT." },
  SAVE: { tap: "Presets, your own presets (USER), tools." },
  ARP:  { tap: "Arpeggiator: 15 modes, including a Turing machine.", hold: "Note repeat on the keys." },
  SEQ:  { tap: "NOTES: the pattern as a piano roll.", hold: "The 16 steps on the keys." },
  "PLAY/STOP": { tap: "Start or stop the loop." },
  REC:  { tap: "Record what you play into the loop.", hold: "Clear it." },
  "OCT−": { tap: "Keys down an octave. Both together: back to the middle." },
  "OCT+": { tap: "Keys up an octave. Hold on the NOTES page: the note's options." },
  KEYS: { tap: "Play notes, like a piano. Hold SEQ: the 16 lower keys are the 16 steps." },
};
/* M-VAVE's logo as printed on the FM-1's back (assets/brand/third-party/m-vave.svg, put here by tools/gen_brand.py) */
const MVAVE = /*MVAVE*/{ box: "0 0 1051 221", d: "M1051.0 219.5 L1049.5 221.0 L944.5 221.0 L929.5 219.0 L911.5 212.0 L902.0 203.5 L895.0 190.5 L892.0 177.5 L892.0 42.5 L895.0 30.5 L903.0 16.5 L913.5 7.0 L930.5 1.0 L1039.5 1.0 L1051.0 1.5 L1050.5 33.0 L944.5 33.0 L935.5 36.0 L929.0 42.5 L928.0 45.5 L928.0 84.5 L953.5 85.0 L954.0 89.5 L946.0 117.5 L928.0 118.5 L928.0 176.5 L931.0 182.5 L939.5 188.0 L1049.5 188.0 L1051.0 189.5ZM728.0 219.5 L726.5 221.0 L692.0 220.5 L672.5 159.0 L603.5 159.0 L602.0 157.5 L610.0 130.5 L613.5 123.0 L662.0 122.5 L641.0 50.5 L636.0 41.5 L630.5 36.0 L625.5 34.0 L619.5 34.0 L610.0 39.5 L603.0 51.5 L553.0 218.5 L551.5 221.0 L544.5 221.0 L518.5 221.0 L517.0 219.5 L544.0 131.5 L567.0 50.5 L572.0 36.5 L584.0 16.5 L590.5 10.0 L599.5 4.0 L612.5 0.0 L631.5 0.0 L645.5 4.0 L652.5 8.0 L662.0 17.5 L668.0 26.5 L674.0 41.5 L687.0 87.5ZM213.0 220.5 L178.5 221.0 L177.0 219.5 L177.0 43.5 L174.5 42.0 L171.0 46.5 L144.0 173.5 L137.0 188.5 L125.5 200.0 L120.5 203.0 L110.5 206.0 L98.5 205.0 L85.5 199.0 L76.0 188.5 L72.0 180.5 L65.0 156.5 L44.0 52.5 L40.5 44.0 L37.5 44.0 L36.0 45.5 L36.0 219.5 L34.5 221.0 L0.0 220.5 L0.0 171.5 L0.0 33.5 L4.0 20.5 L14.5 8.0 L21.5 4.0 L28.5 2.0 L43.5 2.0 L56.5 7.0 L67.0 17.5 L70.0 23.5 L76.0 44.5 L100.0 165.5 L104.5 173.0 L108.5 173.0 L111.0 171.5 L113.0 166.5 L135.0 55.5 L142.0 27.5 L148.0 16.5 L159.5 6.0 L165.5 3.0 L174.5 1.0 L185.5 2.0 L198.5 8.0 L207.0 16.5 L210.0 21.5 L213.0 31.5ZM884.0 2.5 L832.0 187.5 L825.0 200.5 L814.5 211.0 L803.5 217.0 L790.5 220.0 L773.5 219.0 L762.5 215.0 L750.0 204.5 L742.0 192.5 L695.0 27.5 L688.5 2.0 L722.0 2.5 L767.0 163.5 L775.0 180.5 L782.5 187.0 L789.5 187.0 L798.0 180.5 L805.0 167.5 L851.0 2.5ZM560.0 4.5 L509.0 186.5 L500.0 202.5 L492.5 210.0 L482.5 216.0 L466.5 220.0 L450.5 219.0 L437.5 214.0 L424.0 201.5 L417.0 188.5 L371.0 25.5 L365.0 5.5 L365.5 2.0 L397.5 2.0 L399.0 3.5 L400.0 10.5 L445.0 167.5 L453.0 182.5 L459.5 188.0 L465.5 188.0 L474.0 181.5 L482.0 166.5 L527.0 3.5 L528.5 2.0 L559.5 2.0ZM363.0 97.5 L350.5 130.0 L244.5 130.0 L244.5 129.0 L256.5 96.0 L362.5 96.0ZM1051.0 116.5 L1049.5 118.0 L974.5 118.0 L974.0 113.5 L980.0 92.5 L980.0 89.5 L982.5 85.0 L1049.5 85.0 L1051.0 86.5Z" }/*MVAVE-END*/;
/* ---- the FM-1's layout, measured on M-VAVE's top-down photo (panel units: the body is 900 x 530) ---- */
const LAYOUT = {
  knobs: [["MASTER", 74, 79], ["SELECT", 170, 79], ["PRESETS", 74, 173], ["ALGORITHM", 170, 173],
          ["KNOB 1", 507, 79, "KNOB1"], ["KNOB 2", 608, 79, "KNOB2"], ["KNOB 3", 708, 79, "KNOB3"], ["KNOB 4", 810, 79, "KNOB4"]],
  knobR: 17, holeR: 21.5,
  bezel: [232, 34, 214, 213, 22], display: [262, 64, 155, 155],
  octMat: [50, 223, 142, 46, 12], btnMat: [480, 143, 361, 125, 20], keyMat: [32, 300, 836, 195, 34],
  // buttons: name, centre x, y, width, height, legend
  buttons: [["OCT−", 86.5, 245.5, 53, 31, "OCT-"], ["OCT+", 157, 245.5, 53, 31, "OCT+"],
            ...["FX", "SEL", "ENV", "LFO", "EDIT", "GLO"].map((n, i) => [n, 519 + i * 56.7, 177, 48, 46, n]),
            ...["HOME", "SAVE", "ARP", "SEQ", "PLAY/STOP", "REC"].map((n, i) => [n, 519 + i * 56.7, 234.5, 48, 46, n])],
  // keys: centre x, centre y, width, height, light bar top and length, label
  keys: [...[[94.5, "OP1"], [146, "OP2"], [197, "OP3"], [299.5, "OP4"], [349, "OP5"], [451, "OP6"], [501, "PIT"], [552, "GLO"],
             [653, "MONO"], [704, "POLY"]].map(([x, l]) => [x, 354.5, 40, 79, 333, 25, l]),
         [806, 354.5, 40, 79, 333, 45, ""],
         ...Array.from({ length: 16 }, (_, i) => [69 + i * 50.87, 441, 40, 80, 418, 47, ""])],
  pocket: 3,                                    /* the groove around each key and button */
  dots: [[247, 399.5], [400, 399.5], [603, 399.5], [660, 206]],
};
/* the legend lettering: strokes on an 8-high grid, corners rounded (the FM-1's legends are a rounded, squared face) */
const FONT = (() => {
  const O = [[3, 0], [6, 0], [6, 8], [0, 8], [0, 0], [3, 0]], P = [[0, 8], [0, 0, 0], [6, 0], [6, 4], [0, 4, 0]];
  return {
    A: [6, [[[0, 8], [3, 0, 0], [6, 8]], [[1.1, 5], [4.9, 5]]]], B: [6, [[[0, 8], [0, 0, 0], [6, 0], [6, 4], [0, 4]], [[0, 4], [6, 4], [6, 8], [0, 8, 0], [0, 4]]]],
    C: [6, [[[6, 0], [0, 0], [0, 8], [6, 8]]]], D: [6, [[[0, 0, 0], [6, 0], [6, 8], [0, 8, 0], [0, 0]]]],
    E: [6, [[[6, 0], [0, 0], [0, 8], [6, 8]], [[0, 4], [4.6, 4]]]], F: [5.5, [[[5.5, 0], [0, 0, 0], [0, 8]], [[0, 4], [4.5, 4]]]],
    G: [6, [[[6, 0], [0, 0], [0, 8], [6, 8], [6, 4, 0], [3.4, 4]]]], H: [6, [[[0, 0], [0, 8]], [[6, 0], [6, 8]], [[0, 4], [6, 4]]]],
    I: [0, [[[0, 0], [0, 8]]]], K: [6, [[[0, 0], [0, 8]], [[6, 0], [0, 5]], [[2.2, 3.2], [6, 8]]]],
    L: [5.5, [[[0, 0], [0, 8, 0], [5.5, 8]]]], M: [7, [[[0, 8], [0, 0, 0], [3.5, 5, 0], [7, 0, 0], [7, 8]]]], N: [6, [[[0, 8], [0, 0, 0], [6, 8, 0], [6, 0]]]],
    O: [6, [O]], P: [6, [P]], Q: [6, [O, [[3.8, 6], [6.4, 8.6]]]], R: [6, [P, [[3.2, 4], [6, 8]]]],
    S: [6, [[[6, 0], [0, 0], [0, 4], [6, 4], [6, 8], [0, 8]]]], T: [6, [[[0, 0], [6, 0]], [[3, 0], [3, 8]]]],
    V: [6, [[[0, 0], [3, 8, 0], [6, 0]]]], X: [6, [[[0, 0], [6, 8]], [[6, 0], [0, 8]]]], Y: [6, [[[0, 0], [3, 4, 0], [6, 0]], [[3, 4], [3, 8]]]],
    5: [6, [[[6, 0], [0, 0, 0], [0, 4], [6, 4], [6, 8], [0, 8]]]], 6: [6, [[[6, 0], [0, 0], [0, 8], [6, 8], [6, 4], [0, 4]]]],
    1: [1.8, [[[0, 1.6], [1.8, 0, 0], [1.8, 8]]]], 2: [6, [[[0, 0], [6, 0], [6, 4], [0, 4], [0, 8, 0], [6, 8]]]],
    3: [6, [[[0, 0], [6, 0], [6, 8], [0, 8]], [[1.6, 4], [6, 4]]]], 4: [6, [[[4.6, 8], [4.6, 0, 0], [0, 5.5, 0], [6, 5.5]]]],
    "-": [4, [[[0, 4.2], [4, 4.2]]]], "+": [5, [[[0, 4.2], [5, 4.2]], [[2.5, 1.7], [2.5, 6.7]]]],
  };
})();
/* draw text in that lettering, centred on (cx, cy): cap height, stroke weight, corner radius, letter spacing; returns its width */
function strokeText(c, s, cx, cy, cap, wt, rad, track) {
  const k = cap / 8; let w = -track;
  for (const ch of s) w += (FONT[ch] ? FONT[ch][0] : 3) + track;
  c.save(); c.translate(cx - (w * k) / 2, cy - cap / 2); c.scale(k, k);
  c.lineWidth = wt / k; c.lineCap = rad ? "round" : "square"; c.lineJoin = rad ? "round" : "miter";
  let x = 0;
  for (const ch of s) {
    const g = FONT[ch];
    if (g) for (const st of g[1]) {
      c.beginPath();
      st.forEach((p, i) => {
        const X = x + p[0], Y = p[1];
        if (!i) c.moveTo(X, Y);
        else if (i === st.length - 1 || p[2] === 0) c.lineTo(X, Y);
        else c.arcTo(X, Y, x + st[i + 1][0], st[i + 1][1], rad);
      });
      c.stroke();
    }
    x += (g ? g[0] : 3) + track;
  }
  c.restore();
  return w * k;
}

/* ---- the FM-1 in 3D, drawn with WebGL. Every solid (body, mats, keys, buttons, knobs, feet) is a rounded outline
   swept up a profile: a quarter circle at the bottom edge, a straight wall, a quarter circle at the top edge, then a
   domed top, with smooth normals; the knob skirts are knurled. The print, the legends, the rubber mats with the groove
   around each key, the back edge and the side are painted into one texture. z is up from the panel, the body 94 thick.
   makeFM1(canvas, the page's logo, how many places show it) -> what the pages use, or null without WebGL 2. ---- */
function makeFM1(cv, logo, sets = 1) {
const gl = cv.getContext("webgl2", { antialias: true, premultipliedAlpha: true, preserveDrawingBuffer: false });
if (!gl) return null;
const fx = { fade: [0, 0], plug: 0, glow: true };   /* fade: canvas pixels over which it gives way to the text; plug: the USB plug, 0..1 in */
const H = 94, S = 3, CS = 5, AW = 4096, AH = 4096;   /* S, CS: texture pixels per panel unit (panel and mats; legends) */
const KH = 36, MAT = 1.2, KEY = 10, BTN = 9;     /* heights (photos): knob above the panel, the rubber mat, key and button above the mat */
const BODY = "#18191c", PRINT = "#ececf0", RUB = "#ffc618", INK = "#3a3a3e", SLOT = "#55555c";   /* dark grey print on the rubber, grey light windows */
const L = LAYOUT;

/* ---- the texture ---- */
const AT = document.createElement("canvas"); AT.width = AW; AT.height = AH;
const A = AT.getContext("2d");
const nr = (x, y, w, h) => [x / AW, y / AH, w / AW, h / AH];
const surface = (x, y, w, h, col) => { A.fillStyle = col; A.fillRect(x, y, w, h); };
const rrect = (c, x, y, w, h, r) => { c.beginPath(); c.roundRect(x, y, w, h, Math.min(r, w / 2, h / 2)); };
// the panel: print, the holes the knobs sit in, the gap around each rubber mat
surface(0, 0, 900 * S, 530 * S, BODY);
A.save(); A.scale(S, S);
for (const [n, x, y, l] of L.knobs) {
  A.strokeStyle = PRINT; strokeText(A, l || n, x, y - 41, 9, 1.05, .5, 2.6);
}
for (const [x, y, w, h, r] of [L.octMat, L.btnMat, L.keyMat]) {
  rrect(A, x - 1.2, y - 1.2, w + 2.4, h + 2.4, r + 1.2); A.fillStyle = "#060607"; A.fill();
}
rrect(A, L.bezel[0] - .8, L.bezel[1] - .8, L.bezel[2] + 1.6, L.bezel[3] + 1.6, L.bezel[4] + .8); A.fillStyle = "#08080a"; A.fill();
A.restore();
const R_PANEL = nr(0, 0, 900 * S, 530 * S);
// the rubber mats: the pocket around each key and button, shadowed, and the small dots
const matTex = (ox, oy, [mx, my, mw, mh]) => {
  surface(ox, oy, mw * S, mh * S, RUB);
  A.save(); A.beginPath(); A.rect(ox, oy, mw * S, mh * S); A.clip(); A.translate(ox, oy); A.scale(S, S); A.translate(-mx, -my);
  const pk = L.pocket;
  const pocket = (x, y, w, h, r) => {
    A.save(); A.filter = `blur(${1.8 * S}px)`; rrect(A, x - w / 2 - pk * .4, y - h / 2 - pk * .4, w + pk * .8, h + pk * .8, r + pk * .4);
    A.fillStyle = "#6b4d00"; A.globalAlpha = .5; A.fill(); A.restore();
  };
  for (const [n, x, y, w, h] of L.buttons) pocket(x, y, w, h, n.startsWith("OCT") ? 6 : 7);
  for (const [x, y, w, h] of L.keys) pocket(x, y, w, h, w / 2);
  A.fillStyle = INK;
  for (const [x, y] of L.dots) { A.beginPath(); A.arc(x, y, 1.9, 0, 7); A.fill(); }
  A.restore();
  return nr(ox, oy, mw * S, mh * S);
};
const R_BTNMAT = matTex(2720, 0, L.btnMat), R_OCTMAT = matTex(2720, 400, L.octMat);
// the back edge, as seen from behind (u from the viewer's left, 792 x 62): M-VAVE's logo, the recessed connector panel
const R_BACK = nr(0, 1600, 792 * S, 80 * S);   /* as tall as the back face (z -4 to -84): not stretched */
{
  surface(0, 1600, 792 * S, 80 * S, BODY);
  A.save(); A.translate(0, 1600); A.scale(S, S); A.translate(-54, 0);
  const m = MVAVE.box.split(" ").map(Number), sc = 150 / m[2];
  A.save(); A.translate(96, 40 - (m[3] * sc) / 2); A.scale(sc, sc); A.fillStyle = "#f4f4f6"; A.fill(new Path2D(MVAVE.d)); A.restore();
  const v = 40, rr = (x, y, w, h, r) => rrect(A, x - w / 2, y - h / 2, w, h, r);
  rr(598, v, 306, 40, 9); A.fillStyle = "#26272b"; A.fill();
  let g = A.createLinearGradient(0, v - 20, 0, v + 20);
  g.addColorStop(0, "#000000b0"); g.addColorStop(.2, "#00000030"); g.addColorStop(.8, "#00000000"); g.addColorStop(1, "#ffffff18");
  A.fillStyle = g; A.fill(); A.strokeStyle = "#5a5b62"; A.lineWidth = .7; A.stroke();
  rr(476, v, 34, 32, 7); A.fillStyle = "#2c2d31"; A.fill(); A.strokeStyle = "#6a6b72"; A.lineWidth = .7; A.stroke();   /* the headphone jack's frame */
  const jack = (x, r) => { A.fillStyle = "#8a8a92"; A.beginPath(); A.arc(x, v, r + 1.6, 0, 7); A.fill();
    g = A.createRadialGradient(x, v - 1, .5, x, v, r); g.addColorStop(0, "#000"); g.addColorStop(1, "#141416");
    A.fillStyle = g; A.beginPath(); A.arc(x, v, r, 0, 7); A.fill(); };
  jack(476, 6); jack(540, 5.2);
  A.strokeStyle = "#9a9aa2"; A.lineWidth = .9; A.lineCap = "round";
  A.beginPath(); A.arc(503, v - 1, 4, Math.PI, 0); A.stroke(); A.fillStyle = "#9a9aa2"; A.fillRect(498.4, v - 1, 1.6, 3.2); A.fillRect(506, v - 1, 1.6, 3.2);
  A.strokeStyle = "#a4a4ac"; strokeText(A, "MIDI", 561, v, 5.6, .8, 0, 2.2);
  rr(600, v, 29, 11.5, 5.75); A.fillStyle = "#9a9aa2"; A.fill();
  rr(600, v, 26, 8.5, 4.25); A.fillStyle = "#050506"; A.fill();
  rr(600, v, 16, 2.4, 1.2); A.fillStyle = "#3a3a40"; A.fill();
  rr(672, v, 30, 15, 7.5); A.fillStyle = "#0b0b0d"; A.fill();
  g = A.createRadialGradient(664, v - 2, 1, 666, v, 7); g.addColorStop(0, "#4a4b50"); g.addColorStop(1, "#1a1a1d");
  A.fillStyle = g; A.beginPath(); A.arc(666, v, 6.5, 0, 7); A.fill();
  A.fillStyle = "#0a0a0b"; A.beginPath(); A.arc(728, v, 1.6, 0, 7); A.fill();
  A.restore();
}
// the legends: per key or button two cells. The first: red the printed legend, green its core that lights up (a thin
// rim of print stays around it, so a lit legend reads on the yellow), blue print that never lights. The second: the
// core blurred, the light that bleeds into the silicone.
let ax = 0, ay = 1860, rowH = 0;
function cell(w, h, paint) {
  const W = Math.ceil(w * CS), Hh = Math.ceil(h * CS), G = 1.5, W2 = Math.ceil(w * G), H2 = Math.ceil(h * G);
  if (ax + W + W2 + 24 > AW) { ax = 0; ay += rowH + 12; rowH = 0; }
  const x1 = ax + 6, x2 = x1 + W + 12; ax = x2 + W2 + 6; rowH = Math.max(rowH, Hh);
  A.fillStyle = "#000"; A.fillRect(x1 - 6, ay - 6, W + W2 + 24, Hh + 12);
  A.save(); A.translate(x1, ay); A.scale(CS, CS); paint(false, "#f00"); A.globalCompositeOperation = "lighter"; paint(false, "#0f0"); A.restore();
  A.save(); A.beginPath(); A.rect(x2, ay, W2, H2); A.clip(); A.filter = `blur(${2.4 * G}px)`; A.translate(x2, ay); A.scale(G, G); paint(true, "#f00"); A.restore();
  return [nr(x1, ay, W, Hh), nr(x2, ay, W2, H2)];
}
// the screen: its own small texture, redrawn for each view
const SC = document.createElement("canvas"); SC.width = SC.height = 480;
const SX = SC.getContext("2d");
/* the boot screen, as the FM-1 draws it: the page's logo, its sea at t (0..1) of the wavetable (SEA) */
const LOGO = [...logo.querySelectorAll("rect, circle, path")].filter((e) => !e.matches("svg:not(svg svg) > rect")).map((e) => {
  const n = (k) => +e.getAttribute(k) || 0, p = new Path2D(e.tagName === "path" ? e.getAttribute("d") : undefined);
  if (e.tagName === "rect") p.roundRect(n("x"), n("y"), n("width"), n("height"), n("rx")); if (e.tagName === "circle") p.arc(n("cx"), n("cy"), n("r"), 0, 7);
  return { p, fill: e.getAttribute("fill"), boat: !!e.closest(".boat"), sea: e.matches(".sea, .gap") }; });
const WORD_W = +logo.querySelector(":scope > svg:last-of-type").getAttribute("viewBox").split(" ")[2];
function drawBoot(t) {
  const c = SX, [dy, r] = SEA.ride(t, 1), line = SEA.line(t), sea = new Path2D(line), under = new Path2D(line + " V214 H17 Z");
  c.fillStyle = "#000"; c.fillRect(0, 0, 480, 480); c.save(); c.scale(2, 2);   /* the FM-1's 240 x 240 pixels */
  c.save(); c.translate(45, -5); c.scale(150 / 240, 150 / 240);
  c.save(); c.translate(120, 176 + dy); c.rotate(r * Math.PI / 180); c.translate(-120, -176); for (const e of LOGO) if (e.boat) { c.fillStyle = e.fill; c.fill(e.p); } c.restore();
  c.lineCap = c.lineJoin = "round"; c.fillStyle = c.strokeStyle = "#000"; c.lineWidth = 26; c.fill(under); c.stroke(sea); c.strokeStyle = "#287CFF"; c.lineWidth = 11; c.stroke(sea); c.restore();
  c.save(); c.translate(36, 134 + 114 * 168 / WORD_W); c.scale(168 / WORD_W, 168 / WORD_W); const w = LOGO.at(-1); c.fillStyle = w.fill; c.fill(w.p); c.restore();
  c.textAlign = "center"; c.font = "500 14px ui-monospace, Menlo, monospace"; c.fillStyle = "#c4c4cc"; c.fillText("26.1", 120, 212); c.restore();
}
const upScreen = (tx) => { gl.bindTexture(gl.TEXTURE_2D, tx); gl.texImage2D(gl.TEXTURE_2D, 0, gl.RGBA, gl.RGBA, gl.UNSIGNED_BYTE, SC); gl.generateMipmap(gl.TEXTURE_2D); };

/* ---- the shapes ---- */
const vs = `#version 300 es
layout(location=0) in vec3 aP; layout(location=1) in vec3 aN; layout(location=2) in vec2 aT;
uniform mat4 uMV, uP, uSM; uniform mat3 uNM; uniform vec2 uOff, uPiv; uniform vec4 uMove; uniform vec3 uSq;
centroid out vec3 vN; out vec3 vV, vO, vS; centroid out vec2 vUV;
void main() {
  float c = cos(uMove.w), s = sin(uMove.w); mat2 R = mat2(c, s, -s, c);      /* a knob turned, a key pressed, the plug pushed in */
  vec2 q = (aP.xy - uPiv) * uSq.yz;                                          /* a soft key: the middle gives most, the sides bulge */
  vec3 P = vec3(R * (aP.xy - uPiv) * (1. + .045 * uSq.x) + uPiv, aP.z - 2.6 * uSq.x * max(0., 1. - dot(q, q))) + uMove.xyz, N = vec3(R * aN.xy, aN.z);
  vec4 p = uMV * vec4(P, 1.); vV = p.xyz; vO = P; vN = uNM * N; vUV = aT;
  vS = (uSM * vec4(P + N * .7, 1.)).xyz * .5 + .5;
  gl_Position = uP * p; gl_Position.xy += uOff * gl_Position.w; }`;
const fs = `#version 300 es
precision highp float; precision highp sampler2DShadow;
centroid in vec3 vN; in vec3 vV, vO, vS; centroid in vec2 vUV; out vec4 o;
uniform sampler2D uTex; uniform sampler2DShadow uSh; uniform int uMode;
uniform vec3 uCol, uInk, uLab, uGlowCol, uEye, uHole; uniform vec4 uR, uR2;
uniform vec2 uFade; uniform float uGlow, uSpec, uRough, uAlpha, uSheen, uKnobR;
const vec3 L1 = normalize(vec3(-.42, .72, .62)), L2 = normalize(vec3(.85, .1, .5));
vec3 lin(vec3 c) { return pow(c, vec3(2.2)); }
float hash(vec2 p) { return fract(52.9829189 * fract(dot(p, vec2(.06711056, .00583715)))); }
vec3 show(vec3 c) {   /* a soft shoulder that keeps the hue, sRGB, a dither against banding */
  float m = max(c.r, max(c.g, c.b)); if (m > .7) c *= (.7 + .3 * (1. - exp((.7 - m) / .3))) / m;
  return pow(max(c, 0.), vec3(1. / 2.2)) + (hash(gl_FragCoord.xy) - .5) / 255.; }
float lit(vec3 q) {   /* the key light's soft shadow: 16 taps on a disc, turned per pixel */
  float a = hash(gl_FragCoord.xy) * 6.2832, sum = 0.;
  for (int i = 0; i < 16; i++) { float r = sqrt((float(i) + .5) / 16.) * .0052, t = a + float(i) * 2.39996;
    sum += texture(uSh, vec3(q.xy + r * vec2(cos(t), sin(t)), q.z - .0012)); }
  return sum / 16.; }
vec3 room(vec3 r) {   /* what the surfaces mirror: a dark studio, a wide softbox above, a dim strip to the right */
  float up = smoothstep(.1, .95, r.y) * smoothstep(-.9, .5, r.z + .6), side = smoothstep(.55, .95, r.x) * .35;
  return vec3(.02) + vec3(1., .98, .95) * up * .8 + vec3(.7, .8, 1.) * side; }
float fade() { return uFade.y > 0. ? smoothstep(uFade.x, uFade.y, gl_FragCoord.x) : 1.; }   /* gives way to the text */
void main() {
  vec2 t = clamp(vUV, 0., 1.);
  if (uMode == 4) { vec2 q = abs(t - .5) * 2.; float d = length(max(q - vec2(.8, .74), 0.)) / .2;
    o = vec4(0., 0., 0., uAlpha * (1. - smoothstep(0., 1., d))) * fade(); return; }
  if (uMode == 7) { float g = 1. - min(length(t - .5) * 2., 1.); g = g * g * (3. - 2. * g);
    o = vec4(max(vec3(.085, .062, .012) * g + (hash(gl_FragCoord.xy) - .5) / 255., 0.), 0.); return; }
  if (uMode == 5) { float d = length(t - .5) * 2.; float a = uAlpha * uGlow * pow(1. - smoothstep(0., 1., d), 2.);
    o = vec4(lin(uGlowCol) * a, 0.); return; }
  vec3 N = normalize(vN), V = normalize(-vV), base = lin(uCol), emit = vec3(0.);
  if (uMode == 6) {   /* a knob's hole: the ray goes on below the panel, to the wall, the knob or the metal ring */
    vec2 p = vO.xy - uHole.xy; float R = uHole.z, w = fwidth(length(p)), cover = 1. - smoothstep(R - w, R + w, length(p));
    vec3 d = normalize(vO - uEye); vec2 q = p + d.xy * (3.4 / max(-d.z, .05));
    float r = length(q), e = fwidth(r) + .25, ang = atan(q.y, q.x);
    float turned = .5 + .5 * cos(2. * (ang + 2.1)), ridge = .82 + .18 * cos(r * 5.2);       /* turned metal: two bright lobes */
    vec3 metal = vec3(.62, .63, .67) * (.1 + .9 * turned * turned) * ridge;
    metal *= mix(.3, 1., lit(vS)) * smoothstep(R, R - 2.2, r);                               /* the wall shades its edge */
    float steps = 0.; for (int i = 1; i <= 4; i++) steps = max(steps, 1. - smoothstep(uKnobR - .6, uKnobR + .5, length(mix(p, q, float(i) / 4.))));
    vec3 c = mix(metal, vec3(.004), max(steps, smoothstep(R - e, R, r)));
    o = vec4(show(c) * cover, cover) * fade(); return; }
  if (uMode == 1) base = lin(texture(uTex, uR.xy + t * uR.zw).rgb);
  if (uMode == 3) emit = lin(texture(uTex, t).rgb);
  if (uMode == 2) {
    vec3 s = texture(uTex, uR.xy + t * uR.zw).rgb; float b = texture(uTex, uR2.xy + t * uR2.zw).r;
    vec3 gc = lin(uGlowCol);
    base = mix(base, mix(lin(uInk), vec3(0.), uGlow), s.r);        /* lit, the print shows the light's colour */
    base = mix(base, mix(lin(uLab), vec3(0.), uGlow), s.b);        /* the light window: grey, translucent */
    emit = uGlow * gc * (max(s.g, s.b) * .95 + b * .14);
  }
  /* highlights as wide as the pixel sees the surface curve: thin edges stay calm */
  vec3 nx = dFdx(N), ny = dFdy(N); float var = min(.5 * (dot(nx, nx) + dot(ny, ny)), .5), n = uRough / (1. + uRough * var);
  float nv = max(dot(N, V), 0.), d1 = max(dot(N, L1), 0.), d2 = pow(max(dot(N, L2) * .7 + .3, 0.), 2.), sh = lit(vS);
  float sink = mix(.62, 1., smoothstep(-94., -20., vO.z));                                    /* darker towards the table */
  vec3 amb = mix(vec3(.05, .05, .058), vec3(.24, .24, .26), .5 + .5 * N.y) * sink;
  float sp = pow(max(dot(N, normalize(L1 + V)), 0.), n) * (n + 2.) / 8. * sh;
  float fr = uSpec + pow(1. - nv, 5.) * min(uSpec * 12., .35);
  vec3 mir = room(reflect(-V, N)) * fr * mix(.45, 1., sh);
  vec3 sheen = uSheen * base * pow(1. - nv, 3.);
  vec3 c = base * (amb + d1 * sh * vec3(1., .975, .94) * 1.02 + d2 * vec3(.6, .66, .8) * .2 * sink) + uSpec * sp * .9 + mir + sheen + emit;
  o = vec4(show(c), 1.) * fade();
}`;
/* the shadow map: the FM-1 as the key light sees it */
const SHN = 2048, svs = `#version 300 es
layout(location=0) in vec3 aP; uniform mat4 uSM; uniform vec2 uPiv; uniform vec4 uMove;
void main() { float c = cos(uMove.w), s = sin(uMove.w); gl_Position = uSM * vec4(vec3(mat2(c, s, -s, c) * (aP.xy - uPiv) + uPiv, aP.z) + uMove.xyz, 1.); }`, sfs = `#version 300 es
precision lowp float; void main() {}`;
function program(v, f, names) {
  const pr = gl.createProgram();
  for (const [type, src] of [[gl.VERTEX_SHADER, v], [gl.FRAGMENT_SHADER, f]]) {
    const s = gl.createShader(type); gl.shaderSource(s, src); gl.compileShader(s);
    if (!gl.getShaderParameter(s, gl.COMPILE_STATUS)) console.error(gl.getShaderInfoLog(s));
    gl.attachShader(pr, s);
  }
  gl.linkProgram(pr); const u = {}; for (const n of names) u[n] = gl.getUniformLocation(pr, n);
  return [pr, u];
}
const [prog, U] = program(vs, fs, ["uMV", "uP", "uSM", "uNM", "uOff", "uTex", "uSh", "uMode", "uCol", "uInk", "uLab", "uGlowCol", "uEye", "uHole",
  "uKnobR", "uMove", "uSq", "uPiv", "uFade", "uR", "uR2", "uGlow", "uSpec", "uRough", "uAlpha", "uSheen"]);
const [sprog, SU] = program(svs, sfs, ["uSM", "uMove", "uPiv"]);
const tShadow = gl.createTexture(), fbo = gl.createFramebuffer();
gl.bindTexture(gl.TEXTURE_2D, tShadow); gl.texStorage2D(gl.TEXTURE_2D, 1, gl.DEPTH_COMPONENT24, SHN, SHN);
for (const [k, v] of [["MIN_FILTER", "LINEAR"], ["MAG_FILTER", "LINEAR"], ["WRAP_S", "CLAMP_TO_EDGE"], ["WRAP_T", "CLAMP_TO_EDGE"], ["COMPARE_MODE", "COMPARE_REF_TO_TEXTURE"], ["COMPARE_FUNC", "LEQUAL"]])
  gl.texParameteri(gl.TEXTURE_2D, gl["TEXTURE_" + k], gl[v]);
gl.bindFramebuffer(gl.FRAMEBUFFER, fbo); gl.framebufferTexture2D(gl.FRAMEBUFFER, gl.DEPTH_ATTACHMENT, gl.TEXTURE_2D, tShadow, 0);
gl.drawBuffers([gl.NONE]); gl.readBuffer(gl.NONE); gl.bindFramebuffer(gl.FRAMEBUFFER, null);
let put = null;
function upload(P, N, T, I) {
  const vao = gl.createVertexArray(); gl.bindVertexArray(vao);
  [[P, 3], [N, 3], [T, 2]].forEach(([d, n], i) => { gl.bindBuffer(gl.ARRAY_BUFFER, gl.createBuffer());
    gl.bufferData(gl.ARRAY_BUFFER, new Float32Array(d), gl.STATIC_DRAW); gl.enableVertexAttribArray(i); gl.vertexAttribPointer(i, n, gl.FLOAT, false, 0, 0); });
  gl.bindBuffer(gl.ELEMENT_ARRAY_BUFFER, gl.createBuffer()); gl.bufferData(gl.ELEMENT_ARRAY_BUFFER, new Uint32Array(I), gl.STATIC_DRAW);
  gl.bindVertexArray(null); return { vao, n: I.length };
}
/* a rounded solid: outline w x h with corner radius r at (x, y); from z0 up by height; o.edge / o.bottom: the radius of
   the rounded top / bottom edge; o.dome: how far the top bulges; o.knurl: ridges around the side */
function solid(x, y, w, h, z0, height, o = {}) {
  const r = Math.min(o.r ?? 0, w / 2, h / 2), te = o.edge ?? 0, be = o.bottom ?? 0, seg = o.seg ?? 8, k = o.k ?? 6, dome = o.dome ?? 0;
  const out = [];
  for (const [cx, cy, a0] of [[w - r, r, -90], [w - r, h - r, 0], [r, h - r, 90], [r, r, 180]])
    for (let i = 0; i <= seg; i++) {
      const a = ((a0 + (90 * i) / seg) * Math.PI) / 180, q = out[out.length - 1], z0_ = (v) => (Math.abs(v) < 1e-9 ? 0 : v), c = z0_(Math.cos(a)), s = z0_(Math.sin(a));
      const e = 2 / (o.n ?? 2), pc = Math.sign(c) * Math.abs(c) ** e, ps = Math.sign(s) * Math.abs(s) ** e;
      const gx = Math.sign(c) * Math.abs(c) ** (2 - e), gy = Math.sign(s) * Math.abs(s) ** (2 - e), gl_ = Math.hypot(gx, gy);
      const p = [cx + r * pc, cy + r * ps, gx / gl_, gy / gl_];
      if (!q || Math.hypot(p[0] - q[0], p[1] - q[1]) > 1e-4) out.push(p);
    }
  if (Math.hypot(out[0][0] - out.at(-1)[0], out[0][1] - out.at(-1)[1]) < 1e-4) out.pop();
  const rings = [];
  if (be) for (let i = 0; i <= k; i++) { const f = -Math.PI / 2 + (Math.PI / 2) * i / k; rings.push([be * (1 - Math.cos(f)), be * (1 + Math.sin(f)), Math.cos(f), Math.sin(f)]); }
  else rings.push([0, 0, 1, 0]);
  if (te) for (let i = 0; i <= k; i++) { const f = (Math.PI / 2) * i / k; rings.push([te * (1 - Math.cos(f)), height - te + te * Math.sin(f), Math.cos(f), Math.sin(f)]); }
  else rings.push([0, height, 1, 0]);
  const P = [], N = [], T = [], I = [], m = out.length;
  let side = true;   /* the sides take the texture's corner (plain colour); the top takes the texture */
  const vert = (px_, py_, z, nx, ny, nz) => { P.push(x + px_, y + py_, z0 + z); N.push(nx, ny, nz); T.push(side ? .004 : px_ / w, side ? .004 : py_ / h); return P.length / 3 - 1; };
  const band = (a0, b0) => { for (let i = 0; i < m; i++) { const j = (i + 1) % m; I.push(a0 + i, a0 + j, b0 + j, a0 + i, b0 + j, b0 + i); } };
  rings.forEach(([d, z, nh, nz], ri) => {
    const s0 = P.length / 3;
    for (let i = 0; i < m; i++) {
      const [px_, py_, nx, ny] = out[i]; let hx = nx * nh, hy = ny * nh, dd = d;
      if (o.ribs) { const th = Math.atan2(ny, nx), dr = o.depth * .5 * o.ribs * Math.sin(o.ribs * th) / r;
        dd += o.depth * (.5 - .5 * Math.cos(o.ribs * th)); const t = -dr * nh, l = Math.hypot(1, t); hx = (hx - ny * t * nh) / l; hy = (hy + nx * t * nh) / l; }
      vert(px_ - nx * dd, py_ - ny * dd, z, hx, hy, nz);
    }
    if (ri) band(s0 - m, s0);
  });
  const dT = rings.at(-1)[0], zT = rings.at(-1)[1], cx = w / 2, cy = h / 2, RN = dome ? 7 : 1;
  let prev = -1; side = false;
  for (let s = 0; s < RN; s++) {
    const rho = 1 - s / RN, s0 = P.length / 3;
    for (let i = 0; i < m; i++) {
      const [px_, py_, nx, ny] = out[i], rb = o.ribs ? o.depth * (.5 - .5 * Math.cos(o.ribs * Math.atan2(ny, nx))) : 0;
      const dx = px_ - nx * (dT + rb) - cx, dy = py_ - ny * (dT + rb) - cy, Ld = Math.hypot(dx, dy) || 1;
      const sl = (2 * dome * rho) / Ld, nn = Math.hypot(sl, 1);
      vert(cx + dx * rho, cy + dy * rho, zT + dome * (1 - rho * rho), (dx / Ld) * sl / nn, (dy / Ld) * sl / nn, 1 / nn);
    }
    if (prev >= 0) band(prev, s0);
    prev = s0;
  }
  const c0 = vert(cx, cy, zT + dome, 0, 0, 1);
  for (let i = 0; i < m; i++) I.push(prev + i, prev + (i + 1) % m, c0);
  return (put || upload)(P, N, T, I);
}
function quad(p0, p1, p3, n) {   /* corner p0 (uv 0,0), p1 (1,0), p3 (0,1) */
  const p2 = p0.map((v, i) => p1[i] + p3[i] - v);
  return upload([...p0, ...p1, ...p2, ...p3], [...n, ...n, ...n, ...n], [0, 0, 1, 0, 1, 1, 0, 1], [0, 1, 2, 0, 2, 3]);
}

/* ---- the FM-1 ---- */
/* MASTER is a potentiometer: 270 degrees between its stops, the quarter at the bottom out of reach (drawn at its lower
   stop); the other knobs are encoders and go round */
const potAngle = (v) => Math.min(1, Math.max(0, v)) * 1.5 * Math.PI;
const items = [];
/* st: what a part does, one for each place it is shown in (sets): g lit, d pressed, a turned (radians); each follows its target */
const add = (mesh, m = {}) => { const it = { mesh, mode: 0, col: BODY, spec: .1, rough: 12, ...m, st: Array.from({ length: sets }, () => ({ g: 0, d: 0, a: 0, tg: 0, td: 0, ta: 0 })) }; items.push(it); return it; };
const CLICK = [.85, .7], SQUISH = [.24, .16];   /* how far a press goes a frame, down and up: a button snaps over, a key gives slowly */
const SILICONE = { col: RUB, spec: .012, rough: 7, sheen: .25 }, PLASTIC = { spec: .035, rough: 14 };
const shadow = { mesh: quad([-50, -40, -H - 6.5], [950, -40, -H - 6.5], [-50, 570, -H - 6.5], [0, 0, 1]), mode: 4, alpha: .8 };
/* the case: the top shell and the bottom pan, flush, each edge slightly rounded where they meet: the seam */
add(solid(0, 0, 900, 530, -H + 10, H - 10, { r: 70, n: 2.6, edge: 4, bottom: .9, seg: 40, k: 8 }), { ...PLASTIC, mode: 1, r: R_PANEL });
add(solid(0, 0, 900, 530, -H, 10, { r: 70, n: 2.6, edge: .9, bottom: 4, seg: 40, k: 6 }), { ...PLASTIC });
for (const [x, y] of [[62, 62], [838, 62], [62, 468], [838, 468]]) add(solid(x - 18, y - 18, 36, 36, -H - 8, 8, { r: 18, seg: 14, edge: 3, k: 3 }), { col: "#0e0e10", spec: .01 });
add(quad([846, -0.2, -6], [54, -0.2, -6], [846, -0.2, -H + 12], [0, -1, 0]), { ...PLASTIC, mode: 1, r: R_BACK });
{ const [x, y, w, h, r] = L.bezel; add(solid(x, y, w, h, -.5, 1.3, { r, n: 2.3, edge: .6, seg: 20, k: 4 }), { col: "#040405", spec: .009, rough: 300 }); }   /* glass, almost flush */
{ const [x, y, w, h] = L.display; add(quad([x, y, .9], [x + w, y, .9], [x, y + h, .9], [0, 0, 1]), { mode: 3, col: "#000000", spec: .006, rough: 300 }); }
for (const [n, x, y] of L.knobs) {
  const R = L.knobR;
  add(quad([x - 24, y - 24, .06], [x + 24, y - 24, .06], [x - 24, y + 24, .06], [0, 0, 1]), { mode: 6, hole: [x, y, L.holeR], cast: false });
  add(solid(x - R, y - R, 2 * R, 2 * R, -1, KH + 1, { r: R, edge: 1.3, seg: 54, k: 5, ribs: 18, depth: 2 }), { col: "#131315", spec: .035, rough: 22, knob: n, piv: [x, y] });
  add(solid(x - R + 3, y - R + 3, 2 * R - 6, 2 * R - 6, KH - .6, .9, { r: R - 3, edge: .5, seg: 20, k: 3 }), { col: "#4b4c54", spec: .1, rough: 10, knob: n, piv: [x, y] });   /* the grey cap */
  if (n === "MASTER") { const a = (225 * Math.PI) / 180, px_ = x + Math.sin(a) * 9, py_ = y - Math.cos(a) * 9;
    add(solid(px_ - 1.5, py_ - 1.5, 3, 3, KH + .2, .3, { r: 1.5, seg: 10 }), { col: "#f4f4f4", spec: .02, rough: 10, knob: n, piv: [x, y] }); }
}
for (const [n, x, y, w, h, l] of L.buttons) {
  const two = l.includes("/"), oct = n.startsWith("OCT");
  const [r1, r2] = cell(w, h, (blur, col, rim) => {
    A.strokeStyle = A.fillStyle = col;   /* bold, squared with round corners; the gaps wider than the strokes */
    if (two) { const [a, b] = l.split("/"), tw = strokeText(A, a, w / 2, h / 2 - 6, 6.8, 1.6, 1.8, 3.4);
      strokeText(A, b, w / 2, h / 2 + 6, 6.8, 1.6, 1.8, 3.4); A.fillRect(w / 2 - tw / 2 - .8, h / 2 - .5, tw + 1.6, 1); }
    else strokeText(A, l, w / 2, h / 2, oct ? 7 : 8.4, oct ? 1.6 : 1.95, 1.8, oct ? 3 : 3.2);
  });
  const led = { "PLAY/STOP": "#22ff7a", REC: "#ff2418" }[n];   /* PLAY/STOP is two-colour: green playing, red recording */
  add(solid(x - w / 2, y - h / 2, w, h, MAT - 2, BTN + 2, { r: oct ? 6.5 : 8, n: 2.2, edge: 2.8, seg: 14, k: 8, dome: .4 }),
      { ...SILICONE, mode: 2, r: r1, r2, ink: INK, glowCol: led || "#6f7dff", name: n, press: 2.8, feel: CLICK });
}
const KEYN = [1, 3, 5, 8, 10, 13, 15, 17, 20, 22, 25, 0, 2, 4, 6, 7, 9, 11, 12, 14, 16, 18, 19, 21, 23, 24, 26];   /* the keys as drawn (black, white) -> the FM-1's key: 0 = F3 */
L.keys.forEach(([x, y, w, h, bt, bl, l], ki) => {
  const top = y - h / 2;
  const [r1, r2] = cell(w, h, (blur, col) => {
    A.fillStyle = !blur && col === "#f00" ? "#00f" : col; rrect(A, w / 2 - 2.6, bt - top, 5.2, bl, 2.6); A.fill();
    A.strokeStyle = col; if (l) strokeText(A, l, w / 2, 372 - top, 5.8, 1.05, 2, 2.9);
  });
  add(solid(x - w / 2, top, w, h, MAT - 2, KEY + 2, { r: w / 2, edge: 3.6, seg: 24, k: 9, dome: .5 }),
      { ...SILICONE, mode: 2, r: r1, r2, ink: INK, glowCol: "#ffffff", name: "K" + KEYN[ki], press: 5.5, feel: SQUISH, piv: [x, y], soft: [2 / w, 2 / h] });
});

for (const it of items) if (it.knob === "MASTER") for (const s of it.st) s.a = s.ta = potAngle(.7);

{ const R_KEYMAT = matTex(0, ay + rowH + 12, L.keyMat);
  if (ay + rowH + 12 + L.keyMat[3] * S > AH) console.warn("fm1: the texture is too small");
  for (const [[x, y, w, h, r], rect] of [[L.keyMat, R_KEYMAT], [L.btnMat, R_BTNMAT], [L.octMat, R_OCTMAT]])
    add(solid(x, y, w, h, -1, 1 + MAT, { r, edge: 1, seg: 20, k: 4 }), { ...SILICONE, mode: 1, r: rect }); }

/* the USB-C cable: a plug, its grip and the cable, lying along -y behind the port (x 300, z -44) */
function rod(x, z, y0, len, w, h, o) {   /* a solid laid down: its height runs away from the back edge */
  const keep = upload; let m; const lay = (P, N, T, I) => { for (const A of [P, N]) for (let i = 0; i < A.length; i += 3) { const a = A[i], b = A[i + 1], c = A[i + 2]; A[i] = a; A[i + 1] = -c; A[i + 2] = b; } return keep(P, N, T, I); };
  put = lay; try { m = solid(x - w / 2, z - h / 2, w, h, y0, len, o); } finally { put = keep; } return m;
}
for (const [y0, len, w, h, o, c] of [[-14, 18, 25, 8, { r: 4, seg: 10 }, { col: "#a5a7ae", spec: .3, rough: 30 }],
  [4, 50, 36, 17, { r: 7, seg: 12, edge: 3, bottom: 2 }, { col: RUB, spec: .012, rough: 7, sheen: .25 }], [50, 1500, 10, 10, { r: 5, seg: 12 }, { col: RUB, spec: .012, rough: 7, sheen: .25 }]])
  add(rod(300, -44, y0, len, w, h, o), { ...c, plug: 1, cast: false });

/* ---- textures ---- */
const tex = (src, mip) => {
  const t = gl.createTexture(); gl.bindTexture(gl.TEXTURE_2D, t);
  gl.texImage2D(gl.TEXTURE_2D, 0, gl.RGBA, gl.RGBA, gl.UNSIGNED_BYTE, src);
  gl.texParameteri(gl.TEXTURE_2D, gl.TEXTURE_MIN_FILTER, mip ? gl.LINEAR_MIPMAP_LINEAR : gl.LINEAR);
  gl.texParameteri(gl.TEXTURE_2D, gl.TEXTURE_MAG_FILTER, gl.LINEAR);
  gl.texParameteri(gl.TEXTURE_2D, gl.TEXTURE_WRAP_S, gl.CLAMP_TO_EDGE); gl.texParameteri(gl.TEXTURE_2D, gl.TEXTURE_WRAP_T, gl.CLAMP_TO_EDGE);
  const an = gl.getExtension("EXT_texture_filter_anisotropic");
  if (an && mip) gl.texParameterf(gl.TEXTURE_2D, an.TEXTURE_MAX_ANISOTROPY_EXT, Math.min(8, gl.getParameter(an.MAX_TEXTURE_MAX_ANISOTROPY_EXT)));
  if (mip) gl.generateMipmap(gl.TEXTURE_2D);
  return t;
};
const tAtlas = tex(AT, true);
SX.fillStyle = "#000"; SX.fillRect(0, 0, 480, 480);
const tScreens = Array.from({ length: sets }, () => tex(SC, true));
const glowQ = quad([-1, -1, 0], [1, -1, 0], [-1, 1, 0], [0, 0, 1]);
const RAD = Math.PI / 180;
/* ---- a frame's lights, presses and turns become targets of set k: [screen, ms, lights low, high, buttons down, keys down, knobs x 7] ---- */
const BTN_N = ["FX", "SEL", "ENV", "LFO", "EDIT", "GLO", "HOME", "SAVE", "ARP", "SEQ", "PLAY/STOP", "REC", "OCT−", "OCT+"];
const KNOB_N = ["SELECT", "ALGORITHM", "PRESETS", "KNOB 1", "KNOB 2", "KNOB 3", "KNOB 4"];
const shown = Array(sets).fill(-1);   /* the screen in each texture; -2: the boot screen */
function apply(k, f, show) {
  const [scr, , lo, hi, down, keys, ...pos] = f;
  for (const it of items) { const s = it.st[k];
    if (it.knob) s.ta = it.knob === "MASTER" ? s.ta : (pos[KNOB_N.indexOf(it.knob)] || 0) * 15 * RAD;   /* 24 clicks a turn */
    else if (it.name) { const key = it.name[0] === "K" ? +it.name.slice(1) : -1, b = key < 0 ? BTN_N.indexOf(it.name) : -1, id = key < 0 ? b : 14 + key;
      s.tg = id < 32 ? lo >>> id & 1 : hi >>> (id - 32) & 1; s.td = key < 0 ? down >>> b & 1 : keys >>> key & 1; } }
  if (show && shown[k] !== scr) { show(scr); upScreen(tScreens[k]); shown[k] = scr; }
}
const boot = (k, t) => { drawBoot(t); upScreen(tScreens[k]); shown[k] = -2; };
/* move set k towards its targets; true while something still moves */
function settle(k, now) {
  let m = false;
  for (const it of items) { if (!it.name && !it.knob) continue; const s = it.st[k];
    for (const [v, t, r] of [["g", "tg", .3], ["d", "td", (it.feel || CLICK)[s.td > s.d ? 0 : 1]], ["a", "ta", .3]]) { const d = s[t] - s[v]; if (Math.abs(d) > 2e-3) { s[v] += d * (now ? 1 : r); m = true; } else s[v] = s[t]; } }
  return m;
}
const rgb = (h) => [1, 3, 5].map((i) => parseInt(h.slice(i, i + 2), 16) / 255);
const M = {
  mul(a, b) { const o = new Float32Array(16); for (let c = 0; c < 4; c++) for (let r = 0; r < 4; r++) { let s = 0; for (let k = 0; k < 4; k++) s += a[k * 4 + r] * b[c * 4 + k]; o[c * 4 + r] = s; } return o; },
  id() { const o = new Float32Array(16); o[0] = o[5] = o[10] = o[15] = 1; return o; },
  rx(a) { const o = M.id(), c = Math.cos(a), s = Math.sin(a); o[5] = c; o[6] = s; o[9] = -s; o[10] = c; return o; },
  rz(a) { const o = M.id(), c = Math.cos(a), s = Math.sin(a); o[0] = c; o[1] = s; o[4] = -s; o[5] = c; return o; },
  sc(x, y, z) { const o = M.id(); o[0] = x; o[5] = y; o[10] = z; return o; },
  tr(x, y, z) { const o = M.id(); o[12] = x; o[13] = y; o[14] = z; return o; },
};
/* draw a view into the canvas, w x h CSS pixels; k: CSS pixels per panel unit; off: where the panel's point lands (0..1);
   D: the camera's distance in CSS pixels (far: little perspective, as the eye sees a small object) */
const LD = (() => { const l = Math.hypot(-.42, .72, .62); return [-.42 / l, .72 / l, .62 / l]; })();   /* the key light (L1 in the shader) */
const LV = (() => {   /* view directions to the light's: z towards it */
  const z = LD, xl = Math.hypot(z[2], z[0]), x = [z[2] / xl, 0, -z[0] / xl], y = [z[1] * x[2], z[2] * x[0] - z[0] * x[2], -z[1] * x[0]];
  return new Float32Array([x[0], y[0], z[0], 0, x[1], y[1], z[1], 0, x[2], y[2], z[2], 0, 0, 0, 0, 1]);
})();
const moveOf = (it, set) => { const s = it.st[set]; return it.plug ? [0, -(1 - fx.plug) * 420, 0, 0] : [0, 0, -(it.press || 0) * s.d, s.a]; };
/* px: the size in canvas pixels, from its bottom left corner; set: whose lights and presses (0 the page's, 1 the map's) */
function draw(v, w, h, k, off, D, px, set) {
  const rad = RAD, rx = v.rx, rz = v.rz;
  const mv = [M.tr(0, 0, -D), M.rx(-rx * rad), M.rz(-rz * rad), M.sc(k, -k, k), M.tr(-v.x, -v.y, 0)].reduce(M.mul);
  const turn = M.mul(M.rx(-rx * rad), M.rz(-rz * rad)), sm = [M.sc(1 / 545, 1 / 545, -1 / 560), LV, turn, M.sc(1, -1, 1), M.tr(-450, -265, 40)].reduce(M.mul);
  gl.bindFramebuffer(gl.FRAMEBUFFER, fbo); gl.viewport(0, 0, SHN, SHN); gl.useProgram(sprog); gl.uniformMatrix4fv(SU.uSM, false, sm);
  gl.enable(gl.DEPTH_TEST); gl.depthMask(true); gl.disable(gl.BLEND); gl.clear(gl.DEPTH_BUFFER_BIT); gl.enable(gl.POLYGON_OFFSET_FILL); gl.polygonOffset(1.5, 2);
  for (const it of items) if (it.cast !== false) { gl.uniform4fv(SU.uMove, moveOf(it, set)); gl.uniform2fv(SU.uPiv, it.piv || [0, 0]); gl.bindVertexArray(it.mesh.vao); gl.drawElements(gl.TRIANGLES, it.mesh.n, gl.UNSIGNED_INT, 0); }
  gl.disable(gl.POLYGON_OFFSET_FILL); gl.bindFramebuffer(gl.FRAMEBUFFER, null); gl.useProgram(prog);
  gl.viewport(0, 0, ...px); gl.clearColor(0, 0, 0, 0); gl.clear(gl.COLOR_BUFFER_BIT | gl.DEPTH_BUFFER_BIT);
  gl.activeTexture(gl.TEXTURE1); gl.bindTexture(gl.TEXTURE_2D, tShadow); gl.uniform1i(U.uSh, 1); gl.uniformMatrix4fv(U.uSM, false, sm);
  /* the eye in panel units: undo the view (turn is a rotation: its inverse is its transpose) */
  const ez = D / k, ex = [turn[2] * ez, turn[6] * ez, turn[10] * ez]; gl.uniform3f(U.uEye, v.x + ex[0], v.y - ex[1], ex[2]); gl.uniform1f(U.uKnobR, L.knobR - 1);
  const f = D / (h / 2), n = D * .4, fa = D * 1.8, P = new Float32Array(16);
  P[0] = f / (w / h); P[5] = f; P[10] = (fa + n) / (n - fa); P[11] = -1; P[14] = (2 * fa * n) / (n - fa);
  gl.uniformMatrix4fv(U.uMV, false, mv); gl.uniformMatrix4fv(U.uP, false, P);
  gl.uniformMatrix3fv(U.uNM, false, [mv[0], mv[1], mv[2], mv[4], mv[5], mv[6], mv[8], mv[9], mv[10]]);
  gl.uniform2f(U.uOff, off[0] * 2 - 1, 1 - off[1] * 2);
  gl.uniform1i(U.uTex, 0); gl.activeTexture(gl.TEXTURE0);
  const one = (it) => {
    gl.bindTexture(gl.TEXTURE_2D, it.mode === 3 ? tScreens[set] : tAtlas);
    gl.uniform1i(U.uMode, it.mode); gl.uniform3fv(U.uCol, rgb(it.col || BODY)); gl.uniform3fv(U.uInk, rgb(it.ink || INK)); gl.uniform3fv(U.uLab, rgb(SLOT));
    gl.uniform3fv(U.uGlowCol, rgb(it.glowCol || "#ffffff")); gl.uniform4fv(U.uR, it.r || [0, 0, 1, 1]); gl.uniform4fv(U.uR2, it.r2 || [0, 0, 1, 1]);
    gl.uniform1f(U.uGlow, it.st ? it.st[set].g : 0); gl.uniform4fv(U.uMove, it.st ? moveOf(it, set) : [0, 0, 0, 0]); gl.uniform2fv(U.uPiv, it.piv || [0, 0]); gl.uniform3f(U.uSq, it.soft ? it.st[set].d : 0, ...(it.soft || [0, 0])); gl.uniform3fv(U.uHole, it.hole || [0, 0, 1]); gl.uniform1f(U.uSpec, it.spec || 0);
    gl.uniform1f(U.uRough, it.rough || 8); gl.uniform1f(U.uAlpha, it.alpha ?? 1); gl.uniform1f(U.uSheen, it.sheen || 0);
    gl.bindVertexArray(it.mesh.vao); gl.drawElements(gl.TRIANGLES, it.mesh.n, gl.UNSIGNED_INT, 0);
  };
  gl.uniform2fv(U.uFade, set ? [0, 0] : fx.fade);
  if (!set && fx.glow) {   /* a warm glow behind it */
    const g = 700 * k; gl.uniformMatrix4fv(U.uMV, false, [M.tr(0, 0, -D), M.sc(g, g * .8, 1)].reduce(M.mul)); gl.disable(gl.DEPTH_TEST); gl.depthMask(false); gl.disable(gl.BLEND);
    one({ mesh: glowQ, mode: 7 }); gl.uniformMatrix4fv(U.uMV, false, mv); }
  gl.enable(gl.DEPTH_TEST); gl.depthMask(true); gl.disable(gl.BLEND);
  items.forEach((it) => { if (it.mode !== 6 && !(it.plug && (set || fx.plug <= 0))) one(it); });
  gl.enable(gl.BLEND); gl.blendFunc(gl.ONE, gl.ONE_MINUS_SRC_ALPHA); gl.depthMask(false);
  one(shadow); items.forEach((it) => { if (it.mode === 6) one(it); });
}
return { gl, items, L, KH, H, MAT, KEY, RAD, SC, SX, tScreens, upScreen, shown, apply, boot, settle, draw, fx, BTN_N, KNOB_N, potAngle };
}

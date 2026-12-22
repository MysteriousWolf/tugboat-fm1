// SPDX-License-Identifier: GPL-3.0-only
// Runs the firmware (fm1.wasm, web/play/play.c) for the editor's demo: takes the controls and SysEx, gives the screen,
// the lights, SysEx and the sound. The audio thread asks for sound over its own port, a UI pass (22 blocks) at a time;
// while it does not (no click yet, so no sound allowed), a timer keeps the FM-1 going.
let x = null, audio = null, asked = 0, id = 0, lastLights = "", lastScreen = null;
const todo = [];                                   // button and key changes, one a pass: a short tap is not lost
const mem = () => x.memory.buffer;

function pass(wantSound) {
  const t = todo.shift();
  if (t) x[t[0]](t[1]);
  x.play_frame();
  if (wantSound) {
    const n = x.play_pcm_frames(), p = new Int16Array(mem(), x.play_pcm(), n * 2), f = new Float32Array(n * 2);
    for (let i = 0; i < f.length; i++) f[i] = p[i] / 32768;
    audio.postMessage(f, [f.buffer]);
  }
  sysex();
  show();
}
function sysex() {
  const n = x.play_tx_take(), b = new Uint8Array(mem(), x.play_tx(), n);
  for (let i = 0, a = 0; i < n; i++) if (b[i] === 0xF7) { postMessage({ sysex: b.slice(a, i + 1) }); a = i + 1; }
}
function show() {
  const s = new Uint32Array(mem(), x.play_screen(), 28800), [lo, hi] = new Uint32Array(mem(), x.play_lights(), 2);
  let same = !!lastScreen;
  for (let i = 0; same && i < 28800; i++) same = s[i] === lastScreen[i];
  const l = lo + " " + hi;
  if (same && l === lastLights) return;
  lastLights = l;
  let px;
  if (!same) { lastScreen = s.slice(); px = s.slice(); id++; }
  postMessage({ lo, hi, id, screen: px }, px ? [px.buffer] : []);
}
onmessage = async ({ data: m }) => {
  if (m.wasm) {
    const mod = await WebAssembly.compile(m.wasm), env = {};
    for (const i of WebAssembly.Module.imports(mod)) env[i.name] = Math[i.name];
    x = (await WebAssembly.instantiate(mod, { env })).exports;
    x.play_init();
    setInterval(() => { if (performance.now() - asked > 150) pass(false); }, 16);
    postMessage({ ready: true });
  } else if (m.audio) {
    audio = m.audio;
    audio.onmessage = () => { asked = performance.now(); if (x) pass(true); };
  } else if (!x) return;
  else if (m.buttons !== undefined) todo.push(["play_buttons", m.buttons]);
  else if (m.keys !== undefined) todo.push(["play_keys", m.keys]);
  else if (m.turn) x.play_turn(...m.turn);
  else if (m.sysex) { new Uint8Array(mem()).set(m.sysex, x.play_rx()); x.play_sysex(m.sysex.length); sysex(); }
};

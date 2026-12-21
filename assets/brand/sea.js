/* The logo's sea, live: a wavetable that scrolls and goes once through sine, triangle, saw and square, back to the
   sine, with the boat riding on it (the FM-1's boot screen does the same: firmware/src/splash.c). It plays when the
   page opens and when the logo is pointed at. SEA.wave(a, pos): the wave at phase a (turns), pos 0..1 in the table. */
const SEA = (() => {
  const T = 2800, X0 = 17, X1 = 223, Y = 190, AMP = 9, WAVES = 3, RUNS = 3;
  const F = [[1], [.81, 0, -.09, 0, .032, 0, -.017], [.624, .293, .176, .112, .072, .044, .024, .01], [1.248, 0, .351, 0, .143, 0, .048]];
  const wave = (a, pos) => {
    const p = (pos % 1) * 4, i = Math.floor(p), k = p - i, e = k * k * (3 - 2 * k), A = F[i & 3], B = F[(i + 1) & 3];
    let s = 0; for (let h = 0; h < 8; h++) s += ((A[h] || 0) * (1 - e) + (B[h] || 0) * e) * Math.sin(2 * Math.PI * (h + 1) * a);
    return s;
  };
  const line = (t) => { let d = ""; for (let x = X0; x <= X1; x += 1) d += `${d ? "L" : "M"}${x} ${(Y - AMP * wave((x - X0) / (X1 - X0) * WAVES + t * RUNS, t)).toFixed(2)}`; return d; };
  /* the boat's place at t: heave (units) and pitch (degrees) */
  const ride = (t, loop) => { const a = 2 * Math.PI * (WAVES / 2 + t * RUNS), f = loop ? 1 : Math.min(1, t * 8, (1 - t) * 8); return [-4 * f * Math.sin(a), -2.6 * f * Math.cos(a)]; };
  const still = matchMedia("(prefers-reduced-motion: reduce)");
  function play(svg) {
    const sea = svg.querySelector(".sea"), gap = svg.querySelector(".gap"), boat = svg.querySelector(".boat");
    if (!sea || svg.dataset.sea || still.matches) return;
    svg.dataset.sea = "1"; const keep = [sea.getAttribute("d"), gap.getAttribute("d")], t0 = performance.now();
    sea.setAttribute("style", "fill:none;stroke:#287CFF;stroke-width:11;stroke-linecap:round;stroke-linejoin:round");
    gap.setAttribute("style", "stroke:var(--bg);fill:var(--bg);stroke-width:26;stroke-linejoin:round");
    (function step() {
      const t = (performance.now() - t0) / T;
      if (t >= 1) { sea.setAttribute("d", keep[0]); gap.setAttribute("d", keep[1]); for (const e of [sea, gap, boat]) { e.removeAttribute("style"); e.removeAttribute("transform"); } delete svg.dataset.sea; return; }
      const d = line(t), [dy, r] = ride(t);
      sea.setAttribute("d", d); gap.setAttribute("d", `${d} V214 H${X0} Z`); boat.setAttribute("transform", `translate(0 ${dy.toFixed(2)}) rotate(${r.toFixed(2)} 120 176)`);
      requestAnimationFrame(step);
    })();
  }
  for (const svg of document.querySelectorAll("svg")) if (!svg.parentElement.closest("svg") && svg.querySelector(".sea")) {
    play(svg); (svg.closest("a") || svg).addEventListener("pointerenter", () => play(svg));
  }
  return { T, X0, X1, Y, line, ride, play, still };
})();

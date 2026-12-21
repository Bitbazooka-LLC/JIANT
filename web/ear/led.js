/* SPDX-License-Identifier: GPL-3.0-only
 * Copyright (C) 2026 Juan Ignacio Antonucci (Juan Jiant)
 * (JIANT EAR beta91) LED: the page drawn as the receiver's dot panel (the owner: "actualiza la pagina con esta estetica").
 * The device's own 5 x 7 face (firmware/src/gfx.c LED_F) and its four lights: an unlit dot #151515, then #4a4a4a, #8c8c8c,
 * #fff. Every canvas is a grid of round dots that never touch; nothing is drawn between them. Motion: a hit shifts a band
 * of dots sideways ~90 ms, at most 3 a second; no flashes, no negatives (people with epilepsy). prefers-reduced-motion:
 * one still frame. Usage:
 *   <canvas data-led="text" data-text="EAR" data-size="4">        a word in the device's face, size = dots per font dot
 *   <canvas data-led="hero|dial|dome|wave|slots">                  the animated panels below
 * and LED.start(). No libraries, no image files. */
(function () {
  "use strict";
  const F = [[0,0,0,0,0],[0,0,95,0,0],[0,3,0,3,0],[20,127,20,127,20],[32,46,107,58,2],[99,19,8,100,99],[118,73,21,98,16],
    [0,0,3,0,0],[0,28,34,65,0],[0,65,34,28,0],[42,28,62,28,42],[8,8,62,8,8],[0,64,48,0,0],[0,8,8,8,0],[0,96,96,0,0],
    [96,16,8,4,3],[62,81,73,69,62],[0,66,127,64,0],[66,97,81,73,70],[65,73,73,73,54],[24,20,18,127,16],[39,69,69,69,57],
    [62,73,73,73,48],[1,113,9,5,3],[54,73,73,73,54],[6,73,73,73,62],[0,54,54,0,0],[0,70,54,16,0],[8,20,34,65,0],
    [20,20,20,20,20],[0,65,34,20,8],[2,1,1,89,6],[86,73,117,29,46],[126,9,9,9,126],[127,73,73,73,54],[62,65,65,65,34],
    [127,65,65,65,62],[127,73,73,73,65],[127,9,9,9,1],[62,65,73,73,122],[127,8,8,8,127],[0,65,127,65,0],[48,64,65,63,1],
    [127,8,20,34,65],[127,64,64,64,64],[127,2,12,2,127],[127,4,8,16,127],[62,65,65,65,62],[127,9,9,9,6],[62,65,81,33,94],
    [127,9,25,41,70],[70,73,73,73,49],[1,1,127,1,1],[63,64,64,64,63],[31,32,64,32,31],[63,64,56,64,63],[99,20,8,20,99],
    [3,4,120,4,3],[97,81,73,69,67],[0,127,65,65,0],[65,2,4,8,16],[0,65,65,127,0],[4,2,1,2,4],[64,64,64,64,64]];
  const INK = ["#151515", "#4a4a4a", "#8c8c8c", "#ffffff"];
  const RM = matchMedia("(prefers-reduced-motion: reduce)");
  const clamp = (x, a, b) => (x < a ? a : x > b ? b : x);
  function rng(seed) { let s = (seed * 2654435761) >>> 0 || 1;
    return () => { s ^= s << 13; s >>>= 0; s ^= s >>> 17; s ^= s << 5; s >>>= 0; return s / 4294967296; }; }

  /* a field of dots, each 0..3; drawn as round LEDs on a pitch of P css px */
  function Panel(cv, pitch) {
    this.cv = cv; this.g = cv.getContext("2d"); this.P = pitch; this.resize();
  }
  Panel.prototype.resize = function () {
    const r = this.cv.getBoundingClientRect(), dpr = Math.min(2, devicePixelRatio || 1);
    this.W = Math.max(1, Math.floor(r.width / this.P)); this.H = Math.max(1, Math.floor(r.height / this.P));
    this.cv.width = Math.round(this.W * this.P * dpr); this.cv.height = Math.round(this.H * this.P * dpr);
    this.dpr = dpr; this.d = new Uint8Array(this.W * this.H); this.prev = null;
  };
  Panel.prototype.clear = function () { this.d.fill(0); };
  Panel.prototype.set = function (x, y, v) {
    x |= 0; y |= 0; if (x < 0 || y < 0 || x >= this.W || y >= this.H) return;
    const k = y * this.W + x; if (v > this.d[k]) this.d[k] = v;
  };
  Panel.prototype.text = function (x, y, s, v, S) {
    S = S || 1; s = String(s).toUpperCase();
    for (let n = 0; n < s.length; n++) {
      const c = s.charCodeAt(n), gl = F[c >= 32 && c < 96 ? c - 32 : 0];
      for (let col = 0; col < 5; col++) for (let row = 0; row < 7; row++)
        if (gl[col] >> row & 1) for (let j = 0; j < S; j++) for (let i = 0; i < S; i++) this.set(x + (n * 6 + col) * S + i, y + row * S + j, v);
    }
    return x + s.length * 6 * S - S;
  };
  Panel.tw = (s, S) => (String(s).length * 6 - 1) * (S || 1);
  Panel.prototype.draw = function (shift) {      /* shift: {y0, y1, dx} a band pushed sideways (the hit) */
    const g = this.g, P = this.P * this.dpr, R = P * .36, W = this.W, H = this.H, d = this.d;
    g.fillStyle = "#000"; g.fillRect(0, 0, this.cv.width, this.cv.height);
    for (let lv = 0; lv < 4; lv++) {
      g.fillStyle = INK[lv]; g.beginPath();
      for (let y = 0; y < H; y++) {
        const dx = shift && y >= shift.y0 && y < shift.y1 ? shift.dx : 0;
        for (let x = 0; x < W; x++) {
          const sx = x - dx, v = sx >= 0 && sx < W ? d[y * W + sx] : 0;
          if (v !== lv) continue;
          const cx = (x + .5) * P, cy = (y + .5) * P;
          g.moveTo(cx + R, cy); g.arc(cx, cy, R, 0, 6.2832);
        }
      }
      g.fill();
    }
  };

  /* the hit: a band of rows shifted 1..4 dots for ~90 ms, never more than 3 a second */
  function Hits() { this.last = -1e9; this.until = 0; this.band = null; }
  Hits.prototype.tick = function (now, H, chance, r) {
    if (now < this.until) return this.band;
    this.band = null;
    if (now - this.last > 340 && r() < chance) {
      const y0 = Math.floor(r() * H), h = 1 + Math.floor(r() * Math.max(2, H / 6));
      this.band = { y0, y1: y0 + h, dx: (r() < .5 ? -1 : 1) * (1 + Math.floor(r() * 4)) };
      this.last = now; this.until = now + 90;
    }
    return this.band;
  };

  /* the scenes */
  const scenes = {
    text(p, t, cv) {                              /* a still word, centred or left */
      const S = +cv.dataset.size || 2, s = cv.dataset.text || "", al = cv.dataset.align || "left";
      const w = Panel.tw(s, S), x = al === "center" ? Math.floor((p.W - w) / 2) : 0;
      p.text(x, Math.max(0, Math.floor((p.H - 7 * S) / 2)), s, +cv.dataset.v || 3, S);
      return false;                               /* (no motion) */
    },
    hero(p, t) {                                  /* EAR, a receiver: the dome rising over the horizon, the signal's rings */
      const W = p.W, H = p.H, narrow = W < 110, base = Math.floor(H * .72);
      const S = narrow ? clamp(Math.floor(base * .42 / 7), 1, 4) : W < 150 ? 4 : Math.min(6, Math.max(2, Math.floor(base * .8 / 7)));
      const word = "EAR", ww = Panel.tw(word, S);
      const cx = narrow ? Math.floor(W * .5) : Math.floor((ww + 8 + W) / 2),
            R0 = narrow ? Math.max(3, Math.min(W * .3, base - 7 * S - 5)) : Math.min((W - ww - 12) / 2 / 1.15 * .8, H * .6);
      const breathe = .5 + .5 * Math.sin(t / 1300), r = rng(Math.floor(t / 110));
      for (let x = 0; x < W; x++) {               /* the horizon: a dotted line, the noise on it */
        p.set(x, base, x % 2 ? 1 : 2);
        if (r() < .05) p.set(x, base - 1 - Math.floor(r() * 3), 1);
      }
      const R = R0 * (.82 + .18 * breathe);
      for (let a = 0; a <= 180; a += 1.2) {       /* the dome */
        const q = a * Math.PI / 180, x = cx + Math.cos(q) * R * 1.15, y = base - Math.sin(q) * R;
        p.set(x, y, 3);
      }
      for (let k = 0; k < 4; k++) {               /* the rings going out, dimmer the further */
        const ph = ((t / 2600 + k / 4) % 1), rr = R * (1.1 + ph * 1.4), v = ph < .35 ? 2 : 1;
        for (let a = 8; a <= 172; a += 2.4) {
          if (Math.sin(a * .7 + k * 3 + t / 900) < -.4) continue;     /* broken: a signal, not a drawing */
          const q = a * Math.PI / 180; p.set(cx + Math.cos(q) * rr * 1.15, base - Math.sin(q) * rr, v);
        }
      }
      const sweep = (t / 2400) % 1 * Math.PI;      /* the scan inside the dome */
      for (let i = 2; i < R; i += 1) p.set(cx + Math.cos(sweep) * i * 1.15, base - Math.sin(sweep) * i, i > R - 4 ? 3 : 1);
      for (let x = 0; x < W; x++) {               /* under the horizon: the signal's wave */
        const y = base + 3 + Math.round((H - base - 6) * (.5 + .45 * Math.sin(x * .19 + t / 240) * Math.sin(x * .031 - t / 1900)));
        p.set(x, y, x % 3 === 0 ? 2 : 1);
      }
      const wx = narrow ? Math.floor((W - ww) / 2) : 0;
      p.text(wx, narrow ? 2 : Math.max(2, base - 7 * S - 4), word, 3, S);
      return true;
    },
    dial(p, t, cv, st) {                          /* RADIO: the band, a fixed needle, the frequency */
      const W = p.W, H = p.H, mid = Math.floor(W / 2);
      if (!st.pos) { st.pos = 500; st.to = 500; st.hold = 0; st.t = t; }
      const dt = Math.min(100, t - st.t); st.t = t;
      if (Math.abs(st.to - st.pos) < .5) { st.pos = st.to; st.hold += dt;
        if (st.hold > 3600) { st.hold = 0; let n; do n = 8 + Math.floor(Math.random() * 84); while (Math.abs(n * 10 - st.pos) < 40 || Math.abs(n * 10 - st.pos) > 160); st.to = n * 10; } }
      else st.pos += Math.sign(st.to - st.pos) * Math.min(Math.abs(st.to - st.pos), dt * .06);
      const n = Math.round(st.pos / 10), tuned = Math.abs(st.pos - n * 10) < 1;
      const fq = tuned ? (87.5 + n * .2).toFixed(2) : "- - -", S = W < 70 ? 1 : 2;
      p.text(2, 1, fq, 3, S); p.text(Panel.tw(fq, S) + 4, 1 + 7 * S - 7, "MHZ", 2, 1);
      p.text(2, 3 + 7 * S + 2, tuned ? (cv.dataset.styles || "").split(",")[n % 6] || "" : "STATIC", tuned ? 2 : 1, 1);
      const bt = H - 10, px = 4;                   /* the band: a tick a station, every 5 a long one, the needle */
      for (let x = 0; x < W; x++) {
        const s = (st.pos / 10) + (x - mid) / px;
        if (s < 0 || s > 99) continue;
        if (Math.abs(s - Math.round(s)) < .5 / px) { const long = Math.round(s) % 5 === 0; for (let y = 0; y < (long ? 5 : 2); y++) p.set(x, bt + 8 - y, long ? 2 : 1); }
      }
      for (let y = bt - 1; y < H; y++) p.set(mid, y, 3);
      if (!tuned) { const r = rng(Math.floor(t / 70)); for (let k = 0; k < W * H * .03; k++) p.set(r() * W, r() * (bt - 1), 1); }
      const lv = tuned ? 10 : 3;                    /* SIGNAL: ten dots */
      for (let k = 0; k < 10; k++) p.set(W - 22 + k * 2, 3, k < lv ? 3 : 0);
      return true;
    },
    wave(p, t, cv) {                              /* a caught sample: its wave, the read head going through */
      const W = p.W, H = p.H, mid = H / 2, r = rng(+cv.dataset.seed || 5), env = [];
      let a = 0; for (let x = 0; x < W; x++) { if (x % 24 === 0) a = .4 + r() * .6; env[x] = a * Math.exp(-(x % 24) / 9); }
      const head = Math.floor((t / 28) % W);
      for (let x = 0; x < W; x++) {
        const h = Math.max(1, Math.round(env[x] * (H / 2 - 1) * (.7 + .3 * Math.sin(x * 1.7))));
        for (let y = -h; y <= h; y++) p.set(x, mid + y, x < head ? 2 : 1);
      }
      for (let y = 0; y < H; y++) p.set(head, y, 3);
      return true;
    },
    slots(p, t, cv) {                             /* the 16 slots: four rows of four, the playing one lit */
      const names = (cv.dataset.names || "").split(","), W = p.W, cw = Math.floor(W / 4), rh = Math.floor(p.H / 4), on = Math.floor(t / 420) % 16;
      for (let k = 0; k < 16; k++) {
        const x = (k % 4) * cw + 1, y = Math.floor(k / 4) * rh + 1, v = k === on ? 3 : k < 8 ? 2 : 1;
        const s = (names[k] || "").slice(0, Math.max(1, Math.floor((cw - 1) / 6)));
        p.text(x, y, s, v, 1);
        if (k === on) for (let i = 0; i < cw - 2; i++) p.set(x + i, y + 8, 3);
      }
      return true;
    },
  };

  const all = [];
  function mount(cv) {
    const kind = cv.dataset.led;
    let pitch = +cv.dataset.pitch || (kind === "text" ? +cv.dataset.dot || 4 : innerWidth < 640 ? 5 : 6);
    if (kind === "text") {                      /* (as wide and tall as the word, in whole dots) */
      const S = +cv.dataset.size || 1, s = cv.dataset.text || "", room = cv.parentElement.clientWidth;
      if (room > 0) pitch = Math.max(2, Math.min(pitch, Math.floor(room / Panel.tw(s, S))));
      cv.style.width = Panel.tw(s, S) * pitch + "px"; cv.style.height = 7 * S * pitch + "px"; cv.style.flex = "none";
    }
    const p = new Panel(cv, pitch), st = {}, hits = new Hits(), r = rng(+cv.dataset.seed || 7);
    const item = { cv, p, st, kind, moving: true, vis: true, frame(now) {
      p.clear(); item.moving = scenes[kind](p, now, cv, st) && !RM.matches;
      p.draw(item.moving ? hits.tick(now, p.H, +cv.dataset.glitch || .02, r) : null);
    } };
    if ("IntersectionObserver" in window) new IntersectionObserver((es) => { item.vis = es[0].isIntersecting; }).observe(cv);
    all.push(item); item.frame(RM.matches ? 4000 : performance.now());
  }
  let last = 0;
  function loop(now) {
    if (now - last > 45) { last = now; for (const it of all) if (it.moving && it.vis && !document.hidden) it.frame(now); }
    requestAnimationFrame(loop);
  }
  function start() {
    document.querySelectorAll("canvas[data-led]").forEach(mount);
    addEventListener("resize", () => { for (const it of all) { it.p.resize(); it.frame(performance.now()); } });
    if (!RM.matches) requestAnimationFrame(loop);
  }
  window.LED = { start, Panel, F, INK };
})();

/* SPDX-License-Identifier: GPL-3.0-only
 * Copyright (C) 2026 Juan Ignacio Antonucci (Juan Jiant) */
/* PRESET LAB (the owner: "un editor bastante completo de presets con una ui fácil de usar ... exportar todos los presets
 * directamente en el fm1, el emulador o un paquete ... escucharlos mientras se hace el sound design"): a track's sound
 * edited live on the FM-1 or the emulator (editor protocol: TRACK 27, DESC 5, TRACK_DUMP 29, TRACK_PARAM 31, PRESET 8,
 * NAMES 10, FM6 68/69), heard from an on-screen keyboard or a looping phrase, kept in a bank of 32 (this browser), sent
 * to the device's USER slots (UP_PUT 18 / UP_GET 17 / UP_LIST 16) or downloaded as a .jbank file: the source of the
 * factory presets too (the owner sends the files; tools turn them into the firmware's tables).
 * studio.js gives it its context (ctx): the link to the target, the protocol's parsers, the words' language, notes. */
const W = {
  es: {
    title: "PRESET LAB", lead: "Diseñá sonidos escuchándolos: elegí la pista, el motor y un preset de partida, mové los parámetros y tocá el teclado o dejá sonar una frase. Guardalos en el banco y mandalos al aparato o descargalos.",
    noDev: "Conectá el FM-1 o prendé el emulador (arriba, Destino).", read: "Leer el aparato", reading: "Leyendo…", fail: "No respondió: probá de nuevo.",
    track: "Pista", engine: "Motor", preset: "Preset de partida", load: "Cargar", sound: "Sonido", common: "Común",
    keys: "Escuchar", phrase: "Frase", stop: "Parar", hold: "Sostener", oct: "Octava", noEmuNote: "Este emulador todavía no recibe notas de Studio: tocá en el emulador o usá la frase del secuenciador.",
    undo: "Deshacer", ab: "A/B", abA: "A (original)", abB: "B (tuyo)", reset: "Volver al original", rand: "Azar suave",
    bank: "Banco (32)", name: "Nombre", save: "Guardar en el banco", saved: "Guardado en %s.", audition: "Probar", del: "Borrar", empty: "vacío",
    toDev: "Mandar el banco a los USER", fromDev: "Traer los USER del aparato", toDevAsk: "Se escriben los USER del aparato con los sonidos del banco (los vacíos no se tocan). ¿Seguir?",
    sent: "Banco mandado: %n USER escritos.", got: "Traídos %n USER al banco.", exp: "Descargar .jbank", imp: "Importar .jbank", impd: "Importados %n sonidos.", badFile: "Ese archivo no es un banco de JIANT.",
    changed: "cambiado", fx: "FX de pista", env: "Envolvente", envd: "Destinos de la envolvente", lfo: "LFO", filter: "Filtro", voice: "Voces", mod: "Matriz MOD", sends: "Envíos", arp: "ARP", lanes: "Sonidos del kit",
    fm6: "patch FM6 incluido", other: "otro firmware",
  },
  en: {
    title: "PRESET LAB", lead: "Design sounds while you hear them: pick the track, the engine and a starting preset, move the parameters and play the keyboard or let a phrase loop. Keep them in the bank and send them to the device or download them.",
    noDev: "Connect the FM-1 or switch the emulator on (Target, above).", read: "Read the device", reading: "Reading…", fail: "No answer: try again.",
    track: "Track", engine: "Engine", preset: "Starting preset", load: "Load", sound: "Sound", common: "Common",
    keys: "Listen", phrase: "Phrase", stop: "Stop", hold: "Hold", oct: "Octave", noEmuNote: "This emulator does not take notes from Studio yet: play the emulator or use the sequencer's phrase.",
    undo: "Undo", ab: "A/B", abA: "A (original)", abB: "B (yours)", reset: "Back to the original", rand: "Gentle random",
    bank: "Bank (32)", name: "Name", save: "Save to the bank", saved: "Saved in %s.", audition: "Try", del: "Delete", empty: "empty",
    toDev: "Send the bank to the USER slots", fromDev: "Bring the device's USER slots", toDevAsk: "The device's USER slots are written with the bank's sounds (empty ones are left alone). Go on?",
    sent: "Bank sent: %n USER slots written.", got: "Brought %n USER slots into the bank.", exp: "Download .jbank", imp: "Import .jbank", impd: "Imported %n sounds.", badFile: "That file is not a JIANT bank.",
    changed: "changed", fx: "Track FX", env: "Envelope", envd: "Envelope destinations", lfo: "LFO", filter: "Filter", voice: "Voices", mod: "MOD matrix", sends: "Sends", arp: "ARP", lanes: "Kit sounds",
    fm6: "FM6 patch included", other: "other firmware",
  },
};
/* JIANT FM's common parameters as its pages group them (params.c TP[]: the ids, checked against DESC's labels before
 * they are used; another firmware or order: one COMMON group) */
const FM_GROUPS = [["filter", [112, 113, 114]], ["env", [1, 2, 3, 4]], ["envd", [5, 6, 7, 8]], ["lfo", [9, 10, 11, 12, 13, 14, 15, 16]],
  ["voice", [37, 38, 41, 42, 43, 44]], ["mod", [49, 50, 51, 52, 53, 54, 55, 56, 57, 58, 59, 60]], ["sends", [33, 34, 35, 36]], ["fx", [45, 46, 47, 48]],
  ["arp", [17, 18, 19, 20, 21, 22, 23, 24]], ["lanes", [83, 84, 85, 86, 87, 88, 89, 90]]];
const FM_CHECK = { 1: "ATK", 9: "RATE", 37: "POLY", 49: "SRC1", 112: "TYPE" };
const KEEP_OUT = new Set([0, 39, 40]);     // LEVEL PAN MUTE: the track's own, a preset keeps them (protocol "v3: tracks")
const PHRASES = {
  bass: [[0, 36, 2], [2, 36, 1], [3, 48, 1], [4, 43, 2], [6, 46, 1], [7, 36, 1]],
  chords: [[0, 48, 6], [0, 52, 6], [0, 55, 6], [8, 45, 6], [8, 48, 6], [8, 52, 6]],
  lead: [[0, 60, 2], [2, 63, 2], [4, 67, 1], [5, 65, 1], [6, 63, 2], [8, 62, 4], [12, 58, 2], [14, 60, 2]],
  drums: [[0, 36, 1], [2, 42, 1], [4, 38, 1], [6, 42, 1], [8, 36, 1], [10, 36, 1], [12, 38, 1], [14, 46, 1]],
};
const enc14 = (v) => [(v + 8192) & 127, (v + 8192) >> 7];
const nameBytes = (s) => [...String(s).toUpperCase().replace(/[^ -~]/g, "").slice(0, 12)].map((c) => c.charCodeAt(0));

export class PresetLab {
  constructor(ctx) {
    this.ctx = ctx;
    this.s = { info: null, tracks: [], trk: 0, desc: {}, vals: null, base: null, undo: [], names: {}, eng: null, phrase: "", oct: 0, msg: "", busy: false };
    this.bank = this.loadBank();
    this.sel = 0;
    this.timer = 0;
  }
  w(k) { return (W[this.ctx.lang()] || W.es)[k] || k; }
  say(m) { this.s.msg = m; if (this.msgEl) this.msgEl.textContent = m; }
  get key() { return "jiant-lab-bank-" + this.ctx.fw(); }
  loadBank() { try { const b = JSON.parse(localStorage.getItem("jiant-lab-bank-" + this.ctx.fw()) || "null"); if (Array.isArray(b) && b.length === 32) return b; } catch (_) {} return Array(32).fill(null); }
  saveBank() { try { localStorage.setItem(this.key, JSON.stringify(this.bank)); } catch (_) {} }
  L() { return this.ctx.link(); }
  async req(cmd, args, t = 900, m = null) { const L = this.L(); if (!L) throw new Error("nolink"); return L.link.request(cmd, args, t, m); }

  /* ------------------------------------------------------------------------------------------- reading the target */
  async readAll() {
    const { parseInfo } = this.ctx;
    const a = await this.req(1, [], 1200);
    this.s.info = parseInfo(a);
    await this.readTracks();
    this.s.trk = this.s.sel;
    await this.readTrack();
  }
  async readTracks() {
    const T = await this.req(27, []);
    this.s.sel = T[0];
    this.s.tracks = Array.from({ length: T[1] }, (_, k) => ({ engine: T[2 + k * 6], preset: T[3 + k * 6] }));
  }
  async descs(ids) {
    const { parseDesc } = this.ctx, out = {};
    for (const id of ids) { try { out[id] = parseDesc(await this.req(5, [0, id], 800)); } catch (_) {} }
    return out;
  }
  async readTrack() {
    const I = this.s.info, k = this.s.trk, { v14 } = this.ctx;
    this.s.busy = true; this.say(this.w("reading"));
    try {
      if (!this.s.desc.common) this.s.desc.common = await this.descs(Array.from({ length: I.pe0 }, (_, i) => i));
      await this.req(27, [k]);
      const D = await this.req(29, [k]);
      const engine = D[1], vals = [];
      for (let id = 0; id < I.pcount; id++) vals[id] = v14(D, 3 + id * 2);
      const ek = "e" + engine;
      if (!this.s.desc[ek]) this.s.desc[ek] = await this.descs(Array.from({ length: I.pcount - I.pe0 }, (_, i) => I.pe0 + i));
      if (!this.s.names[engine]) this.s.names[engine] = await this.presetNames(engine);
      this.s.eng = engine; this.s.vals = vals; this.s.base = vals.slice(); this.s.undo = []; this.s.ab = "B";
      this.s.tracks[k] = { engine, preset: D[2] };
      this.say("");
    } finally { try { await this.req(27, [this.s.sel]); } catch (_) {} this.s.busy = false; }
  }
  async presetNames(engine) {
    try {
      const a = await this.req(10, [engine], 1200, (r) => r[0] === engine), n = a[1], { readStr } = this.ctx, out = [];
      let i = 2; for (let k = 0; k < n; k++) { let s; [s, i] = readStr(a, i); out.push(s); }
      return out;
    } catch (_) { return []; }
  }
  /* the track's parameter id, written at once (TRACK_PARAM: any track, no selection) */
  setParam(id, v, rec = true) {
    const old = this.s.vals[id];
    if (rec && old !== v) { this.s.undo.push([id, old]); if (this.s.undo.length > 200) this.s.undo.shift(); }
    this.s.vals[id] = v;
    return this.req(31, [this.s.trk, id, ...enc14(v)], 800).catch(() => this.say(this.w("fail")));
  }
  async sendVals(vals, from = null) {                 // every value that differs (from: the values the track has)
    for (let id = 0; id < vals.length; id++) {
      if (KEEP_OUT.has(id) || vals[id] == null) continue;
      if (from && from[id] === vals[id]) continue;
      this.s.vals[id] = vals[id];
      await this.req(31, [this.s.trk, id, ...enc14(vals[id])], 800).catch(() => {});
    }
  }
  async loadPreset(engine, preset) {
    await this.req(27, [this.s.trk]);
    try { await this.req(8, [engine & 127, preset & 127], 1200); } finally { try { await this.req(27, [this.s.sel]); } catch (_) {} }
    await this.readTrack();
  }
  isFm6(engine) { return /FM6/i.test((this.s.info && this.s.info.engines[engine]) || ""); }
  async fm6Get(target, index) {
    try { const a = await this.req(68, [target, index], 1200, (r) => r[0] === target && r[1] === index); return a[2] === 0 ? Array.from(a.slice(3, 131)) : null; } catch (_) { return null; }
  }
  async fm6Put(target, index, bytes) { try { await this.req(69, [target, index, ...bytes], 1500, (r) => r[0] === target && r[1] === index); } catch (_) {} }

  /* ----------------------------------------------------------------------------------------------------- the bank */
  async capture(slot, name) {
    const I = this.s.info, e = this.s.eng;
    const p = { name: (name || (I.engines[e] + " " + (slot + 1))).toUpperCase().slice(0, 12), engine: e, engineName: I.engines[e], vals: this.s.vals.slice() };
    if (this.isFm6(e)) p.fm6 = await this.fm6Get(0, this.s.trk);
    this.bank[slot] = p; this.saveBank();
  }
  async audition(p) {                                 // a bank sound on the track: its engine, then its values (and patch)
    const I = this.s.info;
    const e = I.engines.indexOf(p.engineName) >= 0 ? I.engines.indexOf(p.engineName) : p.engine;
    if (e !== this.s.eng) await this.loadPreset(e, 0);
    await this.sendVals(this.mapVals(p), this.s.vals.slice());
    if (p.fm6 && this.isFm6(e)) await this.fm6Put(0, this.s.trk, p.fm6);
    this.s.base = this.s.vals.slice(); this.s.undo = [];
  }
  mapVals(p) {                                        // another P_COUNT (an older bank): its common ones by id, its engine's from P_E0
    const I = this.s.info, v = p.vals || [];
    if (!p.pcount || p.pcount === I.pcount) return v.slice(0, I.pcount);
    const out = this.s.vals.slice(), pe0 = p.pe0 || 0;
    for (let i = 0; i < Math.min(pe0, I.pe0); i++) out[i] = v[i];
    for (let i = 0; i < I.pcount - I.pe0 && pe0 + i < v.length; i++) out[I.pe0 + i] = v[pe0 + i];
    return out;
  }
  async toDevice() {
    const I = this.s.info; let n = 0;
    for (let k = 0; k < 32; k++) {
      const p = this.bank[k]; if (!p) continue;
      const e = I.engines.indexOf(p.engineName) >= 0 ? I.engines.indexOf(p.engineName) : p.engine, vals = this.mapVals(p);
      const args = [k, e, ...nameBytes(p.name), 0, ...vals.flatMap((x) => enc14(x | 0)), ...Array(32).fill(0)];
      const a = await this.req(18, args, 2500, (r) => r[0] === k);
      if (a[1] !== 0) throw new Error("rc" + a[1]);
      if (p.fm6 && this.isFm6(e)) await this.fm6Put(3, k, p.fm6);
      n++; this.say(this.w("sent").replace("%n", n));
    }
    return n;
  }
  async fromDevice() {
    const I = this.s.info, { v14, readStr } = this.ctx; let n = 0;
    for (let start = 0; start < 32; start += 16) {
      const a = await this.req(16, [start, 16], 1500, (r) => r[0] === start);
      let i = 3; const used = [];
      for (let k = 0; k < a[1]; k++) { const u = a[i], e = a[i + 1]; let s; [s, i] = readStr(a, i + 2); if (u) used.push(start + k); }
      for (const k of used) {
        const g = await this.req(17, [k], 1500, (r) => r[0] === k);
        if (!g[1]) continue;
        const e = g[2]; let [name, j] = readStr(g, 3); const vals = [];
        for (let id = 0; id < I.pcount; id++) vals[id] = v14(g, j + id * 2);
        const p = { name, engine: e, engineName: I.engines[e], vals };
        if (this.isFm6(e)) p.fm6 = await this.fm6Get(3, k);
        this.bank[k] = p; n++;
      }
    }
    this.saveBank();
    return n;
  }
  exportFile() {
    const I = this.s.info || {};
    const o = { format: "jiant-bank", v: 1, fw: this.ctx.fw(), firmware: I.version || "", pcount: I.pcount, pe0: I.pe0, saved: new Date().toISOString(),
      presets: this.bank.map((p, k) => p && { slot: k + 1, ...p, pcount: p.pcount || I.pcount, pe0: p.pe0 || I.pe0,
        named: p.vals && I.pcount ? Object.fromEntries(p.vals.map((v, id) => [this.label(id, p.engine) + "#" + id, v])) : undefined }) };
    const blob = new Blob([JSON.stringify(o, null, 1)], { type: "application/json" }), a = document.createElement("a");
    a.href = URL.createObjectURL(blob); a.download = `${this.ctx.fw()}-bank-${new Date().toISOString().slice(0, 10)}.jbank`;
    document.body.append(a); a.click(); a.remove(); setTimeout(() => URL.revokeObjectURL(a.href), 5000);
  }
  async importFile(file) {
    const o = JSON.parse(await file.text());
    if (!o || o.format !== "jiant-bank" || !Array.isArray(o.presets)) throw new Error("bad");
    let n = 0;
    o.presets.forEach((p, k) => { if (p && k < 32) { this.bank[k] = { name: String(p.name || "").slice(0, 12), engine: p.engine | 0, engineName: p.engineName, vals: (p.vals || []).map((x) => x | 0),
      pcount: p.pcount || o.pcount, pe0: p.pe0 || o.pe0, fm6: Array.isArray(p.fm6) && p.fm6.length === 128 ? p.fm6.map((x) => x & 127) : undefined }; n++; } });
    this.saveBank();
    return { n, other: o.fw && o.fw !== this.ctx.fw() };
  }
  label(id, engine) {
    const d = (id < this.s.info.pe0 ? this.s.desc.common : this.s.desc["e" + engine]) || {};
    return (d[id] && d[id].label) || "P" + id;
  }

  /* --------------------------------------------------------------------------------------------------- the sound */
  note(n, on) { return this.ctx.note(this.s.trk, n, on ? 100 : 0, on); }
  phrase(kind) {
    clearInterval(this.timer); this.timer = 0;
    if (this.s.held) { this.s.held.forEach((n) => this.note(n, false)); this.s.held = []; }
    this.s.phrase = kind;
    if (!kind) return;
    const P = PHRASES[kind], step = 125; let i = 0, offs = [];
    const tick = () => {
      const s = i % 16;
      offs = offs.filter(([t, n]) => { if (t <= i) { this.note(n, false); return false; } return true; });
      for (const [at, n, len] of P) if (at === s) { const m = n + (kind === "drums" ? 0 : 12 * this.s.oct); if (this.note(m, true) === false) { this.say(this.w("noEmuNote")); this.phrase(""); return; } offs.push([i + len, m]); }
      i++;
    };
    tick(); this.timer = setInterval(tick, step);
    this.stopAll = () => offs.forEach(([, n]) => this.note(n, false));
  }

  /* -------------------------------------------------------------------------------------------------- the page */
  render(root) {
    this.root = root;
    const el = (tag, cls, text) => { const e = document.createElement(tag); if (cls) e.className = cls; if (text != null) e.textContent = text; return e; };
    const btn = (text, fn, ghost) => { const b = el("button", "btn" + (ghost ? " ghost" : ""), text); b.type = "button"; b.onclick = fn; return b; };
    root.replaceChildren();
    root.append(el("p", "lead", this.w("lead")));
    this.msgEl = el("p", "dim labmsg", this.s.msg);
    const L = this.L();
    if (!L) { root.append(el("p", "dim", this.w("noDev")), this.msgEl); return; }
    if (!this.s.info || !this.s.vals) {
      root.append(btn(this.w("read"), async () => { try { await this.readAll(); } catch (_) { this.say(this.w("fail")); } this.render(root); }), this.msgEl);
      return;
    }
    const I = this.s.info, S = this.s;
    /* the track, the engine, the starting preset */
    const top = el("div", "labtop");
    const trk = el("div", "petrk");
    S.tracks.forEach((t, k) => trk.append(btn(`T${k + 1} · ${I.engines[t.engine] || "?"}`, async () => { this.phrase(""); S.trk = k; try { await this.readTrack(); } catch (_) { this.say(this.w("fail")); } this.render(root); }, k !== S.trk)));
    const engSel = el("select"); engSel.setAttribute("aria-label", this.w("engine"));
    I.engines.forEach((n, e) => { if (!n || n === "-" || /GONE|RESERVED/i.test(n)) return; const o = el("option", null, n); o.value = e; engSel.append(o); });
    engSel.value = S.eng;
    const preSel = el("select"); preSel.setAttribute("aria-label", this.w("preset"));
    const fillPre = (e) => { preSel.replaceChildren(...(S.names[e] || []).map((n, i) => { const o = el("option", null, `${i + 1} ${n}`); o.value = i; return o; })); };
    fillPre(S.eng); preSel.value = Math.min(S.tracks[S.trk].preset, (S.names[S.eng] || []).length - 1);
    engSel.onchange = async () => { const e = +engSel.value; if (!S.names[e]) S.names[e] = await this.presetNames(e); fillPre(e); };
    const loadB = btn(this.w("load"), async () => { this.phrase(""); try { await this.loadPreset(+engSel.value, +preSel.value); } catch (_) { this.say(this.w("fail")); } this.render(root); });
    const lab = (t, c) => { const l = el("label", "labf"); l.append(el("span", null, t), c); return l; };
    top.append(trk, el("div", "labrow"));
    top.lastChild.append(lab(this.w("engine"), engSel), lab(this.w("preset"), preSel), loadB);
    root.append(top);

    /* listening: the keyboard, the phrase, the octave */
    const play = el("div", "labplay");
    const kb = el("div", "labkeys"); kb.setAttribute("role", "group"); kb.setAttribute("aria-label", this.w("keys"));
    const base = 48 + 12 * S.oct;
    for (let i = 0; i < 25; i++) {
      const n = base + i, black = [1, 3, 6, 8, 10].includes(i % 12), k = el("button", "labkey" + (black ? " blk" : ""));
      k.type = "button"; k.setAttribute("aria-label", "note " + n);
      const on = (e) => { e.preventDefault(); k.classList.add("on"); if (this.note(n, true) === false) this.say(this.w("noEmuNote")); };
      const off = () => { if (!k.classList.contains("on")) return; k.classList.remove("on"); if (!S.hold) this.note(n, false); else (S.held = S.held || []).push(n); };
      k.addEventListener("pointerdown", on); k.addEventListener("pointerup", off); k.addEventListener("pointerleave", off);
      kb.append(k);
    }
    const pctl = el("div", "labrow");
    for (const kind of ["bass", "chords", "lead", "drums"]) pctl.append(btn((S.phrase === kind ? "■ " : "▶ ") + kind.toUpperCase(), () => { this.phrase(S.phrase === kind ? "" : kind); this.render(root); }, S.phrase !== kind));
    const hold = el("label", "chk"), hb = el("input"); hb.type = "checkbox"; hb.checked = !!S.hold;
    hb.onchange = () => { S.hold = hb.checked; if (!S.hold && S.held) { S.held.forEach((n) => this.note(n, false)); S.held = []; } };
    hold.append(hb, document.createTextNode(" " + this.w("hold")));
    pctl.append(hold, btn(this.w("oct") + " −", () => { S.oct = Math.max(-2, S.oct - 1); this.render(root); }, true), btn(this.w("oct") + " +", () => { S.oct = Math.min(2, S.oct + 1); this.render(root); }, true));
    play.append(el("p", "pegrp", this.w("keys")), kb, pctl);
    root.append(play);

    /* editing: undo, A/B, back, a gentle random */
    const ed = el("div", "labrow");
    ed.append(btn(this.w("undo"), async () => { const u = S.undo.pop(); if (u) { await this.setParam(u[0], u[1], false); this.render(root); } }, true));
    ed.append(btn(this.w("ab") + ": " + (S.ab === "A" ? this.w("abA") : this.w("abB")), async () => {
      if (S.ab === "A") { await this.sendVals(S.bvals, S.vals.slice()); S.ab = "B"; }
      else { S.bvals = S.vals.slice(); await this.sendVals(S.base, S.vals.slice()); S.ab = "A"; }
      this.render(root);
    }, true));
    ed.append(btn(this.w("reset"), async () => { await this.sendVals(S.base, S.vals.slice()); S.undo = []; S.ab = "B"; this.render(root); }, true));
    ed.append(btn(this.w("rand"), async () => {
      const D = S.desc["e" + S.eng] || {};
      for (const id of Object.keys(D).map(Number)) { const d = D[id]; if (!d || d.max - d.min < 2 || d.fmt === 8) continue;
        const span = d.max - d.min, v = Math.max(d.min, Math.min(d.max, S.vals[id] + Math.round((Math.random() - 0.5) * span * 0.25)));
        await this.setParam(id, v); }
      this.render(root);
    }, true));
    root.append(ed, this.msgEl);

    /* the parameters, in groups */
    const knob = (id, d) => {
      const v = S.vals[id], box = el("div", "pek" + (v !== S.base[id] ? " chg" : "")), l = el("label"), out = el("b");
      const show = (x) => { out.textContent = d.names && d.names.length ? (d.names[x - d.min] ?? x) : `${x}${d.unit ? " " + d.unit : ""}`; };
      l.append(document.createTextNode(d.label), out); show(v);
      let ctl;
      if (d.names && d.names.length && d.max - d.min < 40) { ctl = el("select"); d.names.forEach((n, i) => { const o = el("option", null, n); o.value = d.min + i; ctl.append(o); }); ctl.value = v; }
      else { ctl = el("input"); ctl.type = "range"; ctl.min = d.min; ctl.max = d.max; ctl.value = v; }
      ctl.setAttribute("aria-label", d.label);
      let tm = 0, first = true;
      ctl.addEventListener("input", () => {
        const x = +ctl.value; show(x); box.classList.toggle("chg", x !== S.base[id]);
        if (first) { S.undo.push([id, S.vals[id]]); first = false; }
        S.vals[id] = x; clearTimeout(tm); tm = setTimeout(() => this.setParam(id, x, false), 25);
      });
      ctl.addEventListener("change", () => { first = true; });
      box.append(l, ctl); return box;
    };
    const group = (title, ids, src) => {
      const g = el("div", "pegrid");
      for (const id of ids) { const d = src[id]; if (d && d.label && d.label !== "-" && d.max > d.min) g.append(knob(id, d)); }
      if (g.children.length) root.append(el("p", "pegrp", title), g);
    };
    const ED = S.desc["e" + S.eng] || {}, C = S.desc.common || {};
    group(`${I.engines[S.eng]} · ${this.w("sound")}`, Object.keys(ED).map(Number), ED);
    const fmOrder = this.ctx.fw() === "fm" && Object.entries(FM_CHECK).every(([id, lb]) => (C[id] && C[id].label === lb) || (ED[id] && ED[id].label === lb));
    if (fmOrder) {
      const C2 = { ...C, ...ED };
      for (const [k, ids] of FM_GROUPS) { if (k === "lanes" && !/DRUM/i.test(I.engines[S.eng])) continue; group(this.w(k), ids, C2); }
    } else group(this.w("common"), Object.keys(C).map(Number).filter((id) => !KEEP_OUT.has(id)), C);

    /* the bank */
    const bk = el("div", "labbank");
    bk.append(el("p", "pegrp", this.w("bank")));
    const grid = el("div", "labslots");
    this.bank.forEach((p, k) => {
      const b = el("button", "labslot" + (k === this.sel ? " sel" : "") + (p ? "" : " empty")); b.type = "button";
      b.append(el("small", null, "U" + String(k + 1).padStart(2, "0")), el("span", null, p ? p.name : this.w("empty")));
      if (p) b.title = p.engineName + (p.fm6 ? " · " + this.w("fm6") : "");
      b.onclick = () => { this.sel = k; this.render(root); };
      grid.append(b);
    });
    const cur = this.bank[this.sel], nm = el("input"); nm.maxLength = 12; nm.placeholder = this.w("name"); nm.value = cur ? cur.name : ""; nm.setAttribute("aria-label", this.w("name"));
    const row = el("div", "labrow");
    row.append(nm, btn(this.w("save"), async () => { await this.capture(this.sel, nm.value.trim()); this.say(this.w("saved").replace("%s", "U" + String(this.sel + 1).padStart(2, "0"))); this.render(root); }));
    if (cur) row.append(btn(this.w("audition"), async () => { this.phrase(""); try { await this.audition(cur); } catch (_) { this.say(this.w("fail")); } this.render(root); }, true),
      btn(this.w("del"), () => { this.bank[this.sel] = null; this.saveBank(); this.render(root); }, true));
    const io = el("div", "labrow"), file = el("input"); file.type = "file"; file.accept = ".jbank,application/json"; file.hidden = true;
    file.onchange = async () => { const f = file.files[0]; file.value = ""; if (!f) return; try { const r = await this.importFile(f); this.say(this.w("impd").replace("%n", r.n) + (r.other ? " (" + this.w("other") + ")" : "")); } catch (_) { this.say(this.w("badFile")); } this.render(root); };
    io.append(btn(this.w("toDev"), async () => { if (!confirm(this.w("toDevAsk"))) return; try { const n = await this.toDevice(); this.say(this.w("sent").replace("%n", n)); } catch (_) { this.say(this.w("fail")); } }),
      btn(this.w("fromDev"), async () => { try { const n = await this.fromDevice(); this.say(this.w("got").replace("%n", n)); } catch (_) { this.say(this.w("fail")); } this.render(root); }, true),
      btn(this.w("exp"), () => this.exportFile(), true), btn(this.w("imp"), () => file.click(), true), file);
    bk.append(grid, row, io);
    root.append(bk);
  }
}

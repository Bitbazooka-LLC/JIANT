/* SPDX-License-Identifier: GPL-3.0-only
 * Copyright (C) 2026 Juan Ignacio Antonucci (Juan Jiant)
 * (JIANT EAR) SAMPLES end to end: smpwav.js's conversion against the firmware's decoder, and cmd 110 against the
 * emulator (the firmware's own editor.c): LIST, a WAV into a slot, the room, SAVE into the flash bank, power-on.
 *   node web/ear/smp_test.mjs [build/emu/felucca.wasm] */
import fs from "fs";
await import("./smpwav.js");                             /* (a classic script: it sets globalThis.EarSmp) */
const S = globalThis.EarSmp;
const W = process.argv[2] || "build/emu/felucca.wasm";
let fails = 0;
const ok = (what, c) => { console.log(`smp: ${what}`.padEnd(84) + (c ? "ok" : "FAIL")); if (!c) fails++; };

/* 1. mu-law against the firmware's table (EAR_ULAW, build/gen/ear_samples.h) */
const h = fs.readFileSync("build/gen/ear_samples.h", "utf8");
const tab = h.slice(h.indexOf("EAR_ULAW[256] = {") + 17).split("}")[0].split(",").filter((v) => v.trim()).map((v) => +v.trim());
ok("mu-law decode = the firmware's EAR_ULAW", tab.length === 256 && tab.every((v, i) => v === S.ulawDec(i)));
let worst = 0;
for (let v = -32768; v < 32768; v += 7) worst = Math.max(worst, Math.abs(S.ulawDec(S.ulawEnc(v)) - v) / Math.max(64, Math.abs(v)));
ok(`mu-law round trip within 7 % of the level (worst ${(worst * 100).toFixed(1)} %)`, worst < 0.07);

/* 2. ADPCM: a 440 Hz tone + a little noise, encoded and decoded (the firmware's steps) */
const N = 22050, tone = new Float32Array(N);
let seed = 1;
for (let i = 0; i < N; i++) { seed = (seed * 1103515245 + 12345) >>> 0; tone[i] = 0.6 * Math.sin(2 * Math.PI * 440 * i / 22050) + 0.02 * ((seed >>> 16) / 32768 - 1); }
const snr = (a, b) => { let s = 0, e = 0; for (let i = 0; i < a.length; i++) { s += a[i] * a[i]; e += (a[i] - b[i]) ** 2; } return 10 * Math.log10(s / Math.max(1, e)); };
const pa = S.prepare(tone, 22050, { sh: 1, fmt: S.FMT.ADPCM, trim: false });
const da = S.decode(pa.bytes, pa.fmt, pa.fr);
ok(`ADPCM: ${pa.fr} frames in ${pa.bytes.length} B, SNR ${snr(pa.pcm, da).toFixed(1)} dB (> 25)`, pa.bytes.length === pa.fr / 32 * 20 && snr(pa.pcm, da) > 25);
const pu = S.prepare(tone, 22050, { sh: 1, fmt: S.FMT.ULAW, trim: false });
ok(`mu-law: SNR ${snr(pu.pcm, S.decode(pu.bytes, pu.fmt, pu.fr)).toFixed(1)} dB (> 30)`, snr(pu.pcm, S.decode(pu.bytes, pu.fmt, pu.fr)) > 30);

/* 3. a WAV file: 16-bit stereo 48 kHz, half a second of silence first */
function wav(rate, ch, frames, f) {
  const b = Buffer.alloc(44 + frames * ch * 2);
  b.write("RIFF", 0); b.writeUInt32LE(36 + frames * ch * 2, 4); b.write("WAVEfmt ", 8); b.writeUInt32LE(16, 16);
  b.writeUInt16LE(1, 20); b.writeUInt16LE(ch, 22); b.writeUInt32LE(rate, 24); b.writeUInt32LE(rate * ch * 2, 28);
  b.writeUInt16LE(ch * 2, 32); b.writeUInt16LE(16, 34); b.write("data", 36); b.writeUInt32LE(frames * ch * 2, 40);
  for (let i = 0; i < frames; i++) for (let c = 0; c < ch; c++) b.writeInt16LE(Math.round(f(i, c) * 32767), 44 + (i * ch + c) * 2);
  return b;
}
const file = wav(48000, 2, 48000, (i) => (i < 24000 ? 0 : 0.4 * Math.sin(2 * Math.PI * 220 * i / 48000)));
const pw = S.parseWav(file);
const p = S.prepare(S.toMono(pw.ch), pw.rate, { sh: 1, fmt: S.FMT.ULAW });
ok(`WAV 48 kHz stereo -> 22.05 kHz mono, the silence trimmed: ${p.fr} frames (~11 k)`, pw.rate === 48000 && p.fr > 10900 && p.fr < 11200);
ok(`normalised to -1 dB (peak ${p.peak.toFixed(3)})`, Math.abs(p.peak - 0.891) < 0.01);

/* 4. the emulator: cmd 110 */
const { instance } = await WebAssembly.instantiate(fs.readFileSync(W), {});
const ex = instance.exports, mem = ex.memory;
ex._initialize(); ex.web_nor_erase(); ex.web_boot();
const run = (ms) => { const n = Math.round(ms * 44.1); for (let k = 0; k < n; k += 128) ex.web_render(Math.min(128, n - k)); };
run(500);
function send([cmd, args]) {
  const f = [0xF0, 0x7D, 0x46, 0x4C, cmd, ...args, 0xF7];
  if (f.length > 640) throw new Error("frame too long " + f.length);
  new Uint8Array(mem.buffer, ex.web_sysex_buf(), f.length).set(f);
  while (ex.web_sysex_out());
  if (ex.web_sysex(f.length)) throw new Error("refused");
  let m;
  while ((m = ex.web_sysex_out())) {
    const r = new Uint8Array(mem.buffer, ex.web_sysex_msg(), m);
    if (r[4] === cmd) return Array.from(r.slice(5, m - 1));
  }
  throw new Error("no reply to " + cmd);
}
const info = send([1, []]);
ok("INFO carries 'W' 1 16 (SAMPLES) before 'Y'", info.slice(-6).join() === [0x57, 1, 16, 0x59, 1, 0].join());
let L = S.parseList(send(S.req.list()));
ok(`LIST: 16 factory slots, arena ${L.arenaFree} B free, bank ${L.bankFree} B`, L && L.n === 16 && L.slots.every((s) => !s.user) && L.arenaFree === 50940);
await S.upload(async (r) => send(r), 3, p, "Mi Bajo", 57);
L = S.parseList(send(S.req.list()));
const s3 = L.slots[3];
ok(`slot 4 after the upload: "${s3.name}", ${s3.fr} frames, user, in RAM`, s3.user === 1 && s3.saved === 0 && s3.fr === p.fr && s3.name === "MI BA" && s3.root === 57);
ok(`the arena: ${L.arenaFree} B free (${p.bytes.length} taken)`, L.arenaFree === 50940 - p.bytes.length);
/* (beta109) the note: YIN on an A4 30 cents sharp, a 220 Hz in the WAV, noise; the slot tuned to it */
const sharp = new Float32Array(N);
for (let i = 0; i < N; i++) sharp[i] = 0.6 * Math.sin(2 * Math.PI * 440 * Math.pow(2, 0.3 / 12) * i / 22050) + 0.3 * Math.sin(4 * Math.PI * 440 * Math.pow(2, 0.3 / 12) * i / 22050);
const pt = S.pitchOf(sharp, 22050), p220 = S.pitchOf(S.toMono(pw.ch), pw.rate);
const noise = new Float32Array(N); for (let i = 0; i < N; i++) { seed = (Math.imul(seed, 1103515245) + 12345) >>> 0; noise[i] = (seed >>> 16) / 32768 - 1; }
ok(`pitch: A4 +30 c -> ${pt && S.noteName(pt.root, pt.cents)} (fine ${pt && pt.tn}/16), 220 Hz -> ${p220 && S.noteName(p220.root, p220.cents)}, noise -> ${JSON.stringify(S.pitchOf(noise, 22050))}`,
   pt && pt.root === 69 && pt.tn === 5 && p220 && p220.root === 57 && Math.abs(p220.cents) <= 2 && S.pitchOf(noise, 22050) === null);
const pa2 = S.prepare(sharp, 22050, { sh: 1, fmt: S.FMT.ADPCM, trim: false });
await S.upload(async (r) => send(r), 9, pa2, "TONE", pt.root, null, pt.tn);
L = S.parseList(send(S.req.list()));
ok(`slot 10 uploaded with its note: root ${L.slots[9].root}, fine ${L.slots[9].tn}`, L.slots[9].root === 69 && L.slots[9].tn === 5);
const big = S.prepare(new Float32Array(44100 * 3).fill(0.3), 44100, { sh: 0, fmt: S.FMT.ULAW, trim: false, norm: false });
let refused = "";
try { await S.upload(async (r) => send(r), 0, big, "BIG"); } catch (e) { refused = e.message; }
ok(`too long for the arena: refused (${refused})`, /no room/.test(refused));
const fit = S.prepare(new Float32Array(44100 * 3).fill(0.3), 44100, { sh: 0, fmt: S.FMT.ULAW, trim: false, norm: false, room: S.parseList(send(S.req.list())).arenaFree });
ok(`cut to the room left: ${fit.fr} frames, cut ${fit.cut}`, fit.cut && fit.bytes.length <= S.parseList(send(S.req.list())).arenaFree);
ok("DATA out of order: refused", send(S.req.data(64, new Uint8Array(8)))[1] === 5);
const rs = send(S.req.save());
L = S.parseList(send(S.req.list()));
ok(`SAVE: rc ${rs[1]}, slots 4 and 10 in the flash bank, the arena empty again`, rs[1] === 0 && L.slots[3].saved && L.slots[9].saved && L.arenaFree === 50940);
ok(`the bank: ${L.bankFree} B free`, L.bankFree === 188 * 1024 - p.bytes.length - pa2.bytes.length);
ex.web_boot(); run(500);
L = S.parseList(send(S.req.list()));
ok(`power-on: slot 4 "${L.slots[3].name}" and slot 10 "${L.slots[9].name}" back from the flash`, L.slots[3].saved && L.slots[3].fr === p.fr && L.slots[9].saved && L.slots[9].name === "TONE");
ok(`power-on: slot 10's fine tune back from the bank (${L.slots[9].tn}), slot 4's 0 (${L.slots[3].tn})`, L.slots[9].tn === 5 && L.slots[3].tn === 0);
ok("TUNE slot 4 to G#3 -3/16: done; a factory slot: refused", send(S.req.tune(3, 56, -3))[1] === 0 && send(S.req.tune(0, 60, 0))[1] === 1);
L = S.parseList(send(S.req.list()));
ok(`TUNE: slot 4 now root ${L.slots[3].root}, fine ${L.slots[3].tn}`, L.slots[3].root === 56 && L.slots[3].tn === -3);
const back = await S.download(async (r) => send(r), 3, L.slots[3]);
ok(`READ slot 4 from the device: ${back.bytes.length} B, the same bytes as sent`, back.bytes.length === p.bytes.length && back.bytes.every((v, i) => v === p.bytes[i]));
const f0 = S.parseList(send(S.req.list())).slots[0], fb = await S.download(async (r) => send(r), 0, f0);
ok(`READ a factory slot (flash): "${f0.name}", ${fb.pcm.length} frames, ${S.wavOf(fb.pcm, fb.rate).length} B as WAV`, fb.pcm.length === f0.fr && fb.pcm.some((v) => v));
ok("READ out of range: refused", send(S.req.read(16, 0, 8))[1] === 1 && send(S.req.read(0, 0, 449))[1] === 1);
const loop = S.parseList(send(S.req.list())).slots.findIndex((s) => /LOOP/.test(s.name));
const ch = send(S.req.chop(loop));
L = S.parseList(send(S.req.list()));
const d0 = ch[3];
ok(`CHOP slot ${loop + 1} ("LOOP") from Studio: ${ch[2]} cuts into ${d0 + 1}..${d0 + ch[2]} (${L.slots[d0].name}..)`, ch[1] === 0 && ch[2] >= 3 && L.slots[d0].name === "CUT1" && L.slots[d0].user);
for (let k = d0; k < d0 + 8; k++) send(S.req.reset(k));
send(S.req.reset(3));
L = S.parseList(send(S.req.list()));
ok(`RESET slot 4: the factory's "${L.slots[3].name}" back`, !L.slots[3].user);
console.log(fails ? `smp: ${fails} FAILED` : "smp: all ok");
process.exit(fails ? 1 : 0);

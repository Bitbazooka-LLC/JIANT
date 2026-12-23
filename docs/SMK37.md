# JIANT FM on the M-VAVE SMK-37 Pro / Elite

**Status: experimental.** The previous SMK-37 build (main, v0.9.18 line) has run on one owner's unit. This one is
the port of that support to the public firmware JIANT FM **V10.9.56** (first made on V10.8.48, then V10.8.92 and
V10.9.07; the numbers below that say V10.9.07 are that build's), with
**Rhythmer's control layout** (below). Everything new here was built and checked on the host only: every item marked
*untested on hardware* must be checked on a unit.

The SMK-37 has the same JieLi AC791N chip as the FM-1. It also has the same SPL and the same chip key (0x980F)
in the stock v016 packages. Its board differs: the keybed, buttons, knobs, faders, wheels, pedal, LEDs, LCD pins,
flash layout and factory data. The port is a build-time board option. The FM-1 build gets no new flag and is byte for
byte what it was (`cmp build/felucca.bin`, `.fwsc`, `loader/ota.bin`, `bt.bin`, `c2.bin` against the unmodified
V10.9.07 build).

The port follows Melodee's `BOARD_SMK37` (GPL-3.0-only; its SMK-37 port is by M. Geisler (genkigenki/makkuro),
with hardware notes at https://github.com/genkigenki/fm1-to-smk37). `hal/smk_input.h` and
`tests/smk_keys_test.c` are Melodee's files; JIANT's changes in them are marked "(JIANT)". The flash map, the store
owner tag, the LCD wiring, the pad LEDs and the panel table are adapted from Melodee and keep its attribution lines.
M-VAVE's open SMK firmware was used for hardware facts only. No M-VAVE SDK binary is linked or copied.

Credits for this layout and its hardware details (all GPL-3.0; adapted, their notices kept in the files' headers):
- **Rhythmer** by **Jazzy Rhythmer** (https://github.com/JazzyRhythmer/Rhythmer), a fork of JIANT for the FM-1 with an
  SMK-37 Pro build (0.1.2-smk3 guide, 0.1.2 source): the control layout (K1..K8, the buttons, KNOB BANK's PLAY / STEPS
  pads, FADER BANK's four banks with the T5 / T6 window and pick-up), all 37 keys through the original key path with
  the outer ten as extra notes, and the TRS MIDI OUT driver (`smk_map.h`, `smk.c`, `smk_kb.c`, `smk_uart_tx.h`,
  `smk_midi_out.h`).
- **genkigenki** (M. Geisler): the SMK-37 board layer (https://github.com/genkigenki/Felucca, branch `smk37`), which
  `hal/smk_input.h` is, and the porting reference https://github.com/genkigenki/fm1-to-smk37 (`docs/01-hardware.md`:
  the key matrix, the encoders' order, the pads' rows, the mux addresses, the wheels' measured ranges, the TRS MIDI
  OUT pin).

## Build

```sh
./build.sh                                  # FM-1: build/felucca.fwsc (unchanged)
./build.sh --board smk37                    # SMK-37 Pro:   build/smk37-pro/felucca-smk37-pro.fwsc
./build.sh --board smk37 --model elite      # SMK-37 Elite: build/smk37-elite/felucca-smk37-elite.fwsc
FELUCCA_SMK_FLASH=1 ./build.sh --board smk37    # the same, with the flash store on (see below)
```

`BOARD=smk37` and `MODEL=elite` in the environment work too. `--release X.Y` gives the identity
`SMK-37 Pro_9XY` or `SMK-37 Elite_9XY`.

What the SMK build changes:

| | FM-1 | SMK-37 |
|---|---|---|
| define | none | `-DBOARD_SMK37=1 -DSMK_MODEL="SMK-37 Pro"` (or `"SMK-37 Elite"`) |
| package identity | `FM-1_909` | `SMK-37 Pro_909` / `SMK-37 Elite_909` |
| update loader's identity | `ota-FM-1_900` | `ota-SMK-37 Pro_900` / `ota-SMK-37 Elite_900` |
| update record's identity | `ota-FM-1_015` | `ota-SMK-37 Pro_016` / `ota-SMK-37 Elite_016` |
| USB product | `FM-1` / `FM-1 Update` | `JIANT SMK-37` / `JIANT SMK Update` |
| flash.bin (PRCT) | 0x93000 | 0x9D000, with the stock v016 region table |
| package entries | flash.bin, ota.bin, bt.bin, c2.bin | flash.bin, ota.bin, c3.bin (no Bluetooth segment; the second code segment inside flash.bin, its VM part c3.bin) |
| the second code segment (V10.8.82's seg2) | flash 0xC8000-0xCFFFF, its own entry `c2.bin` | flash 0x93000-0x9CFFF: the app area's tail, inside flash.bin (any installer writes it with the app), enciphered with the chip key as the rest of the app area and read deciphered, as app.bin is (smkfix); it holds C2's code and the code the FM-1 keeps in its Bluetooth segment (`.btapp`), checked at power-on (`seg2.c` bt_hw_seg). (V10.9.07, RAM-only build) it goes on into the VM: 0x9D000-0xACFFF, plain, the entry `c3.bin` (below) |
| WAVE's user tables U1..U6 (V10.8.84) | flash 0xD0000-0xD7FFF | flash 0xE2000-0xE9FFF (store B's spare; `core.h` WV_UBASE) |
| the generator (GEN, RADIO, TRACK GEN, SEQ EDIT's GENERATE) | on | **on** (V10.9.07, the RAM-only build: its code in the second segment's VM part, the piece made in RAM, below); off with `FELUCCA_SMK_FLASH=1` ("NO GENERATOR ON THE SMK-37") |
| Bluetooth (`FELUCCA_BT`) | on: the segment at 0xEA000-0xFBFFF | **off** (`#error` if on): those sectors are the SMK's USRFLASH marker, store C and USR. The other code the FM-1 keeps in the segment (`.btapp`) is in the SMK's second code segment instead (V10.8.48: in the app image) |
| USB HOST (`FELUCCA_USB_HOST`) | on | off (the keybed is the keyboard; its flash is needed) |
| TRS MIDI IN (UART1, PH8) | on | off: PH8 is a key-matrix row on the SMK (`#error` if turned on) |
| TRS MIDI OUT (`FELUCCA_SMK_TRS`) | none | on: UART1 TX on PC7, following MENU > CONTROL > MIDI OUT |
| key velocity | `src/vel.c`, `vel_diag.c` (the FM-1's carbon pills) | the HAL's two-contact time and pad peaks (`hal/smk_input.h`); MENU > CONTROL > VELOCITY sets its curve (OFF = 100) |
| LCD | SPI1 group B, PC7 CS, backlight PA2 | SPI1 group A: PB6 CLK, PB7 DO, PC8 CS, PB5 D/C, no backlight control |
| input HAL | `hal/fm1_input.h`, `hal/fm1_adc.h` | `hal/smk_input.h` (it stands in for `fm1_adc.h`: PB6 is the LCD clock) |
| the sound's pinned flash layout | `tools/audio_layout.txt` | `tools/audio_layout_smk37.txt` (its own, both models; `FELUCCA_REPIN=1` records it anew) |

The app slot (0x8EA90 bytes) is the FM-1's. app.bin's region still ends at 0x92FFE inside the SMK's 0x9D000 app
area; its tail, 0x93000-0x9CFFF (40 KiB), holds the SMK's second code segment, enciphered with the chip key at its
offset as the whole app area is, run in place through the SFC's decryption as app.bin is; the plain XIP window starts
at the VM, 0x9D000 (`FL_PLAIN_LO`), set with the segment's check in `fm1_main` before `felucca_init`, as on the FM-1.
This is the stock v016 firmware's own arrangement: its app region runs to 0x9C2D0, enciphered, with PRCT ("CODE")
[0, 0x9D000) and the VM from 0x9D000. (6a61bb5e left the segment plain and moved the plain window down to 0x93000,
inside the stock CODE region, first set late in the boot with the second core and the audio running; a tester's
unit crashed right after the splash: see the commit "SMK-37: the second code segment enciphered".) The SMK image
(V10.9.07 + SMK, Rhythmer's layout, TRS MIDI OUT, the generator) is **574060 B of the 584336 B slot: 10276 B free**
(Pro and Elite alike); the second segment **81292 B of 106496** (the tail's 40960 B full, 40332 B in the VM part:
**25204 B free**); RAM .data+.bss 94148 B of 98304; the pool's spare 11296 B; RAM code 38760 B of 42496. Everything
SMK-only is compiled for the SMK board only (`firmware/src/smk.c`, `smk_kb.c`, `smk_map.h`, `smk_midi_out.h`,
`hal/smk_uart_tx.h`, `#if BOARD_SMK37`).

**What BIO cost on the SMK.** BIO's code no longer fits one slot even on the FM-1, which moved 32 KB of it out (the
second code segment) and keeps ~36 KB more in its Bluetooth segment. The SMK has neither flash for that: its app
area's tail is 40 KiB. So, on the SMK only:
- the second segment holds C2's code and the FM-1's `.btapp` code (minus what an interrupt could reach or a pointer
  calls: SWARM's radio hooks, VISUAL's map, in the image);
- in the RAM-only build `flash_ok` is the constant 0 (it never was 1 there): what only a store can do is compiled out,
  the same behaviour.

**The generator on the SMK (V10.9.07).** V10.8.92 left GEN, RADIO, TRACK GEN and SEQ EDIT's GENERATE out ("NO
GENERATOR ON THE SMK-37"): with them the second segment was ~22 KB over its 40 KiB and the slot ~11 KB over (on
V10.9.07: the segment 62640 B, 21680 B over; the image 595664 B, 11328 B over). Now they are in, in the RAM-only build
(the default), so:
- **the second segment goes on into the VM**: [0x9D000, 0xAD000) (64 KiB, `hal/fm1_flash_map.h` FL_SEG3_*), right
  after the app area's tail. The RAM-only build never stores anything there (store A is the flash build's), and it is
  above the plain XIP window's start, so that part is **plain**, read as the FM-1 reads its own plain segments above
  its VM start (0xC8000, 0xEA000); the tail below 0x9D000 stays enciphered as before (smkfix). One linked segment:
  `seg2.c`'s check at power-on (header, the CRC-32 of the whole payload read in place, the window set first) covers
  both parts, and every call into it stays behind that check (`bt_hw_seg`, tools/build.py C2_GATES).
- **its VM part is a package entry of its own, `c3.bin`** (type 202; tools/fm1pkg_make.py SMK_C3): the SMK's update
  loader (`ldr_core.c` 3d) checks it with the rest before erasing anything (its UFW CRC16) and writes all of
  [0x9D000, 0xAD000), sectors past it 0xFF; the loader's record scan never touches it (store A's range), and the
  package test checks no 4K-256 slot of it reads as an update record. A flash build's loader refuses it (-14).
- **cold code only the segment calls moves into it** (`tools/smk_c2_moves.txt`, made by `tools/smk_c2_moves.py` from
  the build's call graph: GEN's helpers, the beings' figures; 118 functions, 18718 B), the room the slot needed;
  `c2_check` holds them to the segment's rules (no interrupt, core 1 or RAM code reaches them, no caller outside the
  segment but the checked gates, no address stored as data) and fails the build otherwise.
- GEN's piece is made in RAM (`GEN_RAM_DRAFT`, `song_main.c`, as smkgen48 on V10.8.48): GEN (SONG, PARTS), RADIO and
  CLEAR PROJECT work and play at once; SAVE says "RAM ONLY: NOT SAVED"; nothing is erased or written
  (`tests/smk_gen_ram_test.c`).

**The risks (untested on hardware).** The install now writes 64 KiB of the VM: the stock firmware's VM data there
(its own settings, not the factory data: BTIF, USRTRIM, USRFLASH and USR are elsewhere and untouched) is replaced, so a
return to stock starts its VM over, as after any JIANT store use. If an installer wrote flash.bin but not `c3.bin`
(only JIANT's own loader, in the package, writes the app area, and it writes both), the segment's check fails at
power-on and everything behind it is off (GEN, the editor's commands, WAVE's figure: FLASH PART MISSING /
REINSTALL), as on an FM-1 without its c2.bin; the sound and the rest keep working. The code in the VM part is read
through the plain window exactly as the FM-1's segments are; the SMK running code there is new.

`FELUCCA_SMK_FLASH=1` keeps store A in the VM, so it has no VM part and no generator (`FELUCCA_GEN` 0, `#error` if
both); it does **not** fit at V10.9.07 either (the image 595024 B, 10688 B over the slot, with FELUCCA_REPIN=keep for
its own layout): the flash build needs more left out before it can be made again.

## The control mapping (Rhythmer's layout)

The layout is **Rhythmer's** SMK-37 Pro layout (Rhythmer OS 0.1.2-smk3, a GPL-3.0 fork of JIANT for the FM-1 by
Jazzy Rhythmer), adapted to V10.8.48 and kept on V10.8.92 and V10.9.07. The keybed goes through the FM-1's own key path, the pads are the FM-1's white
keys or the page's steps, the faders have four banks. The code: `firmware/src/smk.c` (UI side), `firmware/src/smk_kb.c`
(the keys' block's SMK step: the outer keys, the pedal, the wheels), `firmware/src/smk_map.h` (the rules, host-tested),
`firmware/src/seq.c` (the FM-1's key path, holding 37 keys on the SMK), `firmware/src/panel.c` (the buttons and knobs).

| SMK-37 (printed) | JIANT V10.9.07 |
|---|---|
| K1 | **MASTER** (a virtual pot: 24 steps a detent, 724 at power-on) |
| K2 | **SELECT** (the section's pages) |
| K3 | **ALGORITHM** (the track, as on the FM-1) |
| K4 | **PRESETS** |
| K5..K8 | **KNOB 1..4** (the screen's four page knobs) |
| PATCH | HOME (held ~0.7 s: the MENU, as the FM-1's HOME) |
| PARA | EDIT |
| CHORD | ENV |
| NOTE REPEAT | LFO |
| SCALE / FX / GLOBE / ARP / SEQ | SCL / FX / GLO / ARP / SEQ |
| BT | SAVE (not Bluetooth) |
| SEQ PLAY | PLAY (again: STOP) |
| SEQ REC | REC |
| OCTAVE- / OCTAVE+ | OCT- / OCT+: the octave, and back / YES on action pages and dialogs, as on the FM-1 |
| < / > | the page before / after (one SELECT detent; not in a dialog) |
| KNOB BANK | the pads **PLAY <-> STEPS** (its LED lit in STEPS; blinking while a change waits for the pads) |
| FADER BANK | the faders **LEVEL -> PAN -> REVERB -> DELAY** (its LED lit for PAN, REVERB, DELAY) |
| the 37 keys | all through the FM-1's key path (below) |
| 16 pads | PLAY: the FM-1's 16 white keys; STEPS: the page's 16 steps (below) |
| F1..F4 | the bank's value of T1..T4; with T5 or T6 selected F1 / F2 are T5 / T6 (F3, F4 nothing) |
| PITCH / MOD wheels | pitch bend / modulation (CC1, the matrix's MOD WHEEL) of the selected track |
| SUSTAIN pedal | sustain (JIANT's; Rhythmer has none) |
| KNOB BANK + FADER BANK held 1 s | the **MIDI controller** mode, in and out (below) |
| TRS MIDI OUT (3.5 mm) | what MENU > CONTROL > MIDI OUT sends over USB, also out of the jack, track n on channel n |

### Keys

All 37 keys go through the FM-1's **original key path** (`seq.c` keyboard_block, kb_map, key_on / key_off), with
velocity: SCL's key maps (QUANT WHITE / SNAP), CHORD, STRUM, ARP, LATCH, KEY SPLIT, recording, DRONE CLAY, MIDI OUT.

- **The central 27 (the 6th to the 32nd key, F3..G5)**, are the FM-1's 27 keys (`fm1_in.notes`): everything the FM-1's keys do
  they do, on every page: the layers' shortcuts (GLO + G4 UNDO ...), NAME's letters, the DRUM grid, step entry while
  stopped (SCL > SCENE is gone since V10.8.99), V10.9.04's chord identifier.
- **The outer ten (C3..E3 and G#5..C6)** play extra notes: MIDI 48..52 and 80..84 at OCT 0 (the keybed is MIDI
  48..84), moved by OCT, through the same key path (a DRUM track: a lane each). Where the FM-1's keys are the UI's
  (a layer's button held, NAME, the DRUM grid) and under the splash they are silent.
- A key struck again before a full lift sounds again (a release, then the new note at its new velocity); a key held
  while the track or the octave changes ends the note it started.
- Key ids: the HAL's key k (0 = C3 .. 36 = C6, genkigenki's matrix table, verified in use on an SMK-37 Pro); ids
  5..31 are the FM-1's keys 0..26, ids 0..4 the key path's keys 27..31 and ids 32..36 keys 32..36 (Rhythmer's
  order; `smk_map.h` smk_kb_key).

**SUSTAIN pedal**: a key let go while it is down keeps sounding until the pedal is up, or the key is struck again; it
is also CC64 on the selected track (for notes from MIDI) and to MIDI OUT. Either polarity: its reading at power-on is
"up". **Wheels**: as MIDI in on the selected track's channel (its bend range, RPN 0), and to MIDI OUT with the keys;
another track picked: the old one's bend, CC1 and pedal let go.

### Pads (16, velocity)

Pad n is hardware pad n - 1: **1..8 the top row, 9..16 the bottom row**, left to right (genkigenki: verified with
`padtest`). KNOB BANK picks what they are:

| KNOB BANK | the pads |
|---|---|
| **PLAY** (dark) | **the FM-1's 16 white keys** F3..G5, pad n the n-th: on each page they do what the FM-1's white keys do there (notes, the steps of SEQ's pages, the layers' shortcuts, NAME's letters, the DRUM grid, STEP FX ...), at the velocity they are hit with. |
| **STEPS** (lit) | **the 16 steps of the SEQ page shown** (the cursor's bar; the DRUM grid: the lane picked): a pad on an empty step writes it (melodic: the keys' last note at the pad's velocity; DRUM: the lane); on a full step it clears it when let go. **Hold a pad + KNOB 1..4 (K5..K8)**: a parameter lock on that step (then it is not cleared). In the MENU, a dialog, a layer or NAME the pads do nothing. |

Switching while a pad is held waits until every pad is let go (no stray note, no half a step). The pads' LEDs: PLAY
the FM-1 keys' picture (lit white, breathing blinking, the DRUM grid's glow); STEPS the steps in the track's colour,
the cursor white, **the playhead bright**, past LEN dark.

### Faders

FADER BANK cycles **LEVEL -> PAN -> REVERB -> DELAY** (the reverb and delay sends) and the screen says the bank
(`FADERS PAN T1-T4`). F1..F4 are T1..T4; with T5 or T6 selected, F1 and F2 are T5 and T6 and F3, F4 do nothing.
**Pick-up**: a fader moves its value only once it meets it (within 2 / 127, or crossing it); until then the screen
says `F2 PICK UP: UP` / `DOWN`. A bank change, a change of track window, or the value changed elsewhere (a knob, a
load) arms the pick-up again, so loading a project never jumps to the faders' positions.

Other behaviour:
- OCTAVE- + OCTAVE+ held at power-on opens HARDWARE CALIBRATION. It asks for each FM-1 function by its printed SMK
  name, and for the knobs by K2 (SELECT), K3 (ALGORITHM), K4 (PRESETS) and K5..K8. The table's magic is now `PNS7`,
  so an older table (V10.8.48's first SMK layout `PNS6`, the FM-1's) is replaced by these defaults once.
- OCTAVE- + OCTAVE+ held for 5 s while running enters UBOOT, as on the FM-1 (a different path from the calibration).
- Button LEDs are on or off. What breathes on the FM-1 blinks at about 1 Hz here. The FM-1's dim idle glow has no
  level on the SMK, so idle buttons are dark, as with MENU > LEDS OFF. MENU > LEDS INV lights the idle buttons, as
  on the FM-1. SEQ PLAY shows its green LED while playing.
- The screen texts still name the FM-1's controls (for example HOME, SCL, KNOB 1).
- MENU > CONTROL's AFTERTOUCH and VEL LEARN do nothing on the SMK (they are the FM-1's carbon pills); VELOCITY sets
  the keys' and pads' curve.

### TRS MIDI OUT

The 3.5 mm jack is a MIDI OUT (UART1 TX on PC7, 31250 baud; `firmware/hal/smk_uart_tx.h`, `firmware/src/smk_midi_out.h`,
after Rhythmer's driver; the pin and the register setup are the stock v016's as genkigenki documented them). It follows
**MENU > CONTROL > MIDI OUT** as USB does: KEYS (the keys, chords, the wheels and the pedal), CLOCK (and the clock with
START / STOP on the internal tempo), ALL (and the sequencer's and the arp's notes), OFF (the jack silent). Track n is
channel n. USB MIDI keeps working beside it. SysEx (the editor's, the update's) never goes to the jack. A full queue or
a UART that stops answering sends CC64 0 / CC120 / CC121 / CC123 on every channel rather than leave a note hanging;
after four timeouts in a row the jack stops until MIDI OUT is set again. A change of MIDI OUT lets the jack's held
notes go. Build without it: `FELUCCA_SMK_TRS=0`. *Untested on hardware* (the jack's signal, the adapter's wiring, the
timing).

## MIDI controller

The SMK-37 as a MIDI controller and nothing else (`firmware/src/smk_ctl.c`, its rules `smk_ctl.h`): the synth stopped and
silent, deaf to MIDI, every control sending MIDI over **USB and out of the TRS jack** at once.

- **In and out**: hold **KNOB BANK + FADER BANK for 1 s**. Or hold **KNOB BANK at power-on**. The *MIDI* package
  (`FELUCCA_SMK_CTL=1`) starts in it at every power-on; there, KNOB BANK held at power-on starts the synth.
- The build is RAM-only: the setup is kept while going in and out, and is the default again after a power-off.

| Control | Sends |
|---|---|
| 37 keys | notes C3..C6 (48..84) at their velocity, channel 1; OCTAVE -/+ -4..+4, both together 0 |
| PITCH, MOD, SUSTAIN | pitch bend, CC 1, CC 64 |
| 16 pads | notes 36..51 at their velocity, channel 10 (GM drums); pressure if asked |
| K1..K8 | KNOB BANK A: CC 20..27, B: 102..109, C: 110..117 (its LED dark, lit, blinking) |
| F1..F4 | FADER BANK A: CC 28..31, B: CC 3, 9, 14, 15 (its LED dark, lit); sent only when moved |
| < / > | PROGRAM CHANGE, the one before / after |
| SEQ PLAY / SEQ REC | CC 118 / 119, and MMC play / stop / record over USB (or START / STOP) |
| ARP, NOTE REPEAT, SCALE, CHORD | CC 80, 81, 82, 83 (127 pressed, 0 let go) |
| PATCH, PARA, FX, SEQ | CC 85, 86, 87, 88 |
| BT | PANIC: every note let go, ALL NOTES OFF |
| GLOBE | the setup page: K1 KEYS CH, K2 PADS CH, K3 KNOBS ABS / REL (two's complement), K4 PLAY REC +MMC / CC / START, K5 VELOCITY, K6 PAD 1's note, K7 PRESS (the pads' pressure: OFF, POLY, CHAN), K8 PADS 1-8 the TOP or the LOW row |

A CC the host sends back for a knob or a fader moves the value shown, so an absolute knob goes on from where the DAW has
it; a note on the pads' channel lights its pad. *Untested on hardware*; the host test is `tests/smk_ctl_test.c`.

## USB-MIDI alone (V10.9.56)

MENU > SYSTEM > USB > **MIDI**, or **FADER BANK** held at power-on, makes the keyboard re-enumerate as USB-MIDI
only, with no audio function. A host that picks its audio device by the order things are plugged in (an iPad) then
keeps its own output. Interface 0 is the audio control (USB-MIDI 1.0 sits under it) and interface 1 the MIDI
streaming one, on EP1 OUT / IN; bcdDevice + 0x30. It is RAM only, as every setting on the SMK: the next power-on
has audio again. Host test: tests/smk_usb_midi_test.c.

## Hardware details from the references

JIANT's SMK board layer (`firmware/hal/smk_input.h`) is genkigenki's (via Melodee); it was compared with genkigenki's
Felucca `smk37` branch, its porting reference (`docs/01-hardware.md`) and Rhythmer's 0.1.2 source:

| item | genkigenki's status | JIANT |
|---|---|---|
| key matrix (37 x 2 contacts, k 0 = C3 .. 36 = C6) | verified in use | identical table; the outer keys' codes were right: the old build's silent ends were its routing (it drained them) |
| buttons (18), their printed names | verified | identical |
| encoders K1..K8 order | **verified** | identical (the old note "order to confirm" is gone) |
| pads: top row = hardware pads 0..7 (mux A) | verified (padtest) | identical |
| faders: mux C 0..3 -> F2 F3 F4 F1, full scale 1023 | verified | identical |
| wheels: PITCH mux C 4, rest ~535, travel ~445..640; MOD 5, ~474..629, up = lower | verified | **corrected**: JIANT scaled them on 0..1023 (a full bend needed 1023, so the real travel gave about a sixth of the bend and a quarter of MOD); now a self-calibrating range as genkigenki's and Rhythmer's (`smk_map.h`) |
| pedal: mux C 6, ~985 with nothing plugged | analysis | kept (either polarity from its power-on reading) |
| button LEDs, SEQ REC's at 0x1b | verified for the LEDs driven | identical (the table's 17 / 18 order as confirmed on a unit) |
| TRS MIDI OUT: UART1 TX, PC7, BAUD 383 | analysis | new, as Rhythmer's |

## Flash: RAM-only by default

The SMK's flash holds factory data that cannot be recreated: the per-unit key and pad calibration (USRTRIM) and the
Bluetooth pairing (BTIF). So the default SMK build is **RAM-only**. It never erases or writes the flash: besides the
JEDEC check, `storage_hw.c` and `ota_hw.c` refuse every erase and write at compile time unless the build has
`FELUCCA_SMK_FLASH=1` (`SMK_MAY_WRITE`), whatever any caller asks. Settings, projects and presets are lost at power-off.
An update from JIANT's own M-UPGRADE entry is off too, because it needs the flash. As on the FM-1, any unknown flash
chip also gives RAM-only.

`FELUCCA_SMK_FLASH=1` turns the store on. It does so only on the SMK's own flash part (JEDEC 0xEB6014) and only in
the SMK's map. *Untested on hardware.*

The SMK's flash map (`firmware/hal/fm1_flash_map.h`, the store table in `firmware/src/storage.c`):

| range | what | JIANT |
|---|---|---|
| 0x00000-0x03FFF | head (SPL, isd_config) | never written |
| 0x04000-0x9CFFF | app area (stock PRCT) | the update loader only; (V10.8.92) 0x93000-0x9CFFF, its tail, the second code segment (in flash.bin, enciphered as the app) |
| 0x9D000-0xACFFF | VM | (V10.9.07, RAM-only build) the second code segment's VM part, plain, the package's `c3.bin`: the update loader only. (`FELUCCA_SMK_FLASH=1`: store A's start, below) |
| 0x9D000-0xBAFFF | VM | store A: settings, 4 projects (song 1), FM6 patches, autosave, voice bank, song index, presets, song 2; the owner tag `SMK37DATAJIANT` at 0xAF000 |
| 0xBB000-0xBFFFF | VM | OTA staging; the update record at 0xBFF00 |
| 0xC0000-0xC0FFF | BTIF (Bluetooth pairing) | **never** |
| 0xC1000-0xC1FFF | USRTRIM (factory calibration) | **never** |
| 0xC2000-0xE9FFF | USRFLASH (the stock key mapping) | store B: songs 3..6 (V10.8 has six songs) at 0xC2000-0xE1FFF, only after the marker release; (V10.8.92) WAVE's user tables U1..U6 at 0xE2000-0xE7FFF and their directory (OBJ_WTDIR) at 0xE8000 / 0xE9000 |
| 0xEA000-0xEAFFF | USRFLASH's end marker `usrdata` at 0xEAFF8 | erased once, as a whole sector, before the first write into store B, so that stock rebuilds its mapping |
| 0xEB000-0xF3FFF | unlisted | store C: V10.8's JAM takes (OBJ_JAM) at 0xEB000 / 0xEC000; 0xED000-0xF3FFF spare |
| 0xF4000-0xFDFFF | USR (stock resources, for a return to stock) | **never** |
| 0xFE000-0xFEFFF | free | **never** |
| 0xFF000-0xFFFFF | key_mac | **never** |

The guards:
1. The RAM flash driver (`fl_erase4k_ram`, `fl_prog_ram`) refuses any range that `FL_GUARD` refuses.
   `FL_GUARD = FL_RANGE_OK && !FL_PROTECTED`. `FL_PROTECTED` is an independent net over the head, BTIF, USRTRIM, USR
   with 0xFE000, and key_mac. It holds under the update loader's own allow-list too. Wrapping and straddling ranges
   are refused.
2. `storage_hw.c` allows erases and writes only in stores A, B and C, and (RAM-only) none at all. The marker sector is
   allowed only as one whole-sector erase.
3. On the first boot over another firmware's store, JIANT clears stores A, B and C and tags the store. It keeps an
   intact stock mapping in store B until JIANT first writes there.
4. The app's M-UPGRADE entry stages only in 0xBB000-0xBFFFF. Before anything is erased, it refuses:
   - an FM-1 package (-15);
   - a package whose region table differs from the device's (-16);
   - an official package with USR anywhere other than 0xF4000 (-17).
5. JIANT's update loader writes only the app area 0x4000-0x9CFFF and (V10.9.07, the RAM-only build's package) the
   second segment's VM part 0x9D000-0xACFFF from `c3.bin`. It erases update records only in the OTA area. It
   refuses an FM-1 package (-3), a package whose region table differs from the device's (-14) and (V10.8) any package
   with a Bluetooth segment entry (`bt.bin`: it would land at 0xEA000.., -14) or (V10.8.92) a second code segment
   entry (`c2.bin`: the SMK's is inside flash.bin, -14); a damaged `c3.bin` (-21) before anything is erased, and a
   flash build's loader any `c3.bin` (-14).
6. The package carries the stock v016 region table byte for byte, and no `bt.bin`. This was checked against M-VAVE's
   stock Pro and Elite v016 packages (for the table).

Do **not** install the FM-1 package on an SMK. The FM-1's loader cannot be changed (its build must stay
byte-identical), and it does not know the SMK's map.

## Host tests

`tests/run_tests.sh` runs these. The package checks run once the SMK packages are built. Set `SMK_STOCK=dir`
(holding `SMK37-Pro-V16.fwsc` and `SMK37-Elite-V16.fwsc`) to compare the region table with the stock packages too.
(V10.9.07's tree, as V10.8.92's: some of run_tests.sh's FM-1 tests are stale against its firmware (motion_test does
not compile, the tracks test fails three checks) and stop the script before the SMK steps, as they do on the
unmodified V10.9.07 tree; the SMK steps pass when run alone.)

- `tests/smk_flash_test.c` checks the map and its guards:
  - every protected sector, page and byte against every allow-list and the driver's net;
  - straddling and wrapping ranges;
  - the store table (V10.8: 31 objects, the JAM in store C);
  - a simulated SMK with patterns in every protected range: first boot, every object saved and loaded, the marker
    released exactly once, erases and writes aimed at each forbidden range refused, then every protected byte
    compared.
- A check that the RAM driver uses `FL_GUARD`; one that the default build is RAM-only and has no Bluetooth segment.
- `tests/smk_ldr_test.c` checks the SMK update loader on a simulated SMK (and refuses an SMK package with a bt.bin);
  (V10.9.07) `c3.bin` written at 0x9D000, the rest of [0x9D000, 0xAD000) 0xFF, store A past it untouched, a damaged
  one refused before any erase.
- `tests/ota_test.c`, SMK build: staging at 0xBB000, the model's record, the board check.
- `tests/smk_pkg_test.py` checks the package: identity, size, region table, no bt.bin, and app.bin; (V10.9.07) the
  second segment deciphered from flash.bin's tail and `c3.bin` after it give the build's c2.bin byte for byte, its
  CRC-32, no update-record look-alike in `c3.bin`.
- `tests/smk_gen_ram_test.c` checks GEN made in RAM with no store (GEN_RAM_DRAFT).
- `tests/pool_align_test.py` checks dc_hash on 4 bytes in the SMK's ELFs (the V10.8.92 crash after the splash).
- `tests/smk_map_test.c` checks the control mapping: the printed buttons and K1..K8 ("PNS7"); **all 37 key ids
  through the HAL and the key path** (`smk_kb.c` and keyboard_block's loop as seq.c has it): ids 5..31 as the FM-1's
  keys, the outer ten through the queue, **at OCT -3..+3 on T1..T6 a key_on each of a note of its own (C3 + id + 12
  OCT, both ends), at its velocity, its release a key_off on the track it started on**; a re-strike (central and
  outer), a layer / NAME / the DRUM grid / the splash (the outer keys silent), a DRUM track; the pedal's sustain; the
  wheels on genkigenki's measured ranges; the pads PLAY (white keys) / STEPS (the UI's) and KNOB BANK's change waiting
  for the pads; FADER BANK's cycle, the T5 / T6 window, the pick-up's context and the pick-up.
- A check that seq.c's key path holds 37 keys on the SMK (`KB_NK`, the outer ten mapped, the 27 from smk_kb_block).
- `tests/smk_ctl_test.c`: the MIDI controller, every control and 60000 random moves.
- `tests/smk_keys_test.c` is Melodee's keybed test, run on `hal/smk_input.h`.

## Untested on hardware

Everything that touches the SMK. New in V10.9.07:
- **The generator** (GEN, RADIO, TRACK GEN, SEQ EDIT's GENERATE) running from the second segment's VM part
  (0x9D000.., plain), installed from `c3.bin`; FLASH PART MISSING never showing after an install; GEN's pieces made in
  RAM and played; the stock firmware's VM started over after a return to stock.
- V10.9.07's own novelties on the SMK's screen: the cards' larger numbers and names, the chord identifier (three keys
  or more held: the chord in the header), ANIMAL > DOG, USER KITS (saved in RAM only, as every preset in this build).

In particular, new in this layout:
- **The keys through the key path**, the outer ten above all: please play C3, C#3, D3, D#3, E3 and G#5, A5, A#5, B5,
  C6 (they are MIDI 48..52 and 80..84 at OCT 0) and report any that is silent or plays the wrong note. Their matrix
  codes are genkigenki's verified table; the path from the queue to key_on is host-tested only.
- The pads in PLAY (the FM-1's white keys on every page) and STEPS (steps, locks, the playhead on the LEDs); KNOB
  BANK's LED (LED id 0 under it, as genkigenki's table says) and FADER BANK's.
- The fader banks PAN / REVERB / DELAY and the T5 / T6 window; the faders' direction (0 at the bottom assumed).
- The wheels' self-calibration on other units (the ranges are one unit's), the pedal (address 6, either polarity;
  with no pedal plugged it must read steady) and its sustain.
- **TRS MIDI OUT**: the jack's signal on PC7, the adapter's wiring (type A in a spec sheet, not measured), the timing,
  USB MIDI beside it.
- The image without the Bluetooth segment: the segment's app code now runs from the SMK's second code segment at
  0x93000, in flash.bin's tail, enciphered and read deciphered as app.bin (the FM-1 runs the same code plain from
  0xEA000 / 0xC8000, above its VM start); the stock updater writing that tail, and FLASH PART MISSING never showing
  after an install.
- From before: the SMK SPL booting this app (as the previous build did on the owner's unit), the stock updater
  accepting the package, chip key 0x980F on every unit, UBOOT, LCD orientation / SPI speed, the ADC timing
  (`adc_miss`), the pads' thresholds, the audio codec, the battery reading (mux C address 7), the Pro vs the Elite.
- With `FELUCCA_SMK_FLASH=1`: flash ID 0xEB6014, the marker release and stock rebuilding its mapping, BTIF and USRTRIM
  byte-identical before and after (dump 0xC0000-0xC1FFF), the stock VM cleared on JIANT's first boot.

## Not done yet

- The factory velocity curves from USRTRIM (read-only).
- A boot-stub rescue (OCTAVE- at power-on).
- SMK models in `tools/fm1_install.py`, including refusing cross-model installs.
- An SMK mode for the browser emulator (this tree has no `web/emu/devices.html`).
- The outer ten keys in step entry while stopped (the central 27 have it, as the FM-1's keys).

## What the SMK build leaves out (V10.9.07)

- Saving: the default build is RAM-only (settings, projects, presets, USER KITS and GEN's pieces are lost at power-off;
  SAVE says RAM ONLY: NOT SAVED); `FELUCCA_SMK_FLASH=1` does not fit yet.
- Bluetooth, USB HOST (with V10.9.00's MIDI + audio from one device), TRS MIDI IN (PH8 is a key row), the update from
  JIANT's own M-UPGRADE entry (it needs the flash).
- AFTERTOUCH and VEL LEARN (the FM-1's carbon pills).
- The generator is **in** (it was left out on V10.8.92), as long as the package's `c3.bin` is installed with it.

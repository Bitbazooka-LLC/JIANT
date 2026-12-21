# JIANT EAR on the M-VAVE SMK-37 Pro / Elite

**Status: experimental, host-tested only.** This is JIANT EAR (the sampler / granular firmware: DRUM-S, SAMPLER,
GRAIN, EXT; 16 sample slots; recording from USB; CHOP) built for the M-VAVE SMK-37 Pro and Elite keyboards. It is the
SMK-37 board support of the JIANT FM port (`docs/SMK37.md` on the SMK-37 branch, V10.8.92 + SMK) carried over to EAR:
the same board layer, the same flash map and guards, the same control layout (Rhythmer's), the same packages. Nothing
here has run on an SMK yet: everything that `docs/SMK37.md` lists as *untested on hardware* is untested here too.

The FM-1 build is unchanged: it gets no new flag, and `build/felucca.bin`, `felucca.fwsc`, `loader/ota.bin` and `bt.bin`
are byte for byte those of EAR beta48 (31ad2f5b) built the same way. Everything SMK-only is behind `BOARD_SMK37`,
mostly in files of its own (`firmware/hal/smk_input.h`, `smk_uart_tx.h`, `fm1_flash_map.h`; `firmware/src/smk.c`,
`smk_kb.c`, `smk_map.h`, `smk_midi_out.h`, `smk_opts.h`, `smk_store.c`; `tests/smk_*`), with small `#if BOARD_SMK37`
hooks in the shared files (the key path in `seq.c`, the panel table, the LEDs, the store's map, the loader's window).
Where the SMK files' comments say `docs/SMK37.md` they mean the JIANT FM port's document (branch
`ccr-5aea3961-u3bo7p-smk37`): its hardware tables and its *untested on hardware* list hold for EAR too.

## Build

```sh
./build.sh                                   # FM-1: build/felucca.fwsc (unchanged, identity FM-1_909)
./build.sh --board smk37                     # SMK-37 Pro:   build/smk37-pro/ear-smk37-pro.fwsc
./build.sh --board smk37 --model elite       # SMK-37 Elite: build/smk37-elite/ear-smk37-elite.fwsc
FELUCCA_SMK_FLASH=1 FELUCCA_REPIN=1 ./build.sh --board smk37   # the flash store on (see "Samples on the SMK")
```

`BOARD=smk37` / `MODEL=elite` in the environment work too. The sound's pinned layout of the SMK image is its own,
`tools/audio_layout_smk37.txt` (both models; `FELUCCA_REPIN=1` records it anew).

### Identity: EAR on the SMK vs JIANT FM on the SMK

| | package identity | release (`--release X.Y`) | USB product | update loader |
|---|---|---|---|---|
| JIANT EAR, FM-1 | `FM-1_909` | `FM-1_9XY` | `FM-1` | `ota-FM-1_900` |
| JIANT FM on the SMK-37 | `SMK-37 Pro_909` / `SMK-37 Elite_909` | `SMK-37 Pro_9XY` | `JIANT SMK-37` | `ota-SMK-37 Pro_900` |
| **JIANT EAR on the SMK-37** | **`SMK-37 Pro_809` / `SMK-37 Elite_809`** | **`SMK-37 Pro_8XY`** | **`JIANT EAR SMK-37`** | `ota-SMK-37 Pro_900` |

The model part (before `_`) stays the device's, `SMK-37 Pro` or `SMK-37 Elite`: the installers (Studio, `web/fm1ota.js`,
`tools/fm1_install.py`) check it against the device and wait for `ota-` + the model, so EAR and JIANT FM install over
each other on the same keyboard and never on the other model or an FM-1. The number's first digit is the firmware
family: **8 = EAR**, 9 = JIANT FM. An installer tells them apart by that digit (`SMK-37 Pro_8..` is EAR); the USB
product name says it too. The package file is `ear-smk37-pro.fwsc` / `ear-smk37-elite.fwsc`.

### Sizes (measured, `./build.sh --board smk37`, EAR beta48 + SMK)

| | Pro | Elite | FM-1 (EAR beta48) |
|---|---|---|---|
| app image (slot 584336 B) | 570020 B, **14316 B free** | 570020 B, 14316 B free | 579800 B, 4536 B free |
| second code segment (SMK: 40960 B at 0x93000, in flash.bin) | 26988 B, 13972 B free | 26988 B, 13972 B free | (FM-1: in the Bluetooth segment) |
| RAM .data+.bss (98304 B) | 89528 B | 89528 B | 93804 B |
| package | 651720 B | 651720 B | 681132 B |

`FELUCCA_SMK_FLASH=1` (Pro) fits too: image 579172 B (5164 B free), the second segment 27468 B (13492 B free), RAM
90824 B. It needs its own pinned layout: build it with `FELUCCA_REPIN=1` (that rewrites `tools/audio_layout_smk37.txt`,
so restore it before building the default packages again).

On the SMK the code EAR keeps in the FM-1's Bluetooth segment (its `.btapp` code and its "C2" code, ~31 KB) runs from
the SMK's second code segment, the app area's tail 0x93000..0x9CFFF inside `flash.bin`, enciphered with the chip key as
the rest of the app area (the JIANT SMK port's arrangement after 8fe0cc29: the FM-1's Bluetooth / C2 flash would land on
the SMK's USRFLASH, store C and USR). It is checked at power-on (`seg2.c` `bt_hw_seg()`), as the FM-1 checks its segment;
a torn install shows FLASH PART MISSING. Nothing had to be left out for room: Bluetooth, USB HOST and the FM-1's velocity
code (`vel.c`) are not on the SMK anyway, and their room pays for the SMK's own.

## The controls (Rhythmer's layout)

The same layout as JIANT FM on the SMK-37 (`docs/SMK37.md` "The control mapping"), on EAR's pages:

| SMK-37 (printed) | JIANT EAR |
|---|---|
| K1 | **MASTER** |
| K2 | **SELECT** (the section's pages) |
| K3 | **ALGORITHM** (the track) |
| K4 | **PRESETS** |
| K5..K8 | **KNOB 1..4** (the screen's four page knobs) |
| PATCH | HOME (held: the MENU) |
| PARA / CHORD / NOTE REPEAT | EDIT / ENV / LFO |
| SCALE / FX / GLOBE / ARP / SEQ | SCL / FX / GLO / ARP / SEQ |
| BT | SAVE (no Bluetooth on the SMK) |
| SEQ PLAY / SEQ REC | PLAY / REC |
| OCTAVE- / OCTAVE+ | OCT- / OCT+ (back / YES on action pages: EDIT 4's DO, CHOP, dialogs) |
| < / > | the page before / after |
| KNOB BANK | the pads **PLAY <-> STEPS** |
| FADER BANK | the faders **LEVEL -> PAN -> REVERB -> DELAY**, T1..T4, T5 / T6 window, pick-up |
| 37 keys | all through the FM-1's key path: the central 27 (F3..G5) are the FM-1's keys, the outer ten extra notes |
| 16 pads | PLAY: the FM-1's 16 white keys; STEPS: the page's 16 steps |
| PITCH / MOD wheels, SUSTAIN pedal | bend, CC1, sustain of the selected track |
| TRS MIDI OUT | MENU > CONTROL > MIDI OUT out of the jack too |

- **OCTAVE- + OCTAVE+ held 5 s: UBOOT** (as the FM-1's OCT- + OCT+); held at power-on: HARDWARE CALIBRATION.
  OCTAVE- + BT at power-on: MENU > PANEL A (as the FM-1's OCT- + SAVE).
- **The keys on EAR's engines**: on SAMPLER (PITCH) and GRAIN the outer ten play at the slot's root as the central 27
  do (`seq.c` kb_home, EAR's); on DRUM-S the central 27 play the kit as on the FM-1 and the outer ten a lane each.
- **The pads as the sampler's triggers (no new code)**: in PLAY the pads are the FM-1's white keys, so on a DRUM-S
  track pads 1..8 (the top row) are the kit's eight sounds (lanes 1..8, the kit A / B the KIT page picks) and 9..16
  the same eight again (DRUM-S's own key map), at the pad's velocity; on SAMPLER and GRAIN they are notes of the slot.
  STEPS writes and clears the steps of the page shown (a DRUM-S track: the lane picked), a pad held + K5..K8 a lock.
- Recording: EDIT 4 (REC) > DO as on the FM-1 (OCTAVE+ does it); SRC IN is the USB audio input (the SMK has no audio
  input of its own either).
- The screen still names the FM-1's controls (HOME, SCL, KNOB 1 ...).

## Samples on the SMK

**The factory samples** (16 slots and the factory banks, `tools/gen_ear_samples.py`) are in the app image, as on the
FM-1: they load at every power-on on the SMK, with or without the flash store.

**Recordings** go to the RAM arena (50 KB), as on the FM-1, and play from there.

**The default SMK build is RAM-only** (as JIANT FM's SMK build): the SMK's flash holds per-unit factory data
(USRTRIM, BTIF) that cannot be recreated, so the default build never erases or writes the flash
(`storage_hw.c` / `ota_hw.c` refuse at compile time; `smp_bank.c` has no bank). So **on the default SMK build, recorded
samples, songs, settings and user presets are lost at power-off.** DO > SAVE says `RAM ONLY: NOT KEPT`. CHOP, RESET and
everything else work on the arena as on the FM-1.

**With `FELUCCA_SMK_FLASH=1`** (only on the SMK's own flash part, JEDEC 0xEB6014; *untested on hardware*) the store is
on, in the SMK's windows (`firmware/hal/fm1_flash_map.h`, `firmware/src/smk_store.c`):

| range | JIANT EAR on the SMK |
|---|---|
| 0x00000-0x03FFF head | never written |
| 0x04000-0x92FFF app area | the update loader only |
| 0x93000-0x9CFFF app area's tail | the second code segment (in flash.bin, the update loader only) |
| 0x9D000-0xBAFFF store A (stock VM) | settings 0x9D000; the 4 project slots (songs 1..4) 0x9F000..0xA6FFF; user presets' FM6 patches 0xA7000; autosave 0xA9000; (0xAB000 spare); song index 0xAC000; song 5 0xAE000 / 0xBA000; **owner tag 0xAF000** `SMK37DATAJIANT-E`; user preset banks 0xB0000..0xB3FFF; songs 6..8 0xB4000..0xB9FFF |
| 0xBB000-0xBFFFF | M-UPGRADE staging, the update record at 0xBFF00 |
| 0xC0000-0xC1FFF BTIF, USRTRIM | **never** |
| 0xC2000-0xE9FFF store B (USRFLASH) | **the sample bank**: directory 0xC2000, data 0xC3000..0xE9FFF (**156 KiB**, the FM-1's 188 KiB: ~7.2 s of 8-bit at 22 kHz, ~11.6 s of ADPCM), played in place through the plain XIP window (from 0x9D000 on the SMK) |
| 0xEA000 | the stock USRFLASH end marker: erased once, whole, before the first write of the bank (the stock firmware then rebuilds its key mapping) |
| 0xEB000-0xF3FFF store C | spare (cleared with the store) |
| 0xF4000-0xFDFFF USR, 0xFE000, 0xFF000 key_mac | **never** |

The owner tag is EAR's own (`JIANT-E`): a store of JIANT FM on the SMK (`SMK37DATAJIANT`), of another port or of the
stock firmware is cleared at EAR's first boot (BTIF, USRTRIM, USR, key_mac and the head are outside every window), and
JIANT FM clears EAR's in turn: neither parses the other's formats. An intact stock key mapping in USRFLASH is kept until
the first SAVE of the samples. The guards are JIANT's SMK port's, unchanged: the RAM driver's independent
`FL_PROTECTED` net, the store's allow-list, the update loader's window, the board check on update packages.

## What is not on the SMK

- **Bluetooth MIDI** (no Bluetooth segment: its flash is the SMK's USRFLASH / USR).
- **USB HOST** (a USB-MIDI keyboard on the port: the keybed is the keyboard).
- **TRS MIDI IN** (PH8 is a key-matrix row); TRS MIDI OUT is new instead.
- **Keeping anything across power-off** in the default build (see above); the app's own M-UPGRADE entry also needs the
  flash store (install with the official updater / Studio).
- The FM-1's carbon-pill features: MENU > CONTROL > AFTERTOUCH and VEL LEARN, the velocity diagnostic (VELOCITY sets
  the keys' and pads' curve).
- The sample bank is 156 KiB, not 188 KiB (store B is the largest window the SMK leaves).
- As on JIANT FM's SMK build: the outer ten keys in SCENE and in step entry while stopped; the factory velocity curves
  from USRTRIM; a boot-stub rescue; SMK models in `tools/fm1_install.py`; an SMK mode of the browser emulator.

## Host tests

`tests/smk_tests.sh` (run by `tests/run_tests.sh` at its end, or alone):

- `tests/smk_flash_test.c`: the map and its guards (every protected sector, page and byte against every allow-list and
  the driver's net; straddling and wrapping ranges), **EAR's store table** (28 copies in store A, no overlaps, the tag,
  the sample bank = store B whole, in the plain window), and the store on a simulated SMK: first boot over another
  port's store and over **JIANT FM's**, every object saved and loaded, **the sample bank written whole**, the stock
  marker released exactly once, every forbidden erase / write refused, every protected byte unchanged.
- grep checks: the driver uses `FL_GUARD`; the default build is RAM-only (no sample bank), without Bluetooth; seq.c's
  key path holds 37 keys.
- `tests/smk_map_test.c`: the printed buttons and K1..K8; all 37 keys through the HAL and the key path; pads PLAY /
  STEPS; FADER BANK, the T5 / T6 window and the pick-up; wheels, pedal.
- `tests/smk_keys_test.c`: Melodee's keybed test on `hal/smk_input.h`.
- with the packages built: `tests/ota_test.c` (SMK: staging 0xBB000, the board check), `tests/smk_ldr_test.c` (the
  update loader on a simulated SMK, FM-1 and Bluetooth packages refused), `tests/smk_pkg_test.py` (identity
  `SMK-37 Pro_809` / `SMK-37 Elite_809`, flash.bin 0x9D000, the stock v016 region table, the second segment enciphered
  in its tail, no bt.bin / c2.bin entries).
- `tests/pool_align_test.py`: ui.c's `anim_st` (in gfx.c `dc_hash`) and EAR's sample arena (`smp_arena`, moved a word
  at a time) on 4 bytes in every linked image (d22cb236: the SMK crash after the splash; EAR already had `dc_hash`
  aligned since beta25, and no other word overlay in a narrower array was found).

## Credits

- **Rhythmer** by **Jazzy Rhythmer** (https://github.com/JazzyRhythmer/Rhythmer, GPL-3.0): the SMK-37 control layout
  (K1..K8, the buttons, KNOB BANK's PLAY / STEPS pads, FADER BANK's banks with the T5 / T6 window and pick-up, all 37 keys
  through the key path with the outer ten as extra notes) and the TRS MIDI OUT driver.
- **genkigenki** (M. Geisler, makkuro): the SMK-37 board layer (https://github.com/genkigenki/Felucca, branch `smk37`)
  that `hal/smk_input.h` is, via Melodee (Kerem Kilic, Ellic Studio), and the porting reference
  https://github.com/genkigenki/fm1-to-smk37 (the key matrix, encoders, pads, mux addresses, wheels, the TRS pin).
- **The JIANT SMK-37 port** (JIANT FM V10.8.92 + SMK, `docs/SMK37.md`): the flash map and guards, the RAM-only default,
  the store's owner tag, the second code segment in the app area's enciphered tail (8fe0cc29), the `dc_hash` alignment
  finding (d22cb236), the packages and the host tests, all carried over here.
- M-VAVE's open SMK firmware was used for hardware facts only; no M-VAVE binary is linked or copied.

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
| GLOBE | the setup page: K1 KEYS CH, K2 PADS CH, K3 KNOBS ABS / REL (two's complement), K4 PLAY REC +MMC / CC / +START, K5 VELOCITY, K6 PAD 1's note, K7 PRESS (the pads' pressure: OFF, POLY, CHAN), K8 PADS 1-8 the TOP or the LOW row |

A CC the host sends back for a knob or a fader moves the value shown, so an absolute knob goes on from where the DAW has
it; a note on the pads' channel lights its pad. *Untested on hardware*; the host test is JIANT FM's `tests/smk_ctl_test.c` (the same `smk_ctl.c`).

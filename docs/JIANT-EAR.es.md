# JIANT EAR — firmware basado en samples para el FM-1

Documento base para arrancar JIANT EAR desde JIANT FM. Todo lo que dice de memoria sale de **compilar la base real**
(no de estimaciones de memoria): `codex/v66-clean` @ `69068d4` = **V10.8.89 beta** (GLOBAL ENVELOPE), con
`./build.sh` y el toolchain JieLi, el 2026-12-06.

> Ojo: `main` tiene la fuente vieja (v0.9.18). La base de JIANT FM que se publica está en `codex/v66-clean`.
> JIANT EAR tiene que salir de ahí (`git switch -c ear/base origin/codex/v66-clean`).

---

## 0. Estado: la base de EAR ya está armada (2026-12-06)

Se sacaron **todos los motores** y **los dos generadores** (el de visuales y GEN). Queda lo estructural: los
secuenciadores, los FX y las páginas generales del sistema (HOME, SAVE, EDIT). Compila con `./build.sh` y pasa todos
los chequeos del build.

**Sale:**
- **Motores:** ANALOG, DIGITAL, PHASE, LOFI/MATH, FORMANT/VOICE (líricas y SING), WHEEL, DRUM-X, WEST, FM6 (núcleo,
  banco, editor de operadores, conversión FM4), ANIMAL, STRING, ADD, INPUT, WAVE (y sus wavetables de usuario),
  DRONE CLAY y MATH USER.
- **Generadores:** GEN (generador de canciones, TRACK GEN, DICE de song, GENERATE de SEQ EDIT, RESOUND).
- **Visuales:** los seres de HOME, las criaturas de los motores, HOME > VISUAL y las figuras del protector de
  pantalla.

**Queda:**
- **Secuenciador y canciones:** secuenciador de 64 pasos, componentes, EUCLID, FUGUE, ARP, SCENE, songs, JAM, TAKE,
  ARRANGE, PERFORM, PADS, SLICER y MSEQ.
- **Sonido sin motores:** todos los FX, la matriz de modulación, LFOs, envolventes, MACROS y LIFE.
- **Conexiones y sistema:** MIDI, USB audio (IN+OUT, STEMS, HOST), BLE MIDI, editor/Studio y actualizaciones.

**Motores en EAR:** los cuatro nuevos ya están construidos y suenan (ver §0.1).

**Lo que se conservó:**
- `ENG_DRUM` queda como **DRUM-S**, latente.
- El mapa de carriles, octavas y mutes del kit (`kit.c`) se mantiene, igual que la grilla de batería del
  secuenciador.
- El bus compartido de los motores (filtros de voz, `part_side_begin`) se movió a `bus.c`.

**Compatibilidad:** los proyectos de JIANT FM abren. Sus pistas pasan a SAMPLE y conservan secuencias, canciones,
FX y automatización. Los bloques de FM6, kit, líricas, CLAY y fórmulas se leen y se descartan. El formato en flash
no cambió.

**HOME:**
- ECOSYSTEM pasa a llamarse **TRACKS**: un anillo de nivel por pista, con su número, su motor y la etiqueta OTT.
  LIFE y MACROS siguen igual.
- BEING pasa a llamarse **TRACK**: el anillo grande de la pista, sus 4 knobs como órganos y el nombre del sonido.

**Otras pantallas:**
- SAVE y EDIT usan el mismo anillo.
- El protector de pantalla queda en negro.

### Memoria medida después de sacar todo

| Región | JIANT FM V10.8.89 | Base EAR | Ganado |
| --- | ---: | ---: | ---: |
| App (flash, XIP), libre | 8 208 B | **183 068 B** | +174 860 B |
| RAM `.data+.bss`, libre | 356 B | **26 740 B** | +26 384 B |
| POOL, sobrante | 8 192 B | **19 072 B** | +10 880 B |
| LOWBUF, libre | 100 B | 1 124 B | +1 024 B |
| Código en RAM, libre | 3 164 B | 4 516 B | +1 352 B |
| Segmento 2 (flash 0xC8000), usado | 32 688 B | **8 084 B** (2 de 8 sectores) | +24 604 B |
| Segmento Bluetooth (flash 0xEA000), usado | 73 692 B | **48 192 B** (12 de 18 sectores) | +25 500 B |

**Los 64 KB extra:**
- `0xD0000..0xD7FFF` (32 KB) ya está libre: no hay wavetables de usuario.
- El segmento 2 usa 8 KB. Si su código vuelve a la app (sobra lugar), quedan los **64 KB enteros** para el banco
  de samples.

**Flash de app:** quedan ~179 KB libres, contra los ~75 KB que pedía §5.3. Restando el código de los 4 motores y su
UI (~45 KB), quedan **~130 KB para samples de fábrica** compilados en la imagen (kits de DRUM-X renderizados
offline):
- ~6 s en ADPCM 4 bit a 44.1 kHz.
- ~12 s a 22.05 kHz.

Esto se suma a los escenarios de §5.1.

**RAM:**
- Los ~26 KB de `.data+.bss` alcanzan para el estado de EAR (slots, voces, nubes de granos).
- Los +10.9 KB del POOL se suman a la arena de grabación de §5.2.
- `comb_buf` no se usa más; liberarlo es el próximo paso de la arena.

**Pendiente:**
- Los tests de host de `tests/` (goldens de audio y tests de motores) siguen apuntando a los motores viejos y se
  rehacen con EAR.
- El layout del audio (`tools/audio_layout.txt`) se volvió a grabar para esta base (`FELUCCA_REPIN=1`).

## 0.1 Los motores nuevos (2026-12-06)

Cuatro motores, en el orden en que aparecen: **DRUM-S, SAMPLER, GRAIN, EXT**. Cada uno tiene 4 páginas de EDIT.
EDIT 4 es la misma en los cuatro: **REC**.

### Samples (formato revisado, ver §0.2)

- **Dos formatos, uno por slot:**
  - **8 bit µ-law** (G.711): un byte por muestra, unos 38 dB de señal/ruido parejos y lectura directa de cualquier muestra.
  - **ADPCM 4 bit:** bloques de 32 muestras (20 B), el doble de tiempo en los mismos bytes.
- **Frecuencia por slot:** 44.1, 22.05 u 11.025 kHz.
- **16 slots de fábrica** (135.6 KB en la imagen, `tools/gen_ear_samples.py`):
  - 1–8, el kit, en **8 bit**: KICK SNARE CLAP CHAT OHAT TOM RIM COWB.
  - 9–16: KEYS PAD BASS BELL AIR BREAK METAL en ADPCM, y VOX en 8 bit.
  - Un `assets/ear/NN.wav` reemplaza el slot NN.
  - El ADPCM de fábrica sale de un codificador que busca (índice inicial por bloque y una muestra de anticipación): da entre 2 y 9 dB más que el simple, con el mismo decodificador. El resultado se guarda en caché (`.stamp`), así que tarda unos 15 s sólo cuando cambia algo.
- **Arena de grabación:** 50 KB de RAM (50 940 B; eran 36 KB antes del song liviano, §0.3). Después de SAVE queda vacía otra vez.
  - En 8 bit: 1.16 s a 44 kHz, 2.3 s a 22 kHz (un compás entero hasta ~104 BPM), 4.6 s a 11 kHz.
  - En 4 bit: el doble.
- **Ring vivo:** 10 240 muestras a 22.05 kHz (≈ 0.46 s) en ADPCM. Es la fuente LIVE de GRAIN y de las voces de EXT.

### REC (EDIT 4 de cualquier motor)

- **SRC:** IN, MAIN o IN+MAIN. MAIN es el resample del main out.
- **BARS:** de 1 BEAT a 8 BAR.
- **RATE:** 44K 8B, **22K 8B** (por defecto), 11K 8B, 44K 4B, 22K 4B, 11K 4B.
  - Si lo pedido no entra en la arena se corta, con el aviso "CUT SHORT: TRY 4B OR 11K". Por ejemplo, 1 compás a 120 BPM en 22K 8B son 44 KB: ahora entra entero.
- **DO:**
  - **REC:** con el secuenciador andando arranca en el compás siguiente; parado, arranca enseguida.
  - **SAVE:** guarda las grabaciones en el banco de flash (sólo parado, porque borrar flash silencia el audio). Las guardadas pasan a sonar desde la flash y la arena se libera.
  - **RESET:** vuelve el slot a su sample de fábrica. Si el slot ya estaba guardado, vuelve a aparecer al encender, salvo que se haga SAVE después.
- **Slot destino:**
  - SAMPLER y GRAIN graban en su SLOT.
  - DRUM-S y EXT graban en su TARGET.
- **Banco en flash** (`smp_bank.c`): `0xA8000..0xD7FFF`, **192 KB** (antes del song liviano: `0xA0000..`, 224 KB; las songs 5–8 ocupan ahora `0xA0000..0xA7FFF`, §0.3).
  - El directorio está en `0xA8000` y los datos en `0xA9000..` (188 KB): ≈ 8.7 s en 8 bit a 22 kHz, ≈ 14 s en 4 bit (5 bits reales por muestra).
  - Un banco guardado por una versión anterior (en `0xA0000`) no se lee: la firma cambió a "EAR3".
  - Los slots guardados se reproducen **directo desde la flash**, por la ventana XIP sin cifrar (de `0x93000` para arriba). Así lo hacen Sloop y el SAMPLE viejo de JIANT, y no gasta RAM.
  - SAVE reescribe el banco:
    - borra el directorio primero, así que un corte de luz deja el banco vacío, nunca roto;
    - compacta los slots guardados hacia abajo, saltando los que se resetearon;
    - agrega las grabaciones de la arena que entren, sector por sector;
    - escribe el directorio al final, con CRC.
  - Al encender, si el CRC no coincide, el banco se ignora.
- **De dónde salió el lugar:**
  - Las songs 2 a 6 de JIANT FM (4 objetos cada una) eran `0xA0000..0xC7FFF`. Con el song liviano cada song es un objeto: las 8 songs entran en los 4 slots de proyecto de siempre más 4 objetos nuevos (§0.3).
  - Se apagó el **segundo segmento de código** (`FELUCCA_SEG2 0`): su código volvió a la app y su flash `0xC8000..0xCFFFF` es del banco. Las actualizaciones de EAR no traen `c2.bin`, así que el cargador no toca el banco.
  - `0xD0000..0xD7FFF` eran las wavetables de usuario.

### Los cuatro motores

- **DRUM-S** (batería de samples):
  - EDIT 1: KIT (A = slots 1–8 / B = 9–16), TUNE, DECAY, TONE.
  - EDIT 2: MORPH, BLEND (XFADE, LAYER, RING, VEL), DRIVE, FEEDBK.
  - EDIT 3: SPREAD, CHOKE (el hat cerrado corta al abierto), DESTROY, TARGET.
  - Los carriles y el mapa GM del secuenciador de batería son los de siempre.
  - Presets: KIT, TIGHT, MORPH, RING, VEL, CRUSH, METAL.
- **SAMPLER:**
  - EDIT 1: SLOT, START, LENGTH, MODE (ONE, GATE, LOOP, PING, REV, SLICE).
  - EDIT 2: TUNE ±24, FEEDBK (comb afinado a la nota), TONE, DESTROY.
  - EDIT 3: KEYS (PITCH, FIXED, SLOTS), SLICES, SPREAD, CHOKE.
  - Presets: KEYS, PAD, VOX, BASS, BELL, CHOP, LOFI, RESO, RESAMPLE.
- **GRAIN** (granular estéreo):
  - EDIT 1: SLOT (1–16 o LIVE), POS, SIZE, DENSITY.
  - EDIT 2: SPRAY, SPREAD (paneo por grano), DETUNE, REVERSE.
  - EDIT 3: TRAVEL (FWD, REV, PING, RAND, FREEZE), SPEED, REGION, WINDOW (HANN, TRI, PERC, SWELL).
  - 6 granos por voz, 4 voces.
  - Presets: CLOUD, SHIMMER, FREEZE, STRETCH, SCAN, SCATTER, LIVE.
- **EXT** (la entrada USB procesada adentro del FM-1):
  - EDIT 1: THRU, GAIN, FREEZE, WIDTH.
  - EDIT 2: FEEDBK, TONE, DESTROY, VOICES.
  - EDIT 3: SIZE, DELAY, KEYS, TARGET.
  - Las teclas tocan la entrada afinada a la nota: dos cabezas sobre el ring vivo. FREEZE congela el ring.
  - Presets: THRU, HARMONY, OCTAVER, FREEZE, RESO, CRUSH, WIDE.

**Pistas por defecto:** DRUM-S, SAMPLER BASS, SAMPLER, GRAIN, SAMPLER y EXT.

### Memoria con los motores (medida, `./build.sh`)

| Región | Usado | Libre |
| --- | ---: | ---: |
| App (flash, XIP) | 565 048 B (incluye 135.6 KB de samples y el código que era del segmento 2) | **19 288 B** |
| RAM `.data+.bss` | 90 492 B | 7 812 B |
| POOL (sobrante) | — | 8 576 B |
| Banco de samples (flash) | — | **224 KB** (220 KB de datos) |

**Costo:** la línea de delay bajó de 32 768 a 16 384 muestras (tiempo máximo: 0.37 s a tasa completa, 0.74 s a la mitad y 1.49 s a un cuarto), para dejar lugar a la
arena.

**Test de host:** `tests/ear_test.c` prueba el códec, los slots, todos los presets de los cuatro motores y el
grabador. Para correrlo:

```
cc -O1 -w -Ibuild/gen -Ifirmware/src -o build/host/ear_test tests/ear_test.c -lm && build/host/ear_test [DIR_WAV]
```

**Límites:**
- El ADPCM (lo tonal) es lo-fi.
- La arena para grabar es de 36 KB.
- EAR guarda una sola song.
- Todavía no hay STATES ni subida de WAV desde Studio.

## 0.2 Por qué 8 bit y 4 bit (comparación, 2026-12-06)

**Qué hacen otros:**

| Equipo | Formato | Memoria |
| --- | --- | --- |
| Sloop (el mismo FM-1) | IMA-ADPCM 4 bit, frecuencia por zona (22 kHz típico), leído directo de la flash | 4 slots de 80 KB (~7.4 s c/u a 22 kHz) |
| Korg Volca Sample 2 | 16 bit, 31.25 kHz | 8 MB |
| TE EP-133 K.O. II | 16 bit, 46 kHz | 64 MB |
| TE PO-33 K.O. | 8 bit, 23.5 kHz (una sola fuente) | 40 s |

Los equipos de 16 bit tienen megas. Con 1 MB de flash en total, la salida es comprimir, como las cajas de ritmo de los 80 con 8 bit logarítmico.

**Medido sobre los samples de fábrica** (señal/ruido en dB):

| Sample | ADPCM 4 (antes) | ADPCM 4 (codificador nuevo) | µ-law 8 bit |
| --- | ---: | ---: | ---: |
| hat cerrado | 11.5 | 17.1 | 37.9 |
| snare | 15.9 | 20.3 | 37.8 |
| VOX | 12.2 | 21.4 | 37.8 |
| kick | 30.4 | 47.4 | 37.8 |
| PAD | 22.6 | 30.9 | 37.7 |
| KEYS | 40.4 | 41.5 | 37.9 |

**Conclusión:**
- El ADPCM ensucia lo ruidoso y brillante: hats, snares, voces.
- El µ-law da ~38 dB parejos al doble de bytes. Por eso el kit va en 8 bit y lo tonal y largo en ADPCM.
- 16 bit no se justifica: con el doble que 8 bit, el banco entero serían ~5 s a 22 kHz.
- **Bloques de 64 muestras en el ADPCM:** se evaluó y se descartó. Ahorraría un 10 %, pero leer hacia atrás (REV, granos al revés) redecodifica desde la cabeza del bloque y duplicaría ese costo de CPU.

## 0.3 El song liviano (2026-12-06)

**Pedido:** "un song mode liviano que pueda secuenciar mutes y variaciones de forma liviana pero versátil, y alivianar el resto del sistema". Elegido: 8 songs, banco de 192 KB, SLOT por fila, y sacar JAM, TAKE, CLIPS, la cadena rápida y SONG REC.

### Qué es una song

- **Una song es UN proyecto:** los sonidos, los 64 pasos de cada pista, la automatización, los globales, más hasta 16 filas.
- **Las partes A–D son las cuatro páginas de 16 pasos** del editor de pasos. Una pista en la parte B toca sus pasos 17–32 en loop.
  - Si el LEN de la pista no llega a esa página, toca su patrón entero (un loop corto sigue debajo de todas las partes).
  - **ALL** es el patrón entero, como está editado.
- **Una fila** (ARRANGE) tiene su parte (A, B, C, D o ALL), sus compases (1–64) y su escena (mutes, grupos del DRUM, macros, efectos punch-in; KNOB 4 la guarda).
- **ARRANGE 2:** para la pista elegida, en la fila:
  - **PART:** otra parte que la de la fila (ROW = la de la fila; A–D; ALL).
  - **VAR:** MUTE, THIN, FILL, HALF, REV, SHIFT, OCT+, OCT-, VAR 1–4 (deterministas: misma fila, misma variación).
  - **SLOT:** el sample (SAMPLER, GRAIN) o el kit (DRUM-S) para esa fila; OWN = el de la pista. EXT no tiene.
- **END:** STOP, x2..x8, LOOP, como antes.

### Cómo se toca

- **PLAY en SONG:** las filas desde la elegida; cada una entra en la línea de compás, todas las pistas desde su paso 1.
- **Capa SAVE (en vivo):** F3–B3 = partes A–D en el compás siguiente (parado: enseguida); la parte que ya suena otra vez, o C4, = ALL. OCT+ guarda la song; OCT- = ALL.
- **Editar mientras suena una parte:** el editor muestra la parte en la página 1. Lo editado en una parte sin VAR vuelve a su página cuando cambia la parte o termina la song; lo editado sobre una parte con VAR es de la variación y se descarta. LEN no se edita mientras suena una parte.
- **Al terminar o parar la song** la música vuelve a ser la de antes, con las ediciones de las partes sin VAR incluidas, y los mutes de antes (las escenas no quedan pegadas).
- **Limitación:** la automatización sigue la posición del cabezal: en una parte, los pasos 1–16 de la automatización acompañan a los 16 pasos de la parte.

### Cómo funciona (por qué es liviano)

- **Nada se copia entero ni se pre-carga:** los pasos tal como se editaron quedan en `song_base` (NOINIT, 9.3 KB, en el lugar de los 4 slots de 15 KB). Lo que suena es la ventana de la parte, variada; la ISR la arma en la línea de compás (`song_play.c part_win`). Antes cada fila decodificaba un proyecto entero a un buffer de 11 KB en el main loop.
- **Guardar** toma la base (`song_main.c song_base_into`), no la ventana.
- **Flash:** cada song es un objeto. Songs 1–4 = los 4 slots de proyecto (`0x97000..0x9EFFF`), songs 5–8 = `0xA0000..0xA7FFF`. El índice (`0xD8000`) guarda filas, escenas, PART, VAR y ahora SLOT por pista (versión 5; las versiones 1–4 se leen con lo que les falta vacío).
- **Copia de seguridad del editor web:** ids 2–5 = songs 1–4, ids 40–43 = songs 5–8.

### Qué salió

- **JAM** (secuencia por pista con su CAMBIO), **TAKE** (la toma de JAM), **CLIPS**, la **cadena rápida** (varias partes tocadas en una sola pulsación de SAVE), **SONG REC**, y STORE/RECALL de secciones (SAVE + C4..F4).
- El guardado LOOP (KNOB 3 en NAME): con un objeto por song ya no tiene sentido.

### Números (medidos, `./build.sh`)

| | antes | ahora |
| --- | ---: | ---: |
| imagen (código + tablas) | 565 048 B | 556 400 B (−8.6 KB) |
| NOINIT del song | 15 360 B (4 slots) | 9 268 B (`song_base`) |
| arena de grabación | 36 860 B | 50 940 B |
| banco de samples | 224 KB | 192 KB |
| songs | 1 (4 secciones) | 8 |
| pool libre | 8 576 B | 8 576 B |
| LOWBUF | 31 644 B | 32 292 B de 32 768 |

- Salieron `sec_stage` (11 KB), `song_keep` (3.8 KB) y lo de JAM/CLIPS. `smp_live_buf` (6.4 KB) y `proj_wire_u` (3.8 KB) pasaron a LOWBUF; todo eso fue a la arena.
- Tests: `tests/ear_test.c` (song: ventana de parte, VAR, SLOT, devolución de ediciones, fin de song, parte en vivo y ALL; banco lleno: 8 tomas de 22 KB) y `tests/storage_test.c` (mapa de objetos).

## 0.4 Deformar samples, beta 1: SHAPE en DRUM-S (2026-12-06)

**Pedido:** la base de todo como en Visco: "poder deformar samples, resamplearlos, estirarlos, modularlos, morphearlos desde el espectro sonoro, transients". Plan aprobado en tres betas, dentro de DRUM-S (kit) y SAMPLER (tonal), sin un quinto motor:

- **Beta 1 (esta):** STRETCH, SHIFT y TRANS en DRUM-S, más el espectrograma en relieve.
- **Beta 2:** CONTRAST, DENSITY, MORPH A↔B espectral, VARIA/SEED (hecho: §0.6).
- **Beta 3:** lo mismo en SAMPLER (tonal), pulido, y los samples del usuario como kit de fábrica.

### Qué hay: la página EDIT 5 SHAPE

DRUM-S tiene una página nueva, **SHAPE**, entre MORPH y KIT 2. Las tres perillas valen para todo el kit, se pueden automatizar y modular (son parámetros de la pista) y se guardan con el proyecto.

| perilla | rango | qué hace |
| --- | --- | --- |
| **STRETCH** | −64..63 | El largo del cuerpo sin cambiar la altura: ×0.25 (−64) a ×4 (63); 0 = como está. |
| **SHIFT** | −24..+24 semitonos | La altura del cuerpo sin cambiar el largo. TUNE sigue siendo el resampleo de siempre (altura y largo juntos). |
| **TRANS** | −64..63 | Arriba: el cuerpo baja debajo del transitorio (hasta ×0.25), así que el ataque se despega. Abajo: el transitorio baja (−64: el golpe entra en fade). Nunca sube el volumen por encima del sample, así no satura. |

- **El transitorio se respeta.** Los primeros 10 ms de cada golpe suenan tal como están grabados. STRETCH y SHIFT sólo actúan sobre el cuerpo; así el ataque no se emborrona ni se desafina.
- **Con STRETCH y SHIFT en 0 los samples se leen exactamente como antes,** sin el costo de los granos.

### Cómo funciona

- **En tiempo real, sin render.** Cada voz lee su sample con dos granos de 23 ms (1024 muestras) desfasados medio grano, con ventana triangular: las dos ventanas suman siempre 1.
  - El grano lee a la velocidad de TUNE × SHIFT.
  - El tiempo avanza a la velocidad de TUNE ÷ STRETCH.
  - Cuando un grano termina, vuelve a empezar desde donde va el tiempo (`eng_drums.c ds_read`).
  - MORPH (el kit B) recibe el mismo tratamiento con sus propios granos.
- **No hay buffer de render.** Por eso no hizo falta tocar la arena de grabación ni esperar los 0.2 s que habíamos aceptado.
- **TRANS** usa una envolvente propia del golpe de unos 6 ms (`ear.c ear_trans`).

### El espectrograma en relieve

KIT, MORPH y SHAPE dibujan el espectro del sample del último pad tocado (`ui_lzedit.c graph_shape_lz`):

- **Ejes:** el tiempo va de izquierda a derecha. Las bandas van de atrás (graves) hacia adelante (agudos). La altura de cada celda es su nivel (48 dB a la vista).
- **Colores por capa:**
  - **naranja** = transitorio (los primeros 10 ms, o un salto de +6 dB);
  - **color del tema** = tonal (una banda 4.5 dB por encima de sus dos vecinas);
  - **gris** = ruido.
- **El dibujo ya muestra SHAPE aplicado:** STRETCH estira el cuerpo a lo ancho, SHIFT lo corre de banda, TRANS cambia la altura del transitorio o del cuerpo. Arriba a la derecha, el factor y los semitonos.
- **Una línea vertical por voz** que suena muestra dónde va el golpe.

**El análisis** (`ear_spec.c`):

- 32 momentos × 16 bandas (60 Hz–17 kHz), con Goertzel sobre ventanas Hann de 512 muestras.
- Se calcula de a un momento por vuelta del main loop (`smp_poll`), nunca en la ISR.
- Ocupa 560 B. Se rehace solo si cambia el slot, o si una grabación lo mueve o lo cambia.

### Números (medidos, `./build.sh`)

| | antes | beta 1 |
| --- | ---: | ---: |
| imagen | 556 400 B | 559 472 B (+3 KB) |
| RAM .data+.bss | 91 164 B | 94 844 B de 98 304 (+3.6 KB: 52 B más por voz × 48 voces, más el espectro) |
| pool libre | 8 576 B | 8 576 B |
| LOWBUF | 32 292 B | 32 292 B |
| costo de una voz con SHAPE | 1× | ~1.65× (medido en la PC: es una proporción, no un tiempo del FM-1) |

### Tests (`tests/ear_test.c test_shape`)

| prueba | resultado |
| --- | --- |
| STRETCH 63 | el bombo dura ×3.9 (311 → 1198 bloques de voz) |
| STRETCH −64 | el bombo dura ×0.27 (311 → 83 bloques de voz) |
| SHIFT +12 | el largo igual (552 → 552); los cruces por cero ×1.86 |
| SHIFT −12 | los cruces por cero ×0.58 |
| TRANS 63 | contraste ataque/cuerpo ×2.2 |
| TRANS −64 | contraste ataque/cuerpo ×0.3 |
| espectro | un seno de 1 kHz cae en la banda de 1 kHz y se marca tonal |

### Para probar en el FM-1

- **Cargar la beta:** `JIANT-EAR-beta1.fwsc`.
- **En una pista DRUM-S:**
  1. Entrar a EDIT, página SHAPE.
  2. Tocar un pad.
  3. Mover STRETCH, SHIFT y TRANS.
- **Qué me sirve saber:**
  - si se oye algún click o "flam" en los granos con SHIFT grande;
  - si el relieve se dibuja fluido mientras suena;
  - si con 6 pistas DRUM-S y SHAPE activo hay cortes de audio (la carga de CPU es lo que no puedo medir acá).

### Pendiente

- **Lo que no pude ver acá:** el render de pantallas del repo (`tests/ui_render.c`) no compila en la rama EAR (le faltan stubs de DRUM-X), así que la imagen del relieve que mandé es una vista previa hecha en la PC con los mismos datos y el mismo algoritmo, no una captura del firmware.
- **SAMPLER** (beta 3).
- **Valores por pad:** hoy SHAPE vale para todo el kit; por pad necesita lugar en el proyecto (los bytes `dx[8]` sin uso son candidatos).
- **TRANS desde otro slot** (el ataque de un sample sobre el cuerpo de otro): beta 2, junto al MORPH espectral.

## 0.5 Bancos de fábrica con tus samples: VIVO y DURO (2026-12-06)

Los 16 slots de fábrica salen de tu material, no de síntesis. Hay **dos bancos de 16**.

**Los mismos papeles en los mismos slots en los dos bancos.** KICK es siempre el 1, BASS el 12, LOOP el 15, etc. Así un
patrón o un preset funciona igual con cualquiera de los dos: es lo que los hace portables.

- **SAVE > TOOLS > BANK:** VIVO / DURO. Cambia al instante los slots que tienen el sample de fábrica. Un slot grabado (o
  guardado en el banco del usuario) **no se toca**.
- **Se guarda con la canción:** cada song recuerda su BANK. Una song vieja, o una en VIVO, no gasta bytes.

| slot | papel | VIVO (lo tocado) | DURO (lo máquina) |
| --- | --- | --- | --- |
| 1 | KICK | bombo MPC60 (nordelta) | bombo gabber (referencias) |
| 2 | SNARE | valve snare | caja breakcore (referencias) |
| 3 | CLAP | golpe de caja (nordelta) | caja de Mashin productora |
| 4 | CHAT | hats (samples) | hat de Mashin |
| 5 | OHAT | hat semi abierto | hat abierto de Mashin |
| 6 | TOM | teponaztli | tom de Mashin |
| 7 | RIM | click (nordelta) | click de Mashin |
| 8 | PERC | tambo | percusión IDM (referencias) |
| 9 | KEYS | nota de piano | stab de Mashin |
| 10 | PAD | pad del casio (11k) | el drone (referencias, 11k) |
| 11 | LEAD | guitarra con chorus | synth de nordelta |
| 12 | BASS | bajo del casio (11k) | bajo de Mashin (11k) |
| 13 | BELL | nota sintética | nota de Mashin |
| 14 | AIR | ruido del casio (11k) | aire del drone (11k) |
| 15 | LOOP | batería del casio, 2 tiempos a 129 BPM (11k) | breakcore, 2 tiempos a 161 BPM (11k) |
| 16 | FX | textura (banco samples) | ráfaga de ruido de Mashin |

### Qué había en los links y qué se usó

- **Usados:**
  - referencias.zip (gabber, breakcore, IDM, drone);
  - samples / samples-1, que son el mismo kit a 22k y a 44k (se usó el de 44k);
  - banco samples;
  - piano samples;
  - Mashin productora samples;
  - loop-casio stems.
- **Usados del todo:**
  - loop-nordelta: 9 stems de 2 minutos (bombo MPC60, caja, hats, synth, arpegio);
  - loops-piano: el mismo material en tres largos (se usó el más corto).
- **No son audio:**
  - jiant_design_pack (el diseño visual);
  - midi packs (15578 MIDI);
  - yuy0 orden (el proyecto BYT3).

### Cómo se procesaron

1. **Corte:**
   - Todo se pasó a 22.05 kHz mono.
   - Se cortaron onsets por flujo espectral (2474 candidatos nuevos, más los 983 de las referencias).
   - Un sample corto entra también entero.
   - Cada candidato se describe por bandas, centroide, pitch y ataque.
   - Se eligió por categoría, mirando la hoja de espectrogramas (los hats sin graves, los golpes limpios antes del
     siguiente).
2. **Afinado:** cada slot tonal (KEYS, PAD, LEAD, BASS, BELL, TOM) se remuestrea a su semitono más cercano (hasta 41
   cents de corrección), y su ROOT es esa nota. Así todos quedan afinados entre sí.
3. **Volumen:**
   - Los golpes, con el pico a -1 dB.
   - Los tonales a -14 dBFS RMS, los pads a -16 y los aires a -18, y nunca con el pico por encima de -1 dB.
   - Así ningún slot tapa a otro al cambiar de banco.
4. **Para el espacio:**
   - Se recorta el silencio al principio y al final, con fades.
   - Los golpes (KICK..OHAT, RIM) van en µ-law 8 bit a 22 kHz, por el ataque.
   - TOM, PERC, FX y los tonales van en ADPCM 4 bit a 22 kHz.
   - PAD, BASS, AIR y LOOP van en ADPCM a 11 kHz.
   - Los ADPCM se acortaron juntos hasta entrar en 150 KB, salvo los LOOP, que mantienen sus tiempos enteros.
5. **Total:** 32 slots, 153600 B (12 µ-law, 20 ADPCM). El peor error de codificación es -31.8 dBFS.
6. **Rehacerlos:**
   - Las fuentes procesadas van en `assets/ear/bankN/KK.wav`.
   - La lista va en `assets/ear/banks.txt`: `bank N NOMBRE`, y por slot `B K NOMBRE SH ROOT U|A  # de dónde salió`.
   - `tools/gen_ear_samples.py` los codifica en el build. Si no hay `banks.txt`, vuelve el banco sintético.

### Números (medidos, `./build.sh`)

| | antes | con los 2 bancos |
| --- | --- | --- |
| imagen | 559472 B | 578168 B de 584336 (6168 B libres) |
| RAM .data+.bss | 94844 B | 94876 B (+32: el banco elegido) |
| pool spare | 8576 B | 8576 B |

Un tercer banco no entra en la imagen sin sacar algo (ver la lista de aligeramiento).

### Tests (`tests/ear_test.c test_ebank`)

Comprueban:

- el banco 1 al encender;
- BANK 2 cambia los slots de fábrica;
- el slot grabado se queda;
- volver al banco 1;
- que en todos los bancos los golpes (KICK..OHAT, RIM) estén en µ-law.

Todos los presets de los motores suenan con los dos bancos. CHOP del SAMPLER corta el slot 15: por eso el LOOP tiene que
ser denso, y el ritmo de teponaztli quedó afuera.

La ida y vuelta de la song (`'E' 'B'`) se revisó a mano: `project_test` no compila en esta rama desde antes.

## 0.6 Deformar samples, beta 2: T.SRC, SPEC y TEXTURE en DRUM-S (2026-12-06)

Sigue el plan de §0.4. Todo vale para el kit entero, se automatiza, se modula y se guarda con el proyecto, como SHAPE.

### Qué hay

| dónde | perilla | rango | qué hace |
| --- | --- | --- | --- |
| EDIT 5 SHAPE, 4ª | **T.SRC** | OFF, 1..16 | Los primeros 10 ms salen de otro slot, y el cuerpo propio del golpe entra en fundido (el click de un bombo sobre un pad, el golpe de una caja sobre un tom). Usa la afinación del golpe. |
| EDIT 2 MORPH, BLEND | **SPEC** | (5º modo) | MORPH pasa de A a B banda por banda, primero los graves (cortes en 200 Hz, 1 kHz y 5 kHz). Al 25 % los graves ya son de B y los agudos siguen siendo de A; al 100 % es B. |
| EDIT 6 TEXTURE, 1ª | **CONTRAST** | −64..63 | Arriba: las partes bajas de cada golpe bajan (en 63 el nivel va al cubo: seco, con gate). Abajo: suben, hasta ×8, sin pasar nunca el pico del golpe (la cola se sostiene). |
| EDIT 6 TEXTURE, 2ª | **DENSITY** | −64..63 | El largo de los granos: arriba 512, 256 y 128 muestras (una nube densa); abajo 2048 (borroso). Prende los granos con un poco de dispersión aunque STRETCH y SHIFT estén en 0. |
| EDIT 6 TEXTURE, 3ª | **VARIA** | −64..63 | Cada golpe con su propia altura (± 1 semitono) y su nivel (hasta −6 dB), y los granos dispersos. Arriba: cambia en cada golpe. **Abajo: queda fija por paso**, así que cada paso del patrón tiene su variación y suena igual en cada vuelta (es la "semilla"). |
| EDIT 6 TEXTURE, 4ª | FILTER | −64..63 | El ENV del kit sobre el filtro de la parte: el mismo control que ENV DEST › FILTER, que en DRUM-S vive acá. |

### Dónde se guardan (no había lugar para parámetros nuevos)

- **El límite:** la lista de parámetros de pista está en su máximo (123), porque los ids de OTT van justo después y los ids
  tienen 7 bits. No se podían agregar parámetros.
- **Lo que se reusó:**
  - **T.SRC** usa el lugar de DRIFT, que era de ANALOG y no existe en EAR. `voice.c` no lo lee en ningún motor de EAR.
  - **CONTRAST, DENSITY y VARIA** usan los lugares de ENV DEST › PITCH, SHAPE y LOOP. En DRUM-S no hacían nada, porque
    tiene envolvente propia. Por eso en DRUM-S la página ENV DEST se esconde y su FILTER pasa a TEXTURE.
- **Al cargar otro motor o preset,** esos lugares vuelven a 0 como siempre. Un proyecto viejo los tiene en 0 (o 127 en
  DRIFT, que queda fuera de rango y va a OFF), así que suena igual que antes.

### Cómo funciona (`eng_drums.c`)

- **T.SRC:** lee el otro slot con el lector del segundo grano, que no se usa hasta que terminan los 10 ms del ataque.
  Cruza linealmente del ataque prestado al golpe propio.
- **SPEC:** filtra la diferencia B − A con tres pasabajos de un polo, una sola vez, no A y B por separado. Cada banda
  recibe su parte de MORPH.
- **CONTRAST:** un seguidor de nivel por voz (sube rápido y baja en unos 12 ms) contra el máximo del golpe. La ganancia
  se calcula una vez por bloque y se rampa, sin divisiones por muestra.
- **DENSITY:** los granos tienen largos en potencias de dos, así las dos ventanas triangulares siguen sumando 1.
- **VARIA hacia abajo:** un hash del paso que suena, el carril y la parte; no usa el azar del motor.

### Números (medidos, `./build.sh`)

| | beta 1 + bancos | beta 2 |
| --- | ---: | ---: |
| imagen | 578 168 B | 579 568 B de 584 336 (4 768 B libres) |
| RAM .data+.bss | 94 876 B | 96 556 B de 98 304 (+1.7 KB: 36 B más por voz × 48) |
| pool libre | 8 576 B | 8 576 B |
| una voz con todo encendido (SPEC con MORPH 50 %, CONTRAST, DENSITY, VARIA, T.SRC, STRETCH) | 1× | ~3.3× en la PC (una proporción: leer A y B ya duplica, como XFADE) |

### Tests (`tests/ear_test.c test_shape2`)

| prueba | resultado |
| --- | --- |
| T.SRC 3 sobre el bombo | los primeros 3 ms son del clap (error 0.0007 contra 0.0063 del bombo); el cuerpo es el del bombo (0.2 %) |
| SPEC al 25 % | bajo 120 Hz es B (error 0.0016 contra 0.025 de A); sobre 6 kHz es A |
| CONTRAST | cola / ataque: 0.59 → 0.29 (63), 1.03 (−64) |
| DENSITY 63 | el cuerpo cambia (12 % de su energía), el nivel se mantiene, el ataque queda igual |
| VARIA | +63: dos golpes distintos; −64: el mismo paso igual, otro paso distinto |

### Para probar en el FM-1

- **T.SRC:** en una pista DRUM-S, SHAPE › T.SRC en 3 (el CLAP del banco) y tocar el KICK.
- **SPEC:** MORPH › BLEND en SPEC y mover MORPH despacio: se oye cómo cambian primero los graves.
- **VARIA:** TEXTURE › VARIA en −40 con un patrón de hats: cada paso tiene su carácter, y se repite en cada vuelta.
- **Qué me sirve saber:** si hay cortes de audio con varias pistas DRUM-S y todo encendido. La CPU es lo que no puedo
  medir acá.

### Pendiente

- **Beta 3:** lo mismo en SAMPLER (tonal).
- **Valores por pad:** hoy todo vale para el kit entero.

## 0.7 Sacarle más a pocos samples, beta 3a: GRAIN OSC y XFADE en SAMPLER (2026-12-06)

Con pocos samples en el equipo, la idea es que un mismo sample pueda dar sonidos muy distintos. Esta beta agrega
dos herramientas para eso.

### GRAIN: PLAY OSC (EDIT 5 "OSC": PLAY, FORMANT)

En modo OSC, la nube de granos funciona como un oscilador:

- **Altura:** arranca un grano en cada período de la nota tocada, con la fase exacta. La altura es siempre la de la
  tecla, sin importar qué sample se use.
- **SIZE:** cada grano dura de 1 a 6 períodos. Con 1 es un pulso con huecos y suena "buzz". Con 2 o más los granos se
  superponen y suena liso.
- **FORMANT:** la velocidad a la que cada grano lee el sample, en ±24 semitonos. Cambia el color (el formante) pero no
  la altura.
- **POS, TRAVEL, SPEED y REGION:** recorren el sample como si fuera un wavetable. Así un loop de batería, una voz o un
  pad se vuelven un sinte afinado.
- **SPRAY, DETUNE, REVERSE y SPREAD:** ensucian el sonido grano por grano.

Presets nuevos:

- **OSC:** un PAD congelado.
- **SCANWAV:** recorre el PAD de ida y vuelta.
- **VOXSYN:** mono, con FORMANT en +5.

### SAMPLER: XFADE (EDIT 5 "LOOP")

En MODE LOOP, el final del loop se funde con su comienzo (equal power), hasta la mitad de la región. Así cualquier
pedazo de un sample loopea sin click:

- **Primera vuelta:** suena desde START.
- **Vueltas siguientes:** arrancan en START + el largo del fundido, porque esa parte ya sonó dentro del fundido.

El default es 20 (≈ 8 % de la región).

### Medido (tests/ear_test.c test_osc)

- **Altura en OSC:** períodos de 337, 169 y 84 frames en C3, C4 y C5. El teórico de C4 es 168.6.
- **FORMANT +12:** el centroide espectral sube de 495 a 2838 Hz y el período no cambia (169).
- **XFADE:** con un seno grabado por la entrada y una región corta en LOOP, el peor salto (segunda diferencia sobre
  la media) baja de 112× sin XFADE a 4.8× con XFADE 127.
- **Presets:** los 10 de GRAIN y los 8 de SAMPLER suenan, no clipean y sus voces terminan.

Sin parámetros nuevos de pista: PLAY, FORMANT y XFADE reusan slots de extras (EAR_X 8 y 9), igual que la beta 2.

**Imagen:** 580300 B de 584336 (quedan 4036 B). La RAM no cambia (96556 B de 98304).

**Sigue:** SHAPE/TEXTURE en SAMPLER y GRAIN, y GRAIN morph entre dos slots. Ambos necesitan que elijas qué alivianar.

## 0.8 Lugar sin sacar workflow: lo heredado de JIANT FM (2026-12-06)

EUCLID (con su generador de melodías), FUGUE y SCENE quedan como estaban. El lugar sale de lo que EAR arrastraba de FM.

- **Editor web a la memoria del Bluetooth:** el código frío del editor (lo que antes iba al segundo segmento, apagado en
  EAR) vive en la zona de flash del Bluetooth, detrás del mismo chequeo `bt_hw_seg()`. El build sigue verificando que
  solo se llame detrás de ese chequeo (`tools/build.py c2_check`, entre `_c2bt_start` y `_c2bt_end`). 8 KB de imagen.
- **RAM que no se usaba (7 KB):** el envío por bus de DRUM-X en `dx_core`, el estado de voz completo de la entrada THRU
  de EXT (ahora solo TONE/DESTROY, `ear_td_t`) y los granos de GRAIN reservados para 8 voces (usa 4).
- **Bug:** las rutas a CUT (matriz, LIFE, capa de FX) no hacían nada en SAMPLER. Ahora van al FILTER de la pista en los
  cuatro motores.
- **Reverb: queda una sola, SPACE** (la ROOM de antes, renombrada). Salen SPRING, SHIMMER, RESO y CLOUD. Un proyecto
  viejo con cualquiera de ellas carga y suena con SPACE; si PRE/DAMP tenían AIR, PITCH o FOLLOW, vuelven a los valores de
  SPACE. LOAD ECO, que usaba SPRING, ahora usa SPACE. Se liberan 16 KB del pool (la línea de CLOUD). Más adelante: hacer
  SPACE más versátil.

- **Arranque:** en lugar de la firma "jiant fm", la pluma dibuja una cóclea (espiral calculada, sin puntos guardados) que
  gira mientras se escribe, y abajo "JIANT EAR". ABOUT también dice JIANT EAR.
- **Los 16 KB de pool que dejó CLOUD quedan reservados para SPACE** (reflexiones, pre-delay más largo o una segunda
  línea), no para la arena de grabación: ahí serían solo ~0.37 s más.

| | antes (beta 3a) | ahora |
|---|---:|---:|
| Imagen libre | 4.3 KB | 20.6 KB |
| RAM principal libre | 1.7 KB | 9.3 KB |
| Pool sobrante | 8.6 KB | 26.6 KB |
| Código en RAM libre | 4.6 KB | 7.7 KB |

## 1. La idea en una línea

Un FM-1 que **escucha**: graba por la entrada USB que ya existe (IN+OUT desde la compu o el teléfono, o una
interfaz en HOST), graba su propio main out y sus pistas, y todo lo que suena son samples: **DRUM-S**, **GRAIN**,
**SAMPLER** y la entrada externa procesada y re-sampleada adentro del FM-1.

## 2. Lo que la base ya trae (y se reutiliza)

| Pieza | Dónde | Para EAR |
| --- | --- | --- |
| Entrada USB IN+OUT (UAC1 estéreo 16 bit, 44.1/48 kHz) | `usb.c` `uac_in_fill`, ring `ui_ring` | fuente de grabación |
| Interfaz de audio USB en HOST (UM2, UCA, OP-Z a 48k) | `usb_host.c`, `uh_aud_on` | fuente de grabación |
| Motor INPUT (IN1/IN2/1+2/STEREO, GATE, BITS, RATE, KEYS, RING) | `eng_input.c` | motor 4 (procesamiento externo) |
| MOD SRC FOLLOW (envolvente de la entrada) | `mod.c MS_FOLLOW` | modulación por la entrada |
| Stems por USB (las 6 pistas + FX aparte) | `usb.c` STEMS | fuentes de resampleo T1..T6 |
| DRUM-X (8 carriles sintetizados, A/B + MORPH, X-MOD) | `eng_drum.c`, `drumx_voice.c` | cuerpo sintético de DRUM-S |
| SLICER STUT (graba 371 ms del bus y repite) | `slicer.c`, `sl_buf` 32 KB | se fusiona con el buffer de EAR |
| Secuenciador 64 pasos, componentes, songs, perform, FX | todo | se mantiene igual |
| **Implementación de referencia de los 3 motores de sample** (float, CPU grande) | `smp_slots.c`, `eng_sample.c`, `eng_grain.c`, `drum_smp.c` (rama `main`, `FELUCCA_HOST_POWER`, usados por el plugin JUCE y el MPC) | se portan a punto fijo para el FM-1 |

Esto último es clave: **los parámetros, modos y comportamiento de SAMPLE, GRAIN y la capa de samples de DRUM-X ya
están diseñados y probados** en los ports (`ports/juce-plugin`, `ports/mpc-sample`). EAR no los inventa: los
baja al FM-1 (enteros/Q15, buffers chicos, lectura de flash).

## 3. Memoria hoy (V10.8.89, medida)

Salida de `tools/build.py` de la base:

| Región | Usado | Total | Libre |
| --- | ---: | ---: | ---: |
| App (flash, XIP) | 576 128 B | 584 336 B | **8 208 B** |
| RAM principal `.data+.bss` | 97 948 B | 98 304 B | **356 B** |
| POOL (buffers grandes) | 294 376 B | — | **8 192 B** (el mínimo que exige el build) |
| LOWBUF | 32 668 B | 32 768 B | 100 B |
| Código en RAM | 39 332 B | 42 496 B | 3 164 B |
| Segmento 2 de código (flash 0xC8000) | 32 688 B | 32 768 B | 80 B |
| Segmento Bluetooth (flash 0xEA000) | 73 692 B | 73 728 B | 36 B |

**JIANT FM está lleno.** EAR no entra encima de FM: tiene que **sacar motores de síntesis** para hacer lugar.

Lo más grande del POOL hoy: canvas de gráficos `cv_px` 72 000 B · línea de delay 65 536 B · reverb CLOUD/SHIMMER
32 768 B · SLICER `sl_buf` 32 768 B · `proj_scratch` 13 020 B · `comb_buf` (STRING/WAVE) 12 288 B · combs de reverb
10 240 B · ring USB 8 192 B · tabla del resampler USB 7 680 B.

## 4. Los 64 KB extra

Son **los 64 KiB de flash `0xC8000..0xD7FFF` (`FL_SAMPLES`)**, reservados desde V10.6p para *"el banco de samples
de la batería"* (los sectores de las songs 7 y 8). Nunca se llegaron a usar para samples:

- `0xC8000..0xCFFFF` (32 KB): hoy es el **segundo segmento de código** (`seg2.c`, 38 funciones frías de la UI).
- `0xD0000..0xD7FFF` (32 KB): hoy son las **wavetables de usuario** del motor WAVE (`editor_wt.c`, `OBJ_WTDIR`).

En EAR se recuperan los dos: WAVE no está, y esas 32 KB de código vuelven a la app (hay lugar al sacar motores,
ver §6). Resultado: **un banco de samples de 64 KB, exacto, alineado a 16 sectores**, que ya está fuera de los
objetos de proyecto (`storage.c` lo tiene asegurado con `_Static_assert`).

Se **leen en el lugar** por la ventana XIP plana (como hacía el SAMPLE viejo con sus 123 KB): reproducir desde
flash no gasta RAM.

## 5. Espacio para samples

### 5.1 Flash (samples guardados)

| Escenario | Qué se libera | Bytes |
| --- | --- | ---: |
| **A. Base** | el banco de 64 KB | 65 536 |
| **B. Recomendado** | A + las songs 2..6 (`0xA0000..0xC7FFF`): EAR guarda **1 song** (sus 4 secciones son los 4 slots de proyecto) | 229 376 |
| **C. Máximo** | B + segmento Bluetooth (`0xEA000..0xFBFFF`, se pierde BLE MIDI / SWARM / AIR) | 303 104 |

Segundos de audio **mono** (estéreo: la mitad):

| Formato | B/s | A · 64 KB | B · 224 KB | C · 296 KB |
| --- | ---: | ---: | ---: | ---: |
| PCM 16 bit · 44.1 kHz | 88 200 | 0.74 s | 2.6 s | 3.4 s |
| PCM 16 bit · 22.05 kHz | 44 100 | 1.5 s | 5.2 s | 6.9 s |
| **IMA-ADPCM 4 bit · 44.1 kHz** | 22 050 | **3.0 s** | **10.4 s** | **13.7 s** |
| IMA-ADPCM 4 bit · 22.05 kHz | 11 025 | 5.9 s | 20.8 s | 27.5 s |

Propuesta: **ADPCM 4 bit por bloques de 256 muestras** (cada bloque lleva su predictor y su índice, 4 bytes →
+1.6 %). Decodificar cuesta unas pocas instrucciones por muestra y cada bloque se puede abrir suelto, así que hay
acceso aleatorio para slices y granos. Para golpes cortos (kicks, hats), PCM 16 bit a 44.1 kHz es opción por slot.

Con el escenario B y ADPCM 44.1 kHz: **10 s de samples guardados** = un kit de 8 golpes de ~0.4 s + 6 s para loops,
texturas y GRAIN.

### 5.2 RAM (grabar, resamplear, granular en vivo)

Grabar **no puede ir directo a flash**: borrar un sector tarda decenas de ms con las interrupciones apagadas y el
audio en silencio (`storage_hw.c st_erase → audio_silence`). Entonces EAR graba en una **ARENA de RAM** y después
**guarda** a flash como se guarda un proyecto (un silencio corto, a pedido: ~1 s para 64 KB).

De dónde sale la arena (POOL):

| Fuente | Bytes |
| --- | ---: |
| `sl_buf` del SLICER (se fusiona: el SLICER la pide prestada, como ya hace `perform.c`) | 32 768 |
| `comb_buf` (STRING y WAVE no están) | 12 288 |
| `upf` (patches FM6 de usuario) | 3 728 |
| líricas/SING (`lyb_ph`, `lyc`, `lyb_at`, `lyr_txt`) | 4 366 |
| **Arena básica** | **~48 KB** |
| canvas `cv_px` de 240×150 a 240×80 (la UI de EAR es de forma de onda, no necesita 150 filas) | +33 600 → **~80 KB** |
| modo "FX CORTO": la línea de delay de 64 KB a 32 KB (tiempos máximos a la mitad) | +32 768 → **~112 KB** |

| Arena | PCM 44.1k | PCM 22.05k | ADPCM 44.1k | ADPCM 22.05k |
| --- | ---: | ---: | ---: | ---: |
| 48 KB | 0.56 s | 1.1 s | 2.2 s | 4.5 s |
| **80 KB** | 0.93 s | 1.9 s | **3.7 s** | 7.4 s |
| 112 KB | 1.3 s | 2.6 s | 5.2 s | 10.4 s |

RAM principal: al sacar FM6, WHEEL, FORMANT/SING (`fm6_note` 6.5 KB, `drw_v`+`drw_t` 5.1 KB, `fm6_eff`,
`fm6_bus_c`, `fm6_patch`, `fm6_own`, `form_st`, `sing`...) quedan **~17 KB** para el estado de EAR (tabla de slots,
voces de sampler, nubes de granos, carriles de DRUM-S).

### 5.3 Flash de código

Sacar ANALOG, WEST, STRING, ADD, PHASE, WHEEL, LOFI, ANIMAL, WAVE (+tablas), FM6 (+editor, banco), FORMANT/SING,
CLAY libera **~90 KB como mínimo** (lo que se puede atribuir por símbolo; las tablas de presets dan más). Contra eso:

| EAR necesita | aprox. |
| --- | ---: |
| las 32 KB de `seg2` que vuelven a la app | 32 KB |
| SAMPLER + GRAIN + DRUM-S + slots/arena/ADPCM/grabador | ~25 KB |
| UI: forma de onda, recorte, slices, browser de slots | ~15–20 KB |
| **Total** | **~75 KB** |

Entra, con margen. El GENERADOR (~43 KB) se puede quedar (genera patrones para DRUM-S) o salir si hace falta lugar.

## 6. Qué se queda y qué sale

**Se queda:** secuenciador, songs (1 con 4 secciones en el escenario B), perform, SLICER, FX (delay, reverbs,
chorus, DIST, filtros), matriz de modulación, MIDI USB/TRS, USB audio (IN+OUT, STEMS, HOST), INPUT, DRUM-X (como
cuerpo de DRUM-S), NOISE (barato, útil para resamplear), editor/Studio, actualizaciones.

> (2026-12-06) Decidido después: salen **todos**, también DRUM-X e INPUT y los generadores (ver §0). La entrada
> USB queda sólo como fuente de grabación; los kits de DRUM-X se renderizan offline como samples de fábrica.

**Sale:** ANALOG, WEST, STRING, ADD, PHASE, WHEEL, LOFI, ANIMAL, WAVE, FM6, FORMANT/SING, CLAY. Un proyecto de JIANT
FM que use uno de esos motores carga en EAR con ese track en SAMPLER vacío (mismo mecanismo que `eng_gone`).

## 7. Los cuatro motores

### 7.1 DRUM-S — batería de samples (resample, feedback, morph, kit)

Base: `drum_smp.c` (la capa de samples de DRUM-X de los ports) + DRUM-X.

- **Kit**: 8 carriles (KICK SNARE CLAP HAT CL HAT OP TOM RIM BELL), cada uno un slot o un slice de un slot. MAP:
  SLOTS / LANES (un slot cortado en 8) / KEYS (cortado en 16, mapa GM).
- **MORPH** sintético ↔ sample por carril (SMORPH) y modos BLEND: XFADE, S>B (transitorio sintético sobre cuerpo
  sampleado), B>S, FOLW (el sample sigue la envolvente del sintetizador), RING. Además **A/B de samples**: cada
  carril con dos samples y MORPH entre ellos (como las dos patches de DRUM-X).
- **RESAMPLE**: "convertir DRUM-X en una batería a samples". RENDER KIT renderiza cada carril sintetizado (con su
  MORPH, X-MOD, FOLD, DRV) a un sample en la arena; el kit queda 100 % sampleado y se guarda en el banco. También
  resamplear el bus de la batería con sus FX.
- **FEEDBACK**: un comb afinado a la nota dentro del carril (FEEDBK/TONE, como SAMPLE) y **DESTROY**: la salida del
  carril vuelve a escribir sobre la copia de trabajo en la arena (cada golpe lo gasta; el original en flash no se
  toca).
- Velocity layer (slot + 8 con velocidad ≥ 100), choke de hats, CHANCE, ratchets y TOUCH del secuenciador como hoy.

### 7.2 GRAIN — síntesis granular completa

Base: `eng_grain.c`.

- Fuente: un slot, **IN** (la entrada USB en vivo) o **MST** (el main out: delay granular y freeze de lo que suena),
  sobre un ring vivo en la arena.
- POS, SCAN (bipolar), SIZE 5–500 ms, DENSITY 1–200/s, SPRAY, SPREAD (detune aleatorio, QUANT oct/5ª), REVERSE.
- **Recorridos** (TRAVEL): FWD, REV, PING, RAND, STRETCH (time-stretch con la altura de la tecla), FREEZE, KEY (la
  nota elige el lugar), REGION.
- **Estéreo**: WIDTH (paneo por grano), y modulación estéreo: LFO/ENV/matriz sobre POS, SIZE, DENSITY, WIDTH; un
  modo que desfasa la modulación entre L y R.
- FEEDBACK con SHIMMER (+OCT, +5TH, −OCT, +2OCT) y DAMP; ventanas HANN, TRI, FLAT, PERC, SWELL.
- Límites del FM-1: **una nube por track, 24–32 granos compartidos** entre sus voces (el port tiene 48 por voz,
  impagable acá); los granos leen **de RAM** (ver §8); la línea de feedback de 0.5 s a 22 kHz se comparte con la
  arena.

### 7.3 SAMPLER — teclas, estados y resample del main out

Base: `eng_sample.c`.

- Teclas: cromático desde C4 (TUNE ±24) o **un slice por tecla** (SLICES 2..64), o un slot por tecla.
- Modos ONE, GATE, LOOP, PING, REV, SLICE, SCRUB, TAPE; TRIG NORM, CHOKE, RATCH, RAND, ROUND (round robin), VEL,
  LEGATO, CHANCE.
- **REC**: OFF / IN / MST / T1..T6 × 1, 2, 4, 8 compases o H (hasta soltar). Armado, graba desde el compás
  siguiente a la arena y el slot pasa a tocar eso. **Resample del main out** = REC MST.
- **Estados**: un STATE guarda los parámetros de los 6 tracks + qué slot/región toca cada uno (no el audio: el audio
  va al banco). 8 estados por proyecto, recall en las teclas en PERFORM (cuantizado al compás), y se guardan con el
  proyecto.

### 7.4 EXT — procesamiento externo y resampleo dentro del FM-1

Base: INPUT (`eng_input.c`), que ya existe.

- La entrada USB pasa por la cadena completa del track (FILTER, DIST, sends, matriz, SLICER) y por los FX.
- **RESAMPLE IN**: REC desde la entrada **procesada** (post track) o cruda, al compás, a un slot → ese slot se toca
  en SAMPLER, GRAIN o como carril de DRUM-S.
- Loop de resampleo: tocar un slot por EXT/FX y volver a grabarlo encima (con DESTROY/feedback) — la "degradación"
  como herramienta.
- FOLLOW como fuente de modulación (ya existe): la entrada mueve el granulador o el MORPH de la batería.

## 8. Restricciones del hardware que definen el diseño

1. **Escribir flash silencia el audio.** Grabación siempre a RAM; GUARDAR a flash es una acción explícita (como
   guardar un proyecto), con un silencio corto. El banco usa sectores A/B o un directorio con registro de commit, como
   los objetos de `storage.c`, para que un corte de luz no rompa los samples.
2. **La flash se lee por la misma caché que el código (XIP).** Una voz de sampler leyendo en orden está bien; 32
   granos saltando por la flash ensucian la caché de instrucciones y la CPU de todo el sonido sube. Por eso GRAIN lee
   de RAM: copia la región del slot a la arena al elegirlo (o usa el ring vivo).
3. **El POOL tiene que conservar 8 KB libres** (`tools/build.py` falla si no). La arena se dimensiona para eso.
4. **Resampleo de USB a 48 kHz** ya lo hace el segundo núcleo (`uac_rs_run`); la arena graba a 44.1 kHz siempre.
5. **Desgaste de flash**: 100 000 borrados por sector; guardar a pedido (nunca autoguardado del audio) lo deja lejos.

## 9. Transferir samples desde la compu

Además de grabar por USB audio, se puede subir WAV desde JIANT Studio por el mismo canal de SysEx que usa el editor
(el protocolo de transferencia ya existe para proyectos y wavetables: `editor_wt.c`, `web/emu/transfer.js`). Studio
convierte a ADPCM/22 kHz/mono en el navegador. Es lento (~unos KB/s) pero sirve para kits.

## 10. Plan de trabajo

1. **Rama `ear/base`** desde `codex/v66-clean`. Identidad nueva (nombre, versión `EAR 0.1`, splash). Compila igual.
2. **Hacer lugar**: sacar los motores de §6, volver `seg2` a la app, quitar WAVE y sus wavetables, songs 2..6 fuera.
   Golden y CPU tests reescritos para lo que queda. Medir de nuevo.
3. **Banco y arena**: `ear_bank.c` (directorio de slots en flash `0xC8000..`, ADPCM, guardado A/B), `ear_arena.c`
   (RAM, grabador, ring vivo). Tests de host contra la NOR simulada (como `storage_test.c`).
4. **SAMPLER** portado a punto fijo + REC (IN, MST, T1..T6) + estados.
5. **DRUM-S**: capa de samples + RENDER KIT + A/B MORPH + FEEDBACK/DESTROY.
6. **GRAIN** con nube compartida, recorridos y estéreo.
7. **EXT**: RESAMPLE IN y el loop de degradación.
8. UI de forma de onda (canvas 240×80), emulador web (`web/emu`) con la arena y un banco simulado, Studio para subir
   samples.

## 11. Números para recordar

- **64 KB** propios de samples en flash (`0xC8000`), **224 KB** si EAR guarda una sola song, **296 KB** sin Bluetooth.
- En ADPCM 44.1 kHz mono: **3 s / 10.4 s / 13.7 s**.
- Arena de RAM para grabar: **48 KB** sin tocar la UI, **~80 KB** con el canvas reducido (≈ 3.7 s ADPCM 44.1 kHz),
  **~112 KB** con el delay corto.
- Flash de código: se liberan **≥ 90 KB**, EAR usa **~75 KB**.

### 0.9 Splash nuevo (beta 3e)

La cóclea arranca enorme en el centro, girando, con seis anillos de sonido (los colores de las pistas) que salen de ella;
después se achica hacia arriba con un rebote y se queda quieta. Debajo se escribe el nombre a pincel, en dos líneas grandes:
«JIANT» en blanco y «EAR» en degradé naranja (letras propias, `SPL_G` en ui_draw.c: pocos puntos por trazo, curva
Catmull-Rom, más grueso al bajar y afinado en las puntas). Al terminar, un último anillo blanco. La versión y «by Juan Jiant»
en una línea al pie. Dura ~2,1 s (antes ~1,9). Imagen +856 B.

### 0.10 Splash jugado (beta 3f)

Misma estética que la UI nueva: fondo azul cobalto, la cóclea como una espiral de pelotas en los colores de las pistas
(aparecen una por una, grandes y girando, y se transparentan al cruzarse), que después se achica hacia arriba con un
rebote. El nombre aparece letra por letra en una letra redonda y gruesa («JIANT» crema, «EAR» amarillo) mientras una
pelota rosa salta de letra en letra y termina como punto final. ~2,15 s.

### 0.11 UI jugada (motor nuevo de dibujo)

La pantalla se dibuja como la maqueta aprobada (firmware/src/ui_play.c, ui_room.c), en tres franjas que se redibujan
sólo cuando cambia lo que muestran:

- **Arriba (0–48):** el punto de la pista con su número, el nombre de la sala en letra gruesa, el sonido más claro al
  lado y el tempo a la derecha (un triángulo si suena, un punto rojo si graba). Debajo, las pestañas: palabras, y la
  abierta dentro de una píldora.
- **Centro (48–176):** el objeto de cada sala:
  - HOME, las seis pistas como pelotas de color (más grandes cuanto más fuerte suenan; la elegida con un aro punteado);
  - EDIT del SAMPLER, la muestra en catorce óvalos;
  - EDIT de GRAIN, la nube como trama de puntos;
  - ENV, una loma con tres pelotas;
  - LFO, un caño con una pelota que lo recorre y una píldora con el destino;
  - FX, los envíos como formas (zigzag, pelotas, anillos, dos círculos);
  - SEQ › STEP, los 16 pasos como puntos;
  - la mezcla, píldoras con pelotas.
  Las salas que todavía no tienen objeto propio muestran el gráfico de su página en el mismo lugar.
- **Abajo (176–240):** las cuatro perillas como pelotas sobre las perillas físicas: el valor adentro, un satélite
  que gira según el valor y el nombre debajo. La que estás tocando se agranda y cambia de color. Una acción (LOAD,
  SAVE) es un aro.

Colores por sala: HOME y mezcla crema, EDIT cobalto, ENV rojo, LFO negro con verde, FX negro, SEQ amarillo, SCL
verde, ARP lila, SAVE rosa, menú negro. La letra es Inter ExtraBold/Black redondeada (10 y 14 px). Ya no hay pie de
página.

### 0.12 Igual a la referencia; proyectos y sistema rediseñados

- **HOME:** las pelotas de las pistas con las posiciones y tamaños de la maqueta, desde la fila 26 (sin pestañas). Las
  perillas son la mezcla de la pista elegida: LEVEL, PAN, DELAY y SPACE.
- **Perillas:** sólo el valor (sin unidades; «-4», «C» para el centro), en letra chica cuando tiene cuatro letras o
  más; los nombres completos (ATTACK, DECAY, SUSTAIN, RELEASE, DELAY, SPACE, CHORUS).
- **Pestañas:**
  - SEQ: STEP, EUCLID, FUGUE, AUTO.
  - FX: SENDS, DIST, DELAY, SPACE, MASTER.
  - LFO: LFO, MOD, MOD SEQ.
  - ENV: AMP, DEST.
  - GLO: MIX, SENDS, SYSTEM.
  - SAVE: PROJECT, SOUND, TOOLS.
  - Todas las salas abren en su primera página.
  - Salen de la navegación: PADS, BUSES, SLICER, PUNCH IN, AUTO PAN, OTT, STEP FX, LYRIC STEP y DRONE CLAY.
- **FX › SENDS:** las perillas en el orden de la maqueta: DIST, DELAY, SPACE, CHORUS.
- **EDIT con GRAIN:** sala amarilla.
- **SAVE › PROJECT:**
  - los ocho proyectos como pelotas sobre las columnas de las perillas, llenas si tienen música;
  - debajo de cada uno, cuatro puntos para sus partes A–D;
  - el proyecto abierto lleva un aro y el elegido un aro punteado.
- **SAVE › PART SLOTS:**
  - las cuatro partes A–D como pelotas grandes;
  - debajo, el arreglo como píldoras del color de cada parte.
- **SAVE › SOUND:** el preset elegido en grande y los 32 lugares como puntos. La biblioteca es una lista de píldoras.
- **GLO › SYSTEM › GLOBAL:** el tempo como una pelota grande que rebota con el pulso; SWING, CLOCK y TUNE al lado.
- **Las demás páginas de valores** (SYSTEM, TOOLS, DIST, DELAY, SPACE, MASTER, DEST, ARP…): cuatro filas, cada una con
  el nombre, el valor y una píldora que se llena hasta él, con la pelota de la perilla en la punta.

### 0.13 Todas las páginas con la estética jugada

- SCL KEY: el teclado como pelotas (blancas abajo, negras arriba); las notas de la escala llenas con su nombre, la
  tónica más grande en amarillo, la última nota tocada con un anillo punteado.
- SCL PROG: los acordes como pelotas en fila, el que suena oscuro y levantado; SCENE: una fila por pista, la elegida en
  una píldora.
- SEQ EUCLID / FUGUE: el patrón en un anillo de puntos (FUGUE: las cabezas como pelotas de color); NOTE de una melodía:
  las notas a su altura, unidas; los kits, la grilla de pasos.
- LFO MOD SEQ: dieciséis píldoras que se llenan; ARRANGE: las partes y sus filas.
- Cualquier otra página muestra sus cuatro valores como filas (nombre, valor, píldora con pelota): ya no queda ningún
  gráfico del motor viejo.

### 0.14 Menú, capas, avisos y NAME redondeados

- Las capas (mantener FX, SCL, EDIT, GLO, SAVE, REC) toman el color de su sala, la cabecera nueva ("FX HOLD"),
  las teclas del mapa como píldoras y sus cuatro valores como pelotas; SEQ muestra los pasos como pelotas.
- MENU: cabecera nueva con sus pestañas en píldoras, la fila elegida en una píldora, el número de perilla en una
  pelota de su color, y las cuatro pelotas abajo.
- El cartel de una tecla de FX mantenida: una píldora gorda. Los avisos (¿BORRAR?): una tarjeta redonda con
  botones píldora (NO / SÍ en el acento), sobre la página viva.
- NAME: celdas redondeadas, grupos de letras y teclas especiales en píldoras, las pelotas abajo.

### 0.15 El sitio con la estética jugada

- Portada, emulador, instalador y editor comparten web/ear/ear.css (lo mete web/ear/skin.py al armar el sitio):
  fondo crema, letra Inter (OFL, embebida), botones píldora, tarjetas redondas de colores planos, las seis pelotas de
  las pistas arriba de cada página.
- Portada nueva: una tarjeta de color por lugar (EMULADOR amarillo, INSTALADOR cobalto, EDITOR rosa).
- Emulador: los botones del FM-1 dibujado como píldoras con el aro del color de su sala.
- Editor: pestañas píldora, la grilla de pasos en celdas redondas, la mezcla en tarjetas; se llama JIANT EAR EDITOR.
- VISUALES (en el emulador): el visualizador de JIANT Studio (radio-vis.js, sus seis criaturas, una por pista)
  traído con una piel "ear": tanque crema, líneas y puntos en tinta, cada criatura pelotas planas del color de su
  pista multiplicadas, etiquetas en píldoras, niveles como pelotas y la energía en una línea cobalto. Lo alimentan
  los stems del emulador (jiantEmu.tap); botón de pantalla completa.

### 0.16 GEN: el dado (SEQ > GEN)

- La quinta pestaña de SEQ, en una sala rosa: un dado negro con puntos rosas y las seis pistas alrededor.
- Una tirada escribe dos compases (32 pasos) en todas las pistas vivas: la batería sale de la plantilla del estilo
  (lo fijo siempre, lo probable según DENS, un redoble al final), y las pistas melódicas por orden hacen BAJO (sobre
  el bombo), ACORDES (tríadas, la pista pasa a POLY) y MELODÍA (un paseo sobre el acorde); la de más allá, otra
  melodía una octava arriba. Todo en la tonalidad de cada pista (ROOT, SCALE; cromática: menor natural).
- Perillas: STYLE (BOOM HOUSE TECHNO BREAK DUB AFRO), DENS, SWING (queda en el SWING de cada pista), SEED. Girar una
  vuelve a tirar con lo nuevo (misma semilla: misma tirada).
- OCT+ otra tirada (semilla nueva); OCT- deshace: vuelve a lo que había antes de empezar a tirar (los cambios
  seguidos, con menos de 2 s entre sí, son un solo gesto). La maqueta decía PLAY/REC; se usó OCT+/OCT- porque
  PLAY y REC ya hacen andar y grabar en todas las páginas.
- No se puede tirar mientras suena una song (lo avisa). Código: firmware/src/ui_gen.c; 2.4 KB de flash más.

### 0.17 Fuera los gráficos heredados (48 KB libres)

- Con la estética jugada cada página dibuja el objeto de su sala (ui_play.c play_mid), así que los gráficos viejos
  de las páginas (ui_graph.c draw_graph: los de Felucca/JIANT, LENTE, las páginas que ya no están en ninguna cadena)
  no se dibujaban nunca. Ya no se llaman y el compilador los deja afuera.
- La imagen pasa de 581832 B a 535984 B: 48352 B libres (antes 2504), lugar para los samples y lo que viene.
- Verificado: las 95 pantallas de los recorridos del emulador (salas, capas, menú, avisos, GEN) son idénticas
  píxel por píxel antes y después.

### 0.18 Subir samples desde el editor (pestaña SAMPLES)

- El editor web tiene una pestaña nueva, **SAMPLES**. Aparece sólo con un firmware que la soporta (INFO trae la marca 'W').
  - Muestra los 16 slots: nombre, duración, formato y si el sonido es de fábrica, está en RAM o está guardado.
  - Se elige un archivo (WAV, AIFF, MP3: lo que el navegador abra) o se arrastra.
  - El navegador lo pasa a mono y a la frecuencia elegida (44.1, 22.05 u 11.025 kHz), corta el silencio del principio,
    normaliza a -1 dB y lo codifica en 8 bit µ-law o 4 bit ADPCM, igual que lo decodifica el firmware. Muestra la
    forma de onda y se puede escuchar tal como va a sonar.
  - "Enviar al slot" lo manda a la RAM de grabación (la misma arena de REC). Si no entra, se corta con un fundido.
  - "Guardar en el equipo" lo pasa a la flash (como REC > SAVE): queda al apagar.
- Firmware: `editor_smp.c`, comando SysEx 110 (LIST, BEGIN, DATA, END, SAVE, RESET; protocolo en
  `web/EDITOR_PROTOCOL.md`). Conversión: `web/ear/smpwav.js`. Test de punta a punta contra el emulador:
  `node web/ear/smp_test.mjs` (subir, quedarse sin lugar, recortar, guardar, reiniciar, volver a fábrica).
- Cuánto entra: la RAM de grabación tiene 50 KB por vez (2.3 s de 8 bit a 22 kHz, 4.6 s en 4 bit) y la flash 188 KB.
  Para llenar el banco: subir, guardar, subir más, guardar.

### 0.19 Banco de fábrica 3: GOLPE

- Un tercer banco de fábrica, **GOLPE**: un kit más pegado al frente que VIVO y DURO (saturación suave en el
  bombo, el tambor, el tom y el hi-hat cerrado).
  - Slots 1 a 8 propios: KICK, SNARE, CLAP, CHAT, OHAT, TOM, RIM, PERC (6 en µ-law, 2 en ADPCM; 36 KB).
  - Slots 9 a 16 comparten los bytes de VIVO o DURO: en `assets/ear/banks.txt` el formato `=B` dice "el slot k del
    banco B", sin gastar flash de nuevo.
- Las fuentes salen del mismo pack libre que los otros bancos, elegidas por análisis (ataque, caída, espectro) y
  ajustadas en nivel. Elegido sin escuchar en un equipo: hay que oírlo y cambiar lo que no guste.
- Total de fábrica: 190056 B de 192512. Imagen: 574424 B (9.9 KB libres).
- Test: `ear_test` comprueba que los 8 golpes son propios y que 9 a 16 son los mismos bytes de VIVO/DURO.

### 0.20 Sobreimpresión y grano (beta12)

- Recurso nuevo de dibujo, tomado de los pósters suizos: formas planas que **se mezclan donde se pisan**.
  - En salas claras se multiplican, como tintas: amarillo sobre celeste da verde.
  - En salas oscuras se suman, como luces: los cruces se aclaran hasta el blanco.
  - Sobre el fondo, cada forma conserva su color.
  - `pl_poly` (polígono convexo con antialias) y `pl_band` (una barra) en `ui_play.c`.
- **Grano suave**, fijo como el de un papel: uno de cada ocho píxeles de las formas, un poco más oscuro o más claro.
- Salas rediseñadas:
  - **HOME:** las seis pistas son cuñas apiladas (póster "layers"). El largo es el nivel; con un golpe la cuña se estira. La pista elegida lleva una pelota negra en la punta y su sonido arriba.
  - **FX › SENDS:** cuatro barras que se cruzan (póster "Attributes"): DIST horizontal, DELAY vertical, SPACE y CHORUS en diagonal. El ancho es el envío. Leyenda de colores a la izquierda.
  - **GLO › MIX:** seis barras inclinadas que se pisan. La altura es el nivel; la pelota con el número va arriba.
  - **ENV:** tres planos: ataque, decay con sustain y release.
  - **EDIT del SAMPLER:** una franja amarilla inclinada marca START y LENGTH, con los óvalos encima.
- Costo: +332 B de imagen.
- (beta13) Más salas con sobreimpresión:
  - **LFO:** la onda son tres caños corridos como un registro de imprenta (celeste, rosa y el verde de la sala). Sobre el negro se suman y se ponen blancos donde se juntan.
  - **SEQ STEP:** el paso que suena lleva una franja rosa inclinada.
  - **SCL › PROG:** los acordes son pelotas más grandes que se pisan.
  - **SAVE › PART SLOTS:** el arreglo son baldosas inclinadas que se apoyan una sobre otra.
  - **GEN** y los granos de **GRAIN** también se sobreimprimen. Una pelota del mismo color que la sala lleva contorno.
  - `pl_op` junta la regla de mezcla y el grano, y la usan `pl_poly` y `pl_disc` (modo 3).
- (beta14) Los recursos llevados al resto de la UI, sin copiar los pósters:
  - **EUCLID y FUGUE:** los golpes forman un polígono rosa sobreimpreso (el ritmo se ve como una forma) y una aguja marca el paso que suena.
  - **MOD SEQ:** los 16 valores son una cresta de lomas suaves, impresa dos veces y corrida con el color de acento.
  - **Tempo (GLO › SYSTEM):** la pelota sale en tres tintas que se separan con el pulso.
  - **Páginas de valores:** las barras son inclinadas, el valor va sobreimpreso sobre su riel y la pelota también.
  - **La perilla que estás girando:** debajo aparece una segunda tinta corrida, con el color de su perilla.
  - **NOTE:** la melodía se dibuja con pluma sobreimpresa y el paso que suena lleva una franja rosa.
  - `pl_poly` acepta hasta 32 esquinas.

### 0.21 CHOP: un loop hecho kit (beta15)

- Nuevo **DO → CHOP** en la página REC de cualquier motor (`smp_chop.c`):
  - Toma el slot del motor y busca sus golpes. Un golpe es un bloque de 32 frames fuerte (al menos un octavo del más fuerte) que salta sobre los seis bloques anteriores (una vez y media, y por un dieciseisavo del más fuerte), a 45 ms o más del anterior.
  - Si hay más de 8, se queda con los 8 que más saltan, en orden.
  - Copia cada corte, de su golpe al siguiente, al **otro kit**: un slot en 9–16 va a 1–8, y uno en 1–8 va a 9–16.
  - Los cortes quedan en la RAM, como las tomas de REC: SAVE los guarda. Se llaman CUT1..CUT8.
  - Una pista DRUM-S pasa a ese KIT.
  - Si encuentra menos de 3 golpes (una pared de ruido, un pad), corta en **8 partes iguales**, como la grilla de un sampler. Así queda el LOOP de DURO; el de VIVO da 3 golpes.
- **DO ahora elige y OCT+ ejecuta.** Antes cada valor se ejecutaba al aparecer, así que girar hacia SAVE o RESET disparaba REC por el camino. Al elegir, la cabecera dice "OCT+: CHOP", y la perilla se queda en lo elegido.
- Si REC o CHOP mueven la RAM durante una subida desde el editor, la subida se corta con rc 5 en vez de escribir en el lugar equivocado.
- Tests (`ear_test test_chop`): un break de 6 golpes da 6 cortes exactos; uno de 12 se queda con los 8 más fuertes; DO solo no hace nada, OCT+ corta y pasa DRUM-S al KIT B; el LOOP de VIVO da golpes y el de DURO, 8 partes iguales.
- Costo: unos 1.3 KB de imagen (quedan 6.8 KB).

### 0.22 La idea, y EAR en JIANT Studio (beta16)

**La idea.** Los tres firmwares de JIANT, cada uno con su verbo:
- **BIO** (JIANT FM): algo vive adentro del FM-1. Células, organismos, síntesis que se mueve sola.
- **BYTE**: el tiempo hecho sonido. Fórmulas de t, píxeles, negro.
- **EAR**: el que escucha. *Todo lo que escucha, lo vuelve a imprimir.* No inventa sus sonidos: los toma de afuera (la voz, un disco, la calle, otra pista), los corta y los vuelve a imprimir, como una imprenta de risografía. Cada sample es una tinta y cada pista una pasada; donde dos se cruzan aparece un color que no estaba en ninguna.

Tres verbos ordenan el firmware: **escuchar** (REC por USB, resample), **cortar** (CHOP, SAMPLER, GRAIN) e **imprimir** (el secuenciador, GEN, las capas). La estética sale de ahí: tintas que se multiplican, registro corrido, grano de papel, y confeti de puntos (cada punto, un grano de sonido) sobre fondos plenos: rojo, verde o negro.

**EAR en Studio.** EAR es el tercer firmware de JIANT Studio, junto a FM y BYTE:
- El selector FM · BYTE · EAR, su piel (papel crema, tinta negra, las seis tintas) y su portada: una esfera de granos que gira y estalla con cada golpe, sobre un fondo pleno con una banda de crayón.
- La tarjeta de la idea, con los tres verbos. El instalador, el editor, el emulador y la guía de EAR viajan con Studio (`web/studio/ear/`).
- Studio reconoce un FM-1 con EAR: INFO ahora dice `JIANT EAR V…`.
- **Samples**, el gestor de samples: los dos kits slot por slot, con su onda, estado (FÁBRICA, EN RAM, GUARDADO) y lugar libre en RAM y flash. Se puede escuchar, bajar como WAV, reemplazar (arrastrando un archivo encima), cortar con CHOP, volver a fábrica y guardar en la flash.

**Protocolo (cmd 110, `editor_smp.c`):**
- `op 6 READ (slot, offset u21, count u21 ≤ 448)` devuelve los bytes del slot en pack7, sea de fábrica (flash) o grabado (RAM).
- `op 7 CHOP (slot)` hace CHOP desde Studio y devuelve los cortes hechos y el primer slot del kit (rc 6: sin golpes; rc 2: sin lugar).
- `smp_test.mjs` prueba los dos: lee un slot subido y uno de fábrica, rechaza pedidos fuera de rango y corta el LOOP de VIVO en 3 golpes.
- Costo: unos 180 B de imagen (quedan 6.6 KB).

### 0.23 Lugar en la flash: los ruidos en ADPCM (beta17)
CLAP, CHAT y OHAT (los tres bancos) pasan de µ-law 8 bit a ADPCM 4 bit. El ruido tapa el error de ADPCM y el ataque se mantiene; KICK, SNARE y RIM siguen en µ-law porque sus transitorios lo piden.
- Los samples de fábrica bajan de unos 190 KB a 176 KB (9 slots µ-law y 39 ADPCM; peor error −31.5 dBFS).
- La imagen pasa de 577704 B a 563508 B: quedan **20.8 KB libres** (antes 6.6 KB), lugar para lo que sigue en los motores.

### 0.24 GRAIN sobre la mezcla: MST, FEEDBACK y SHIMMER (beta17)
- **SLOT MST** (después de LIVE): GRAIN granula la mezcla siempre. LIVE toma la entrada USB si trae audio, y si no, la mezcla.
- **El ring de LIVE y MST** toma el seco de las *otras* pistas, antes de los buses y del master. Para separarlas se usa el mismo truco de antes/después de cada pista que usan los stems (`fx.c mix_part` → `smp.c smp_gm_post`). La pista de GRAIN no se escucha a sí misma: entra solo por FEEDBACK. Así es un delay granular de verdad: sin FEEDBACK hay un solo eco.
- **FEEDBACK** (EDIT 5, que ahora se llama OSC FB; usa P_LN7) da el nivel de cada eco respecto del anterior. 100% equivale a 0.98.
  - Una nube suena mucho más baja que lo que lee, cuando sus granos se cancelan (material tonal, SPRAY, DETUNE). Por eso el loop se calibra solo.
  - GRAIN mide la energía que leen sus granos del ring y la compara con la que devuelve la pista, en el mismo momento y sin el retardo del eco. Su sonido vuelve pesado por FEEDBACK dividido esa ganancia, hasta ×8.
  - El ring satura de forma suave.
  - Resultado: al 79% los ecos se apagan en unos segundos, al 100% se sostienen, y nunca se dispara.
- **SHIMMER** (usa P_DRIFT) es la probabilidad de que un grano suene una octava arriba. Con FEEDBACK, cada eco sube otra vez.
- FEEDBACK y SHIMMER guardan 127 = 0% (F_PCTINV), igual que cualquier pista: un proyecto viejo suena igual.
- **Presets nuevos:** ECHOES (delay granular) y HALO (más largo, con SHIMMER).
- **Arreglo:** FREEZE sobre LIVE (`smp_live_hold`) nunca se soltaba. Desde el primer FREEZE, el ring quedaba congelado hasta apagar el equipo. Ahora se suelta en cada bloque, igual que `want`.
- **Tests (`ear_test`):**
  - granula la mezcla y sin FEEDBACK no deja cola;
  - con FEEDBACK los ecos siguen;
  - todo al máximo queda acotado;
  - SHIMMER sube el brillo de los ecos (×8).
- **Costo:** 1 KB de RAM (los buffers de mezcla de cada núcleo). La imagen queda en 562888 B, con 21.4 KB libres.

### 0.25 REC de una pista: T1–T6 y THIS (beta17)
- **REC > SRC** suma **T1..T6**, que graba una sola pista, y **THIS**, que graba la pista que está grabando.
  - En EXT, THIS da la entrada como la deja EXT: FREEZE, VOICES, DESTROY. Es el loop de degradación de la propuesta: tocar un slot, procesarlo y grabarlo encima.
- **Qué se graba:** lo que la pista aporta a la mezcla en seco, con su LEVEL y su PAN, antes de los buses (CHORUS, DELAY, REVERB) y del master.
  - Usa el mismo antes/después de `mix_part` que GRAIN MST: `smp.c smp_gm_post` → `smp_rtrk`, cada núcleo con su buffer.
  - La pista queda marcada mientras el grabador espera o graba (`smp_rp_want`) y nada más.
- **Tests:**
  - T1 graba exactamente lo mismo, sume o no otra pista;
  - una pista vacía da silencio;
  - THIS en EXT graba la entrada procesada, y con LEVEL 0, nada.
- **Costo:** 512 B de RAM; la imagen queda en 563236 B (20.6 KB libres).

### 0.26 SHAPE en SAMPLER: STRETCH, SHIFT y CONTRAST (beta17)
- EDIT 5 de SAMPLER pasa a llamarse **SHAPE** y suma tres perillas a XFADE, en los lugares que estaban vacíos:
  - **STRETCH** (P_DXIMG): ×4 más largo en 63, ×4 más corto en −64.
  - **SHIFT** (P_LN7): ±24 semitonos.
  - **CONTRAST** (P_DRIFT): igual que en DRUM-S.
- **Cómo:** lo mismo que SHAPE de DRUM-S.
  - Los primeros 10 ms suenan como se grabaron. Después, dos granos de 46 ms a medio grano de distancia, con triangulares que suman 1. Son más largos que los de DRUM-S porque mover la altura de un tono lo pide.
  - El tiempo avanza a la velocidad de la tecla dividida por STRETCH, y cada grano lee a la velocidad de la tecla por SHIFT.
  - En LOOP, el grano da la vuelta junto con el loop. Mientras hay granos, XFADE no actúa; los granos ya suavizan.
  - REV y PING suenan como antes.
- **CONTRAST** quedó en `ear.c` (`ear_ct_step`, `ear_ct`), compartido con DRUM-S sin cambiarle el sonido; su test da igual.
- **Proyectos viejos:** tenían 127 en esos lugares, el valor de "sin perilla". `ear_fit_x` (al cargar un proyecto, `project.c`) pasa al valor por defecto cualquier 127 en un lugar extra cuya perilla no llega a 127. Así suenan igual. También corrige un caso parecido de antes: un PLAY de GRAIN guardado antes de que existiera.
- **Presets nuevos:** SLOWPAD (PAD ×4 más largo) y OCTKEYS (una octava arriba, CONTRAST 40).
- **Tests (con una senoidal de 440 Hz que decae):**
  - STRETCH ×3.9 más largo y ×4 más corto, con la altura igual;
  - SHIFT ±12 dobla o divide la altura con la misma duración;
  - CONTRAST: la cola baja de ×0.14 a ×0.005 y sube a ×0.8;
  - un proyecto viejo vuelve a 0.
- **Imagen:** 564132 B (19.7 KB libres).

### 0.27 Animaciones: confeti y glitch en la pantalla (beta18)
- **La idea:** el sonido se imprime mientras pasa. Cada golpe tira una ráfaga de confeti con las seis tintas, sobreimpresas. Algunos puntos son píxeles en una grilla de 3 px: ese es el glitch. Cada grano es un punto donde lee, y cada toma es un mosaico.
- **Reloj:** todo sale del reloj de animación (`ui.c anim_at`). Una ráfaga se dibuja desde el momento en que empezó y nada avanza a pasos. Así, cualquier cuadro por segundo muestra el mismo movimiento. Con ANIM OFF o con carga alta, la animación queda quieta.
- **Dónde:**
  - **HOME:** cuando sube el nivel de una pista (`track_env`), sale confeti desde la punta de su cuña. La cuña también respira con el nivel. Para eso, HOME en PLAY le pide a `mod.c` que siga el nivel de las seis pistas (`ui_fol`); fuera de HOME no cuesta nada.
  - **DRUM-S, EDIT 1 (KIT):** nuevo objeto. Son ocho bolas, una por carril; con cada golpe la bola se infla y tira su confeti. Los carriles pares tiran píxeles. El momento del golpe sale de la edad de la voz (`ev->age`).
  - **GRAIN, EDIT 1:** los granos reales sobre la nube. La posición horizontal es dónde leen en el slot (en LIVE y MST, cuánto atrás, con el ahora a la derecha). La vertical es su paneo. El tamaño es cuánto está abierta su ventana. El color es rojo, cobalto si va al revés y rosa si va más rápido (la octava de DETUNE o SHIMMER).
  - **SAMPLER, EDIT 1:** un cabezal por voz, en la posición donde suena, que tira confeti en cada nota.
  - **EDIT 4 (REC), en DRUM-S, SAMPLER, GRAIN y EXT:** nuevo objeto. La toma es un mosaico de 48 bloques, y cada bloque se dibuja según su volumen: punto, cuadrado dentro de cuadrado, trama o lleno (`smp_rec.c srec_lv`).
    - En WAIT parpadea el primer bloque.
    - En REC aparecen los bloques a medida que llegan, con el porcentaje.
    - Al terminar, los bloques salen volando como confeti.
    - Un garabato fino abajo dibuja el volumen como línea.
- **Costo:** 48 B para el mosaico y unos 60 B de estado en la UI. La imagen queda en 569660 B (14.3 KB libres). El panel se redibuja cada tick solo mientras algo vuela.
- **Tests:** ear, emu y smp en verde. `anim_test` sigue sin compilar para EAR (`dx_kit`, de antes). Lo revisé con cuadros del emulador.

### 0.28 HOME como motion graphics, contraste en las salas claras, LFO con color (beta19)
- **HOME, rehecha:** la sala pasa a ser negra, siguiendo las referencias de la esfera de rayitas y el cielo de puntos.
  - Las seis pistas son los paralelos de una esfera de rayitas que gira siempre: una vuelta por compás cuando suena, y despacio cuando no. Cada paralelo gira al revés que el anterior.
  - Cada anillo es tan ancho como suena su pista: su nivel más `track_env`. Una pista muda queda como un hilo tenue.
  - Entre los anillos hay puntos crema que giran más lento.
  - Alrededor hay una órbita punteada con una luna roja que da una vuelta por compás.
  - El fondo es un cielo de puntos que titilan.
  - Cada golpe tira confeti desde el borde de su anillo y produce un glitch: la franja de pantalla a su altura se corre de costado durante 140 ms.
  - El número de la pista elegida va en una bola crema; los demás, en su color, al borde de cada anillo.
  - Las perillas de HOME son amarillo, rosa, celeste y verde.
- **Contraste en las salas claras** (SAVE y GEN en rosa, SEQ amarillo, ARP lila, GLO crema): `pl_faint` y el texto tenue (`ux.dim`, las pestañas) se oscurecen.
  - **SAVE:** cada proyecto y cada parte es un círculo con borde negro. Los usados van llenos con su tinta (cobalto si su tinta es la del fondo). El proyecto abierto va en negro con el número claro. Los puntos de las partes A–D son negros, llenos o vacíos.
- **LFO:** la onda está dibujada con confeti. Son columnas de puntos en seis tintas, del centro hasta la onda, más grandes cerca de ella, y los colores corren con el tiempo. Encima va el tubo en tres luces desfasadas, y la bola deja un rastro de confeti.
- **Costo:** la imagen queda en 572104 B (11.9 KB libres). HOME se redibuja cada 30 ms; con ANIM OFF o con carga alta queda quieta.

### 0.29 Un gráfico para cada FX y para las páginas de los motores (beta20)
- Antes, las páginas de FX y las páginas de EDIT de los motores, salvo la principal, eran solo filas con barras. Ahora cada una tiene un objeto en movimiento, dibujado con sus propios valores:
  - **DELAY** (DLY, DLY 2, DLY 3): una bola roja y sus ecos hacia la derecha, más separados según TIME y más chicos según FEEDBK (con más de 100 % crecen). TONE los aclara del cobalto al papel. WIDE los duplica y PING los alterna arriba y abajo. PITCH los hace subir o bajar. SCATTER y MOD los sacuden. DIGITAL los vuelve cuadrados (glitch) y REVERSE, anillos. Un pulso recorre la fila y en cada golpe sale confeti de la bola.
  - **SPACE** (REVERB, REVERB 2): ondas de puntos que salen de una bola. SIZE es hasta dónde llegan, DAMP es qué tan rápido se apagan y PRE deja un hueco alrededor de la bola. WIDE las estira y MOD las ondula. Los tipos distintos de SPACE se dibujan con píxeles.
  - **DIST:** la onda empujada contra el límite: SOFT la redondea, HARD la corta y los tipos siguientes la pliegan. TONE va del rojo al amarillo. NOISE tira píxeles de glitch. Detrás queda la onda limpia, tenue.
  - **CHORUS:** tres anillos (celeste, rosa y amarillo; blanco donde se juntan) que giran entre sí. RATE es la velocidad, DEPTH la separación, STEREO lo que se abren y MIX su tamaño.
  - **MASTER:** una bola que late con el tempo. CLIP la corta arriba y abajo, PUNCH la hace explotar en cada tiempo, y DUCK la aprieta después del golpe y la suelta según RELEASE.
  - **EQ:** cuatro colinas hechas de columnas de confeti, cada una del color de su perilla, que suben con un realce y bajan con un recorte. Cada banda tiene una bola en su ganancia.
  - **TAPE:** dos bobinas que giran. La cinta es más gruesa y cálida según TAPE, y tiembla según WOW.
- **Páginas de los motores** (las de EDIT, salvo EDIT 1 y REC), y cualquier página de FX que no tenga su propio gráfico:
  - Hay cuatro formas, cada una del color de la perilla que la mueve: PERILLA 1 es un disco (tamaño), PERILLA 2 una banda (ángulo), PERILLA 3 una trama (tamaño de los puntos) y PERILLA 4 confeti en órbita (cantidad y distancia).
  - La forma de la perilla que se está girando late.
  - Debajo va el motivo de cada motor: los ocho puntos de DRUM-S, los óvalos de SAMPLER, los granos de GRAIN o la onda de EXT.
  - La posición de cada forma cambia según la página.
  - Las perillas de EDIT pasan a tener cuatro colores (crema, amarillo, rosa y celeste), y las de GRAIN también (negro, rojo, cobalto y rosa).
- **Costo:** la imagen queda en 578604 B (5.6 KB libres). Los gráficos se redibujan cada 45 ms.

### 0.30 El banco por defecto: OBJETO, de la librería «Stems, Loops, and Samples» (beta21)
- **El banco 1, el que suena al prender, ahora es OBJETO.** Reemplaza a VIVO. Sale de la librería libre «Stems, Loops, and Samples» de **Guido1291**, que la compartió en Reddit (r/WeAreTheMusicMakers, «156 free samples, loops and stems») para que cualquiera la sume a su biblioteca (https://drive.google.com/drive/folders/12T5M8vR0Oa6RjI6TuzUAjPpdHDKAT16o): percusión de objetos de cocina, djembé, guitarra y campanas. El crédito está en LICENSING.md, en la guía y en la página de EAR.
- **Los mismos papeles por slot,** así que los patrones y los presets siguen andando igual:

| slot | papel | de dónde |
| --- | --- | --- |
| 1 | KICK | djembé abierto, el grave |
| 2 | SNARE | pizzera |
| 3 | CLAP | lata |
| 4 | CHAT | shaker de nueces |
| 5 | OHAT | cascabeles de tobillo |
| 6 | TOM | djembé abierto, el tono |
| 7 | RIM | clave |
| 8 | PERC | botella (afinada a G#5) |
| 9 | KEYS | campana con maza (C4) |
| 10 | PAD | la nota aguda de la guitarra, sonando (C4, 11k) |
| 11 | LEAD | la misma nota, el ataque (C4) |
| 12 | BASS | la cuerda grave de la guitarra (C2, 11k; la guitarra está afinada en Do) |
| 13 | BELL | campana «ting» (C4) |
| 14 | AIR | maraca en remolino, sin graves (11k) |
| 15 | LOOP | dos tiempos del loop «Funky Djembe» a 125 BPM (11k) |
| 16 | FX | tapa de olla |

- **Cómo se hizo:** los fundamentales se midieron por espectro y cada nota se llevó a su semitono, como en los otros bancos. El LOOP es el par de tiempos con más golpes, en la grilla del loop. Las fuentes procesadas están en `assets/ear/bank1/`, y `assets/ear/banks.txt` dice de qué archivo salió cada slot.
- **El lugar:** ocupa lo mismo que VIVO. La flash de fábrica queda en 176056 B y la imagen en 578804 B (5.5 KB libres).
- **GOLPE** sigue compartiendo los slots 9 a 16, que ahora son de OBJETO y de DURO.
- **Tests:**
  - SLOWPAD se renderiza 14 s: el PAD nuevo tiene la raíz en C4 (el viejo en F1, que sonaba 31 semitonos más rápido), así que ×4 y una octava abajo dura unos 11 s.
  - BLEND SPEC se mide con DURO, porque OBJETO no tiene nada por encima de 6 kHz en el bombo ni por debajo de 120 Hz en el KEYS para comparar.
- **Arreglo del build:** el chequeo «reference to ROM address» confundía una constante de las gráficas de beta20 (−56·65536 = 0xFFC80000) con una dirección. El ángulo ahora se escribe como 304°, que da lo mismo dentro de una vuelta.
- Elegido sin escuchar en el equipo: los sonidos salen por análisis (espectro, ataque, largo). Si alguno no te gusta, se cambia por otro de la librería.

### 0.31 Un generador de ideas en HOME: OCT+ tira patrones euclideanos en las seis pistas (beta22)
- **En HOME, OCT+ inventa una idea:** cada pista recibe un patrón euclideano nuevo al azar, distinto de las demás.
  - **Las pistas de batería:** DENSITY de 3 a 7, STEPS 12 o 16, un ROTATE al azar, y algo de ACCENT, GHOST, RATCHET y VARY. Así cada lane del kit tiene su propio ciclo.
  - **Las pistas melódicas** se reparten los papeles en orden: BASS, CHORDS, MELODY, ARP. Cada una tiene sus HITS, STEPS (8, 12 o 16) y ROTATE, más un CONTOUR, RANGE y MOTIF al azar.
  - **Partes distintas:** la mitad de las veces, VARY arma la frase A A' A'' B, así que la vuelta no es siempre igual.
- **OCT- deshace:** vuelve todo a como estaba antes de tirar, con un solo UNDO por tirada.
- **Cada idea queda en EUCLID:** SEQ › EUCLID muestra los valores de la tirada, y desde ahí se ajusta, se muta o se fija con OCT-.
- **Dónde no actúa:** en HOME › VISUAL, OCT+ sigue haciendo una figura nueva. Con una nota apretada, OCT± siguen cambiando la octava, así que en HOME la octava se cambia con una tecla apretada o desde otra página. Mientras suena una canción encadenada, el generador avisa «SONG PLAYS: STOP IT TO EDIT».
- **La pista al apretar OCT+** dice «EUCLID IDEAS»; al soltar, «IDEAS: OCT- UNDO».
- **Costo:** 652 B, porque reutiliza el motor de EUCLID (`eu_dice` en `ui_euclid.c`). La imagen queda en 579456 B (4.8 KB libres).
- **Test:** en `web/emu/emu_test.mjs`, HOME + OCT+ cambia lo que suena, y OCT- lo deja igual que sin tirar, sample por sample.

### 0.32 OBJETO con un kit de batería de verdad (beta23)
- **El pedido:** «son bastante random la selección que hiciste». Los golpes de OBJETO eran ollas, latas y djembé, y sonaban poco a batería.
- **De dónde salen los nuevos:** la librería de Guido1291 trae los stems de batería de sus temas, cada instrumento por separado. De esos stems se recortó un golpe aislado por slot, sin el siguiente encima.

| slot | papel | de dónde |
| --- | --- | --- |
| 1 | KICK | Sonder, «S Kick 1» (61 Hz, golpe con cuerpo), 0.25 s |
| 2 | SNARE | 1:25 AM, «125 Snare 1» |
| 3 | CLAP | Sonder, «S Clap 1» |
| 4 | CHAT | Saturday Morning, «SM Hi Hat 2» (cerrado) |
| 5 | OHAT | Sonder, «S Hi hat 5» (abierto) |
| 6 | TOM | Bombs over Agrabah, «BOA Toms 1», 0.24 s |
| 7 | RIM | la clave, sin cambios |
| 8 | PERC | Centric, «Centric Shaker» |
| 15 | LOOP | dos tiempos de «World Disco 130bpm», de Drum Loops |

- **Lo que no cambió:** los slots 9 a 16, salvo LOOP, siguen igual (guitarra, campanas, maraca y tapa).
- **Espacio:** la flash de fábrica baja a 174648 B, y la imagen queda en 578048 B (6.1 KB libres).
- **Tests:** TRANS y GRAIN OSC FORMANT ahora se miden sobre DURO, como BLEND SPEC. El bombo nuevo tiene tanto cuerpo como ataque, así que no sirve para distinguir uno del otro. Los tests miden el motor, no el material.

### 0.33 OBJETO, la parte melódica también de los stems (beta24)
- **El pedido:** «los que están no le sacan el jugo al sampler». Los slots tonales eran notas de guitarra, campanas, una maraca y una tapa de olla. Ahora son material que GRAIN, STRETCH y SHIFT pueden aprovechar: notas largas y estables, sacadas de los stems de los temas de Guido1291.

| slot | papel | de dónde | raíz |
| --- | --- | --- | --- |
| 9 | KEYS | piano de Lounge, un La grave con pedal (11k, 1 s) | A2 |
| 10 | PAD | la sección de cuerdas tenor de Saturday Morning, una nota sostenida (11k, 1.41 s) | Eb4 |
| 11 | LEAD | synth lead de Saturday Morning (0.30 s) | A#4 |
| 12 | BASS | bajo de synth de Saturday Morning (11k, 0.50 s) | F2 |
| 13 | BELL | campana «ting», sin cambios | C4 |
| 14 | AIR | el pad de Bombs over Agrabah (11k, 1.09 s) | C3 |
| 16 | FX | el bajo «Wubwubwub» de Saturday Morning, un wobble (0.30 s) | — |

- **Cómo se eligieron:** se buscaron tramos de altura estable de cada stem, con el método de §0.30, pero sin la nota siguiente adentro. Las raíces se midieron otra vez en el archivo final. Las campanas de Saturday Morning quedaron afuera porque son arpegios rápidos, sin una nota aislada.
- **Espacio:** la flash de fábrica queda en 177808 B, y la imagen en 581208 B (3.1 KB libres).

### 0.34 Arreglo: la beta24 crasheaba en la FM-1 al prender (MA, desalineado) (beta25)
- **Lo que pasaba:** la FM-1 mostraba «JIANT CRASH» con PC 020405C4 y el código MA (un acceso desalineado). La beta24 rearmó el banco, y eso corrió los datos de la RAM. El arreglo de la pantalla `dc_hash` (16 bits, en el pool) quedó en 0x01C61736, una dirección par pero no múltiplo de 4. En su cola vive el reloj de las animaciones (`anim_st` en ui.c, con palabras de 32 bits), que se escribe en cada cuadro. Así quedó en 0x01C625F6, y el CPU de la FM-1 no acepta escribir 32 bits ahí. El emulador y los tests en la computadora sí lo aceptan, por eso no lo vieron.
- **El arreglo:** `dc_hash` lleva `aligned(4)`.
- **Para que no vuelva a pasar, dos chequeos nuevos en el build (`tools/build.py`):**
  - `dc_hash` y `smp_arena` tienen que estar alineados a 4.
  - Un recorrido del desensamblado busca todo acceso de 32 bits a una dirección no múltiplo de 4, o de 16 bits a una dirección impar, armada desde un símbolo de la RAM más constantes. Si encuentra uno, es error. Con el binario de la beta24 encuentra justo el crash; con la beta25 no encuentra ninguno.

### 0.35 OBJETO con una caja de ritmos clásica; la batería de los stems pasa a GOLPE (beta26)
- **El pedido:** «siento que necesita un drum kit clásico». Se eligió una caja de ritmos analógica de los 80.
- **Slots 1 a 8 de OBJETO:** sonidos sintetizados, sin samples ajenos.
  - KICK: un seno que cae de 156 a 46 Hz, con un click.
  - SNARE: dos tonos (185 y 330 Hz) más ruido filtrado.
  - CLAP: ruido en tres golpes y una cola.
  - CHAT y OHAT: seis ondas cuadradas desafinadas entre sí, que suenan metálicas, cerradas o abiertas.
  - TOM: un seno que cae de 180 a 120 Hz.
  - RIM: dos tonos cortos.
  - PERC: un cowbell, dos cuadradas de 540 y 800 Hz.
- **GOLPE:** sus slots 1 a 8 ahora son la batería recortada de los stems de Guido1291, la de §0.32. El kit propio que tenía GOLPE se fue para hacerle lugar.
- **Arreglo:** GOLPE comparte los slots 9, 11, 13 y 16 con OBJETO, pero sus filas en `banks.txt` seguían con la frecuencia y la raíz viejas. Por ejemplo, el piano de KEYS sonaba al doble de velocidad y 28 semitonos fuera de lugar. Ahora `gen_ear_samples.py` da error si un slot compartido no coincide con el original.
- **Espacio:** la flash de fábrica queda en 179784 B, y la imagen en 583184 B (1.1 KB libres).

### 0.36 Revisión general: ADSR, teclado, niveles, CPU y nombres más grandes (beta27)
- **El pedido:** «hay que agrandar bastante los nombres de los parámetros, el ADSR en algunos motores no hace nada y aparecen otros decays, el drum kit no está bien organizado en el teclado, tampoco el resto de los engines; chequear el CPU, se traba un poco; hay engines altísimos y otros muy bajitos».
- **ADSR:**
  - DRUM-S ignoraba la página ENV entera. Ahora cada golpe pasa por ATK, DEC y SUS. Un golpe no tiene tecla que soltar, así que REL no actúa: el golpe dura lo que dice su propio largo. Con los valores de fábrica (SUS al máximo) suena igual que antes.
  - El DECAY propio de DRUM-S se llama ahora **LENGTH** (el largo del golpe), para que no haya dos «decay».
  - SAMPLER en ONE, REV y SLICE ignoraba DEC, SUS y REL. Ahora sigue ATK, DEC y SUS hasta el final del sample. En GATE, LOOP y PING sigue el ADSR completo, como antes.
  - ENV DEST (FILTER, PITCH, SHAPE) ahora también actúa en SAMPLER.
- **Teclado:**
  - DRUM-S había perdido su mapa de teclas al pasar a EAR: las teclas daban notas GM sueltas (toms afinados, campanas), sin orden. Ahora las 16 teclas blancas tocan los 8 sonidos en orden dos veces (F: KICK, SNARE, CLAP, HAT, HAT ABIERTO, TOM, RIM, PERC; y otra vez desde el G del medio). Las negras tocan los mismos 8, como en la grilla. Las octavas del kit (FLAM, REPEAT, RATCHET, las variantes) siguen igual.
  - SAMPLER (KEYS PITCH) y GRAIN: el C4 toca ahora la octava donde está la raíz del sample. El bajo (raíz F2) baja dos octavas, el piano y el pad grave una, el lead sube una. Antes todo arrancaba en C4 y el bajo sonaba agudo.
- **Niveles:** se midió cada preset de fábrica en los tres bancos, en dB RMS de una frase. La diferencia era de 21 dB (GRAIN SCAN y SHIMMER muy bajos, SAMPLER RESO y SLOWPAD muy altos). Cada preset lleva ahora un ajuste propio en medios dB (`TRIM`), que se suma al LEVEL de la pista sin tocarlo. Quedan dentro de unos 7 dB, la mayoría en 3.
- **CPU:**
  - GRAIN era el motor más pesado, 3 a 5 veces los otros.
  - La ventana de cada grano ya no divide en cada muestra; usa un paso calculado una vez por grano.
  - La ganancia y la amplitud se aplican una vez por muestra sobre la suma, no por grano.
  - Una pista de GRAIN tiene como máximo 16 granos a la vez entre todas sus voces (antes hasta 24); las voces ya soltadas usan como mucho la mitad.
  - En la computadora, los presets más pesados (SHIMMER, SCATTER, HALO) bajan de ~19 a ~11 µs por bloque, con el mismo nivel.
- **Nombres:** las etiquetas debajo de las cuatro pelotas usan ahora la letra mediana (antes la chica) cuando entran. ATK, DEC, SUS y REL quedan abreviados para que entren grandes.
- **Espacio:** la imagen queda en 583432 B (904 B libres).


### 0.37 Arreglo: SCL > HARMONY no activaba las progresiones; DIST WOB quieto (beta28)
- **El reporte:** «la pantalla de progresiones, ¿puede ser que no tiene forma de activarlas?».
- **Lo que pasaba:** la tabla de progresiones vivía en el generador GEN, que se sacó al armar EAR. PROG elegía una progresión por nombre, pero nadie cargaba sus acordes: las secuencias no se movían y la pantalla seguía diciendo «PROG OFF». Como esa variable nunca cambiaba, el compilador había borrado incluso el dibujo de la pantalla.
- **El arreglo:** las 34 progresiones vuelven, compactas en `seq.c` (largo y cuatro grados de la escala). Con PROG en cualquier progresión, las pistas melódicas siguen los acordes: LENGTH cuántos beats dura cada uno, EVOLVE la variación, SKIP la pista que queda afuera. La pantalla muestra los acordes y marca el que suena.
- **El mismo problema, otro lugar:** se buscó en todo el código otra variable que solo cargara código borrado. Apareció una: el reloj de DIST tipo WOB (que oscila con el tempo) lo llevaba DRONE CLAY, que tampoco está en EAR, y el WOB quedaba quieto. Ahora lo lleva la mezcla.
- **Test nuevo** en el emulador: con PROG en AXIS, la canción suena distinta que con PROG en OFF. Falla con la beta27 y pasa con la beta28.
- **Espacio:** revivir esa pantalla costó ~1 KB. Para hacer lugar, el AIR de DURO (también en GOLPE), un drone, pasa de 1.09 a 0.94 s. La imagen queda en 583648 B (688 B libres). (En la beta29 el AIR vuelve a su largo: ver §0.38.)

### 0.38 Qué hace cada perilla y cada tecla; nombres más grandes; 22 KB de lugar (beta29)
- **El pedido:** «agrandar textos de nombres de engines y presets; no se entiende qué hace cada tecla y qué hace cada parámetro».
- **Qué hace cada parámetro:** mientras girás una perilla, la fila de las pestañas muestra una línea que dice qué hace ese parámetro. Por ejemplo, TUNE: «AFINACION EN SEMITONOS», SUS: «SUSTAIN: NIVEL MIENTRAS TOCAS». En HOME, que no tiene pestañas, la línea va al lado del título. Son 99 nombres, en `ui_play.c` (`PL_HELP`).
- **Qué hace cada tecla:** en una pista de batería, mientras tenés apretada una tecla, arriba aparece el sonido que toca (KICK, SNARE, CLAP...).
- **Nombres más grandes:**
  - En la cabecera, el motor y el preset pasan a la letra mediana.
  - En HOME, el nombre del preset va en la letra grande, con el motor al lado.
- **Espacio:**
  - El build anclaba las constantes del audio donde estaban en la versión anterior, y esa ancla nunca bajaba. Al sacar los motores y el generador de JIANT, el código de antes se achicó, pero el ancla quedó: unos 28 KB de flash vacíos antes de esas constantes.
  - Ahora el ancla está apagada (`FELUCCA_CSTPIN=1` la vuelve a prender). Son constantes de solo lectura, medio KB: dónde caen no cambia el sonido. El código del audio sigue en su lugar.
  - La imagen queda en 562288 B, con 22 KB libres.
  - Con eso, el AIR de DURO vuelve a su largo original (1.09 s).

### 0.39 MORPH con destino, FEEDBK es feedback FM, más contraste (beta30)
- **El pedido:** «los espectros de sonido deberían tener más contraste; feedback debería ser feedback FM, no un resonador; ¿está implementado resample? Es clave para los morph. En morph no se puede seleccionar a qué morphea, o por lo menos no está claro y a la vista».
- **TO (DRUM-S, página MORPH):** elige a dónde va MORPH.
  - **KIT:** el mismo sonido del otro kit, como antes.
  - **1–16:** ese slot, para todos los sonidos del kit. Así un resample (REC con SRC MAIN o T1–T6, en el slot de TARGET) se vuelve el destino del morph.
  - TO ocupa la perilla de DRIVE, que sale. Los presets que la usaban (TIGHT, RING, CRUSH) pasan esa suciedad al DIST de la pista.
- **La pantalla MORPH** muestra los dos sonidos:
  - A arriba y B abajo, cada uno con su forma de onda, su nombre y su slot; si B viene de TO dice «(TO SLOT)».
  - En el medio, la barra de MORPH con la bolita donde está.
  - El que más suena se ve más fuerte.
- **FEEDBK es feedback FM** (SAMPLER, DRUM-S y EXT; antes era un peine que resonaba):
  - La suma de la parte se lee por una línea corta cuyo retardo mueve su propia salida: y[n] = x(n − D·(1 + y')).
  - y' es el promedio de las dos últimas salidas, llevado a escala completa. Para un seno es exactamente un operador realimentado, con índice ω·D.
  - D sale del período de la última nota: de 0 a 100 % el índice va de 0 a ~3 rad (de seno a sierra, y a ruido arriba).
  - En el test, sobre un seno de 440 Hz: los armónicos sobre la fundamental pasan de 0.01 a 0.61 (50 %) y a 0.74 (100 %), con el nivel parejo.
- **Resample** ya estaba: la página REC de cada motor, con SRC MAIN, IN+MAIN o T1–T6.
- **Contraste:**
  - En SAMPLER, la forma de onda dentro de START..LENGTH va en tinta oscura sobre la franja amarilla, no rosa.
  - En las páginas EDIT, el motivo del fondo pasa de 22 % a 40 %.

### 0.40 La envolvente en todos los modos (beta31)
- **El pedido:** «envelope debería funcionar sobre los motores en todos los modos: gate, loop, rev, etc.».
- **Medido** (test nuevo, un tono fijo con la nota apretada 0.5 s):
  - ATK y SUS ya actuaban en los seis modos de SAMPLER y en GRAIN.
  - REL no hacía nada en ONE, REV ni SLICE: soltar la tecla no contaba.
  - En GRAIN, una nota sola soltada dejaba de crear granos (el límite de CPU de la beta27) y la cola se moría antes de su release.
- **Ahora:**
  - **ONE, REV y SLICE:** soltar la tecla hace la release, como en GATE, LOOP y PING. **REL al máximo** (127) los deja como antes: el sample suena entero. Los presets one-shot (BELL, CHOP, RESAMPLE, SLOWPAD) vienen con REL 127, así suenan igual.
  - **GRAIN:** una voz soltada se limita a la mitad de los granos solo si hay otra voz apretada. Sola, su nube sigue durante toda la release.
  - Test: después de soltar, con REL 0 el nivel cae a 0; con REL 100 queda el 75 % del nivel sostenido, en los cinco modos medidos (ONE, GATE, LOOP, PING, REV) y en GRAIN.
- **DRUM-S** sigue siendo one-shot: su LENGTH es la caída de cada golpe. **EXT:** sus voces ya seguían el ENV; THRU es la entrada directa, sin nota.

### 0.41 El sidechain (DUCK) y PUNCH andan otra vez (beta32)
- **El pedido:** «el sidechain no está funcionando bien; asumo que es porque no está mapeado al kick».
- **Causa:** DUCK (FX › MASTER) baja las otras pistas cuando `duck_hit` avisa que sonó un kick. Eso lo hacía solo el motor de batería de JIANT (DRUM-X), que no está en EAR. DRUM-S nunca lo avisaba, así que DUCK no hacía nada. Con PUNCH pasaba lo mismo: era parte del bus de DRUM-X y desde entonces nadie lo leía.
- **DUCK ahora:** cada golpe del **KICK** de DRUM-S (el primer sonido del kit, slot 1 o 9) baja las otras pistas; las DRUM-S no.
  - DUCK 100 es −30 dB. D.REL es la vuelta, de 40 a 600 ms. La perilla se llamaba REL y mostraba la ayuda del REL de la envolvente.
  - Test: un KICK sin volumen baja un SAMPLER sostenido a ×0.03 (DUCK 100) y a ×1.02 (DUCK 0). Un SNARE no lo baja. Sin el arreglo, ×1.02 en los tres casos.
- **PUNCH ahora:** actúa sobre cada golpe de DRUM-S como en DRUM-X: los primeros ~3 ms hasta ×1.45 y el cuerpo hasta ×1.7, contra una rodilla suave. A los ~180 ms vuelve a ×1.
  - Test: el cuerpo del KICK sube ×1.30 con PUNCH 100; la cola queda en ×0.88.

### 0.42 El bombo limpio: ADPCM en lugar de mu-law, la reverb sin graves (beta33)
- **El pedido:** «el kick suena bastante roto y embarrado; no sé si es el sample o el sample rate del firmware».
- **Medido** (el bombo de OBJETO renderizado en la PC y comparado con su fórmula):
  - **Roto:** era el codec, no el motor. El sample se leía bien (de 82 a 46 Hz, como su fórmula), pero guardado en mu-law de 8 bits tenía ruido de cuantización a −34/−39 dB. Un seno grave y limpio no tapa ese ruido: suena granulado.
  - **Embarrado:** la reverb cortaba los graves recién debajo de ~55 Hz. El cuerpo del bombo (46–80 Hz y sus armónicos) entraba entero y quedaba sonando.
- **Ahora:**
  - **KICK de OBJETO:** se regenera con su fórmula a 44.1 kHz (antes, 22 kHz) y se guarda en ADPCM. Señal/ruido 60 dB (antes 38) y el click entero. Ocupa 11580 B (antes 9280).
  - **KICK de GOLPE:** ADPCM a 22 kHz, porque su fuente es un recorte a 22 kHz. 52 dB (antes 38), y ocupa menos.
  - **KICK de DURO** (gabber, saturado), **cajas y rims:** quedan en mu-law, que ahí mide mejor que ADPCM.
  - **Reverb:** el corte de graves de su entrada sube de ~55 a ~165 Hz, como en cualquier reverb de estudio. Vale para todas las pistas.
- **Resultado en el bombo de OBJETO:**
  - Ruido de agudos del sample: de −39 a −66 dB.
  - En la salida, los agudos espurios bajan de −41 a −61 dB.
  - La cola de la reverb a los 0.45–0.58 s baja de −36 a −47.5 dB.
  - El pico queda igual.

### 0.43 El piano roll (beta34)
- **El pedido:** «el nuevo piano roll o timeline de notas no se entiende nada».
- **Antes:** las páginas de SEQ de una pista melódica mostraban una línea que unía las notas. No había nombres de notas ni duraciones, ni una grilla de tiempo.
- **Ahora**, un piano roll en todas esas páginas (STEP, NOTE, PATTERN…). Las pistas de batería siguen con su grilla de golpes.
  - **Filas:** una por semitono, con las filas de las teclas negras sombreadas y cada Do marcado con una línea y su nombre (C2, C3…). El rango se ajusta a las notas de la página, entre una y tres octavas.
  - **Columnas:** los 16 pasos de la página, con los tiempos marcados. Los pasos más allá de LEN van sombreados.
  - **Notas:** una barra por nota, tan larga como dura: sus TIE, o si no el GATE de la pista. Los acordes se ven apilados.
    - Los acentos van en rojo y las notas con probabilidad, más claras.
  - **Cursor y reproducción:** la columna del cursor va enmarcada en rojo y la que suena, en rosa.
  - **Arriba:** el paso del cursor en palabras («PASO 6 C2», «LIGADO», «SILENCIO») y, si el patrón tiene más de 16 pasos, qué parte se ve («17-32/32»).

### 0.44 El piano roll con la estética nueva (beta35)
- **El pedido:** «pero hacerlo con la estética nueva». El piano roll de la beta34 era una grilla de rectángulos y líneas, como la interfaz vieja.
- **Ahora**, en el lenguaje de los afiches, como la página STEP:
  - **Fondo:** una trama de puntos en las filas de las teclas blancas; las negras quedan vacías, así el teclado se lee sin líneas. Cada Do va con puntos más fuertes y su nombre.
  - **Notas:** cápsulas redondeadas tan largas como duran.
    - Las otras notas de un acorde van en las tintas de las perillas, sobreimpresas.
    - El acento es una pelota roja en la cabeza de la nota; la probabilidad, un punto cobalto.
  - **Lo que suena:** la banda rosa inclinada; sus notas se agrandan y llevan un anillo.
  - **Debajo:** un punto por paso, más grande en cada tiempo. El del cursor es una pelota roja con su número.
  - **Arriba:** el paso en palabras, como en la beta34.


### 0.45 El dado que inventa sonidos, cada golpe del kit editable y la letra grande (beta36)
- **Los pedidos:**
  - «El dado ... siempre usa los mismos presets ... debería cambiar los sonidos, para que realmente sean cosas diferentes. Un randomizador.»
  - «En las engine de kits ... un knob que selecciona el sonido del kit y después lo editas.»
  - «Agrandar bastante más las palabras, los nombres, los knobs.»
- **El randomizador** (`ui_rand.c`):
  - **Dónde:** el dado de sonido (EDIT + SELECT) y las ideas de HOME (OCT+).
  - **Cómo:** ya no carga un preset de fábrica y lo mueve un poco. Arma un sonido nuevo según el rol de la pista (bajo, colchón o lead).
  - **SAMPLER:**
    - El slot del rol:
      - Bajo: BASS, KEYS, LEAD o FX, una o dos octavas abajo.
      - Colchón: PAD, AIR, KEYS o BELL.
      - Lead: LEAD, BELL, KEYS, FX o el LOOP cortado en SLICES.
    - MODE, START, LENGTH y TONE.
    - TUNE solo por octavas, así no se sale de la tonalidad.
    - A veces FEEDBK, DESTROY, STRETCH, SHIFT (una octava) o CONTRAST.
    - SPREAD, XFADE, la envolvente del rol (ONE y REV con REL 127) y los envíos.
  - **GRAIN:** el slot del rol, POS, SIZE, DENSITY, SPRAY y SPREAD. A veces DETUNE y REVERSE.
  - **DRUM-S:**
    - KIT A o B, un poco de TUNE, LENGTH y TONE.
    - A veces MORPH, con su TO y su BLEND, y FEEDBK.
    - Cada golpe con su propio TUNE, DECAY, LEVEL, PAN y TONE; algunos con otro slot.
  - El preset base siempre es del rol de la pista. HOME OCT+ ahora cambia patrones y sonidos, y avisa «IDEAS + SOUNDS».
  - **Deshacer:** OCT− (o CANCEL en el diálogo del dado) vuelve todo como estaba.
- **Cada golpe del kit** (EDIT > SOUND y SOUND 2, solo en DRUM-S, después de KIT y MORPH):
  - **SOUND** (perilla 1) elige el golpe: KICK … PERC. Si la música está parada, tocar una tecla o un pad lo elige también.
  - **SOUND:** TUNE (±24 semitonos), DECAY (más corto o más largo que el LENGTH del kit), LEVEL (−100 % mudo … +100 % el doble).
  - **SOUND 2:** PAN, TONE y SLOT (KIT es el suyo; 1–16, cualquier sample).
  - **El dibujo:** los ocho golpes como pelotas con su nombre. El elegido va grande y con anillo; cada uno tiene el tamaño de su LEVEL, está corrido según su PAN, y lleva un punto si fue editado.
  - **Dónde se guarda:** con el proyecto (bloque `'D' 'L'` del formato, uno por pista DRUM-S que tenga algo editado; un proyecto viejo abre con todo en 0) y con UNDO. Un preset de kit nuevo los vuelve a 0.
- **La letra grande:**
  - Las perillas pasan de radio 20 a 23. La franja de abajo tiene 72 px y la zona del dibujo 120.
  - Los valores y los nombres van en la fuente grande (L, Inter Black 18 px, ahora con Z y %, y un poco más apretada) donde entran. Si no entran, van en la mediana.
  - Para que entren grandes, LENGTH se muestra LEN, CHORUS CHOR y FEEDBK FDBK. La ayuda de arriba sigue diciendo qué hace cada una.
  - El título de la sala va en L. Las pestañas y la línea de ayuda van en la fuente mediana.
  - Los dibujos que usaban los últimos 8 px (ENV, STEP, MIX, el piano roll, MOD SEQ) subieron.

### 0.46 Los dibujos del sample en movimiento: resortes, flores y pelotas (beta37)
- **El pedido:** «animaciones de gusanillo de colores, pelotitas que rebotan, masas que se mueven, todo con un flow más motion graphics … debería verse mucho más claro qué pasa con el sample». Con referencias de afiches: resortes de colores, lazos, flores de lazos y partículas que fluyen. Después: «cloud está raro, hace formas más grandes y simples» y «llevalo más para este lado».
- **Siempre en movimiento:** SAMPLER, GRAIN, el kit de DRUM-S y SOUND se redibujan a ~30 cuadros por segundo. Todo depende del reloj de animación (`anim_at`): con ANIM OFF o con la CPU cargada (`ui_hold`) se queda quieto o va más lento.
- **SAMPLER** (EDIT 1):
  - El sample es un resorte grueso de colores (los seis colores en degradé que corre). Cada vuelta es tan alta como suena esa parte del sample.
  - START y el final son dos postes con los colores de sus perillas. Lo que suena va en color; lo de afuera, un hilo tenue.
  - Cada voz es una pelota que recorre el resorte donde lee. El resorte se abre a su alrededor, deja una estela de puntos y suelta confeti al tocar la nota.
  - Parado, una pelota espera en START, saltando.
  - Abajo, MODE como puntos que corren: a la derecha (ONE, GATE, LOOP con un anillo de vuelta), a la izquierda (REV), ida y vuelta (PING). En SLICE se ven los cortes.
  - Arriba, el nombre del slot grande y MODE en una píldora.
- **GRAIN** (EDIT 1):
  - El slot son doce barras gordas abajo; POS … REGION van encendidas.
  - De donde lee sube un resorte (el tallo) hasta una flor de lazos: tantos pétalos como DENSITY, tan largos como SIZE, tan abiertos como SPRAY, meciéndose. Respira con el sonido.
  - Cada grano que suena enciende un pétalo y lo recorre como una cuenta: roja, cobalto si va al revés, rosa si va más rápido. Un punto marca dónde lee.
- **DRUM-S** (EDIT 1, KIT): los ocho golpes son pelotas paradas sobre un hilo de colores. Un golpe tira su pelota para arriba; cae rebotando tres veces, aplastada al tocar el hilo, que cede debajo. La sombra crece al caer. Quietas, respiran. Arriba, el nombre del último golpe, grande.
- **SOUND y SOUND 2:** las pelotas también saltan al sonar.
- **Código:** `ui_play.c`: `fl_grad`, `fl_pen`, `fl_spring`, `fl_petal`, `fl_hop`, `fl_beads`; `pm_sample`, `pm_grain`, `pm_kit`, `pm_dsnd`.

### 0.47 Un resorte limpio y liviano (beta38)
- **El pedido:** «que no coma CPU; que sea un resorte como el de la referencia, que se mueva; no me gusta lo que estás haciendo». Referencias: el slinky de colores, los anillos verticales superpuestos, formas planas.
- **El resorte** (`fl_loop`, `fl_spring`): 30 anillos parejos, cada uno de un color del degradé (que corre despacio). Se mueve como un slinky: una onda que lo aprieta y lo estira, los anillos inclinándose con ella y la línea meciéndose. Cada anillo es tan alto como suena esa parte del sample.
- **Liviano:** cada anillo se dibuja por filas (una raíz cuadrada por fila y dos tramos de píxeles), no con cientos de discos: unas diez veces menos trabajo que en beta37. Se redibuja a ~22 cuadros por segundo.
- **SAMPLER:** el resorte con los postes de START y el final; cada voz es una pelota donde lee y los anillos se agrandan a su alrededor. Abajo siguen los puntos de MODE.
- **GRAIN:** el mismo resorte, POS … REGION en color. Cada grano es una pelota que salta del resorte donde lee y vuelve; SIZE es su tamaño y SPRAY la abre hacia los costados. Ya no está la flor.
- **DRUM-S:** el piso es un resorte chico que se aprieta bajo las pelotas que caen.

### 0.48 Volumen y espacio con figuras planas (beta39)
- **El pedido:** «la idea es generar volumen y espacio con figuras 2d de colores».
- **Profundidad:** una onda lenta lleva los anillos del resorte hacia atrás y los trae. Los de atrás son más chicos (hasta la mitad), están más arriba, hacia el horizonte, y se funden con el color de la sala. Se dibujan de atrás hacia adelante.
- **Volumen:** cada anillo tiene una mitad de atrás, más pálida, que se dibuja primero, y una de adelante que va encima de todas. Así el resorte parece un tubo que da la vuelta.
- **Espacio:** los anillos cercanos proyectan su sombra en el piso, y los granos de GRAIN también.
- **Costo:** el mismo que en beta38: los anillos siguen dibujándose por filas y solo se agrega ordenar 30 anillos.

### 0.49 Figuras grandes, planas, colores fuertes (beta40)
- **El pedido:**
  - «Que el resorte se expanda cuando suena, y no tenga tanta deformación y movimiento, tampoco sombras; todo plano y con colores fuertes.»
  - «Cambiaría la animación de delay: la sensación de que una pelotita va golpeando y cambiando las animaciones.»
  - «El confeti saliendo de las pelotas no tiene mucho sentido; usaría el confeti como textura del fondo para ciertas modulaciones.»
  - «Figuras grandes, cambios de color de pantalla, animaciones más macro, superposiciones grandes: que la pantalla entera sea lo que genera variaciones.»
- **SAMPLER y GRAIN:**
  - **Color:** todo el dibujo es de una tinta fuerte, y cambia a otra con cada nota nueva (la escena).
  - **Fondo:** detrás, un disco gigante de otra tinta respira con el sonido; sonando fuerte, sale de la pantalla.
  - **El resorte:** es plano y quieto, sin sombras ni profundidad. Callado, está juntito en el medio; cuando suena, se estira de lado a lado y sus anillos crecen. Los anillos van en bloques de las otras tintas, y los de afuera de la región son una línea del color de la tinta del texto.
  - **Voces y granos:** cada voz es una pelota grande donde lee. En GRAIN, cada grano es un disco grande que se abre y cierra con su ventana, superpuesto a los demás.
  - **De dónde sale el sonido para el dibujo:** el seguidor de volumen de la pista elegida se enciende en estas páginas (`ui_fol`).
- **DRUM-S (KIT):** ocho pelotas grandes en fila, superpuestas. Un golpe pinta todo el dibujo del color de ese sonido y hace saltar su pelota, que cae rebotando. Arriba, su nombre grande.
- **DELAY:**
  - Una pelotita cruza rebotando. Cada repetición es un golpe; están tan separados como TIME, y cada rebote es más bajo según FEEDBK.
  - Cada golpe cambia toda la pantalla: una tinta nueva sale de donde golpeó y la llena antes del golpe siguiente. Con DIGITAL es un cuadrado; con REVERSE, un anillo.
  - PING golpea piso y techo, alternando. TONE elige tintas más oscuras o más claras.
  - Después de la última repetición hay una pausa, y vuelve el sonido.
- **El confeti:** ya no sale de las pelotas (HOME, SAMPLER, KIT, DELAY; el PUNCH del MASTER es ahora un anillo). Queda como textura de fondo en la modulación (LFO).
- **Costo:** los fondos y discos se pintan por filas (`fl_blob`, `fl_span` recortado a la pantalla).

### 0.50 Cada motor con su figura (beta41)
- **El pedido:** «Mucho mejor, es por ahí; ahora dale así entidad a cada motor».
- **Cada motor tiene una figura propia, grande y plana,** en todas sus páginas de EDIT. Sus páginas especiales tienen dibujo propio: EDIT 1, MORPH, SOUND y REC. La figura va sobre una escena de color fuerte que cambia con cada nota; cada motor arranca en su color. Las cuatro perillas de la página mueven la figura.
  - **SAMPLER:** el resorte sobre el disco gigante. Las perillas 1 a 4 cambian su alto, su largo, su grosor y su inclinación.
  - **GRAIN:** discos grandes que giran despacio uno alrededor del otro. Las perillas 1 a 4 cambian cuántos son, su tamaño, la distancia entre ellos y la velocidad.
  - **DRUM-S:** las ocho pelotas en fila, cada una tan grande como su perilla. La pantalla toma el color del último golpe y la pelota salta.
  - **EXT:** franjas horizontales que respiran con lo que entra, con un disco en el medio. Se deslizan salvo con FREEZE.
- **MORPH:** dos discos gigantes, A (el sonido del kit) y B (adonde lo manda TO). Cada uno es tan grande como suena en la mezcla de MORPH y se pisan en el medio; sus nombres van grandes.
- **SOUND y SOUND 2:** las ocho pelotas son planas y grandes, sobre el color del último golpe. La elegida va con anillo.
- El seguidor de volumen de la pista elegida queda siempre encendido para los dibujos.

### 0.51 Grabar, recortar, la memoria, GRAIN distinto y PUNCH en los kits (beta42)
- **Los pedidos:** «una visualización más clara cuando se samplea o resamplea del main o del usb, con la wave form y un editor mini para recortarla y guardarla editada»; «tampoco es claro dónde están alojados los samples, cuánta memoria hay, si hay que borrar algo para samplear»; «grain y sampler son prácticamente iguales»; «para los drum kits faltan modificadores que le agreguen punch».
- **REC (EDIT 4):**
  - Arriba, grande, de dónde graba: USB (la entrada IN del USB), MAIN, USB+MAIN, T1…T6, THIS. Al lado, el slot de destino.
  - Esperando el compás, la pantalla se pone amarilla y parpadea una barra. Grabando, se pone roja y la onda crece de izquierda a derecha con un cabezal y un disco que late con lo que entra. Con la toma adentro se ve la onda del slot.
- **La tira de los 16 slots,** abajo en REC y TRIM. Cada slot es un cuadro de color:
  - Rojo: RAM, sin guardar. Se pierde al apagar.
  - Verde: FLASH, guardado.
  - Amarillo: editado sin guardar.
  - Gris: de fábrica.
  - El slot elegido va marcado y su lugar se dice en palabras. A la derecha, cuánta RAM está ocupada y cuántos segundos quedan libres a la RATE elegida. Si está llena dice «LLENA: SAVE O RESET UN SLOT».
- **TRIM (EDIT, nueva página en SAMPLER, GRAIN, DRUM-S y EXT):**
  - START y END, en % del sample. SLOT: THIS es el slot del REC de la pista; si no, de 1 a 16.
  - DO: CUT o SAVE, y **OCT+** lo hace.
  - El dibujo es la onda del slot: lo que queda va en un color y lo que se tira en crema, a toda altura. Hay dos postes y las voces que suenan van como pelotas. Muestra cuánto dura ahora y cuánto va a durar.
  - **CUT** recorta a bloques enteros. Si el sample está en RAM, la RAM liberada vuelve para grabar más. Si está en flash o es de fábrica, el slot pasa a leer solo ese tramo (amarillo hasta el SAVE). START y END vuelven a 0 y 100.
  - **SAVE** guarda todo en la flash (con la música parada).
- **GRAIN ya no es un resorte:** es una nube. El sample va como una tira de barras abajo, con POS…REGION en color. Cada grano es un disco grande que sube desde donde lee mientras vive. Quieto, tres discos respiran sobre la región.
- **PUNCH (EDIT, nueva página en DRUM-S),** valores de la pista guardados con el proyecto. Todo en 0 es el kit como antes.
  - **PUNCH:** el PUNCH del master, pero solo para este kit. Sube ataque y cuerpo.
  - **SNAP:** el click del golpe. Sube los agudos de los primeros ~13 ms.
  - **BOOM:** más graves y más panza (los ~150 Hz).
  - **DRIVE:** satura el golpe con el nivel compensado; más denso.
  - El dibujo es el golpe como una forma plana grande que se redibuja en cada golpe: SNAP es la punta, PUNCH el cuerpo, DRIVE aplana el techo y BOOM es la panza oscura detrás.

### 0.52 Español e inglés (beta43)
- **El pedido:** «¿podés hacerlo en español e inglés el sistema?».
- **MENU > DISPLAY > HELP** ahora tiene tres valores: **ES** (el de siempre y el que viene por defecto), **EN** y **OFF**. Se guarda con la configuración en el bit 2 de `ui_help_off`; las configuraciones viejas quedan en ES.
- **Qué cambia de idioma:** todas las líneas de ayuda de las perillas, las de SOUND, TRIM y PUNCH, y los textos de REC, TRIM y la tira de slots (VACIO/EMPTY, ESPERA/WAIT, RAM, SIN GUARDAR/RAM, NOT SAVED, FABRICA/FACTORY, LLENA/FULL…).
  - En el código (`ui_play.c`), las tablas tienen tres textos por nombre: el nombre, el español y el inglés (`pl_look`, `pl_tr`).
  - Los nombres de los parámetros y los mensajes ya estaban en inglés y no cambian.
- Con HELP en OFF, la línea de ayuda de las perillas ya no aparece.
- **La guía web** está en los dos idiomas: `guia/` en español y `guia/en.html` en inglés, con un enlace para cambiar arriba.

### 0.53 SHIMMER y SPRAY limpios, MORPH en todos los motores y RESAMPLE (beta44)
- **El pedido:** «Shimmer y spray están generando ruido, no hacen lo que deberían. Me gustaría agregar una página de morph en todos los motores y una página de resampling».
- **SPRAY y SHIMMER:** el ruido salía de los granos que leían un slot. Al llegar al final del sample, el grano daba la vuelta al principio y hacía un click.
  - Ahora cada grano entra entero dentro del sample o se acorta, y termina en vez de dar la vuelta (`eng_grain.c`).
  - En la suma de los 16 slots de fábrica, los clicks bajaron de 114 a 9 con SPRAY al máximo, y de 20 a 11 con SHIMMER.
  - SHIMMER con FEEDBACK subía octava sobre octava hasta volverse siseo. Ahora la vuelta del feedback pasa por un pasabajos de ~4,5 kHz (`smp_rec.c`): las octavas de arriba se apagan solas y queda el brillo.
- **EDIT > MORPH** en SAMPLER, GRAIN y EXT (DRUM-S ya tenía el suyo en EDIT 2):
  - Debajo de la pista suena otro sonido: el slot **TO**. Arranca con cada nota, a la altura de la nota (desde la raíz del slot), y se repite mientras la pista suena.
  - **MORPH** dice cuánto se va hacia ese sonido.
  - **BLEND** dice cómo se mezclan:
    - **XFADE:** pasa de uno al otro.
    - **LAYER:** lo suma encima.
    - **RING:** multiplica los dos (campanas, metales).
    - **FOLLOW:** el otro sonido lleva la dinámica de la pista, o sea su forma con el color del otro.
  - **MOVE** mueve MORPH solo con un triángulo lento (de 0,01 a 8 Hz).
  - Con EXT se puede mezclar la entrada con un slot.
  - Está en el `post` de cada motor (`ear.c ear_morph`). Se guarda en el proyecto en bloques 'M' 'O' y un preset lo apaga.
  - Dibujo: dos discos, cada uno del tamaño de lo que se oye de él, con la forma de onda del slot TO entre los dos.
- **EDIT > RESAMPLE**, en los motores que graban:
  - **SRC:** una pista (T1 a T6), MAIN, la entrada o THIS.
  - **BARS:** cuánto graba.
  - **TO:** en qué slot (THIS es el de REC de la pista).
  - **DO:** con GO, **OCT+** graba. Si está sonando, arranca en el próximo compás. Usa el RATE de la página REC.
  - Sirve, por ejemplo, para grabar MAIN en el slot 12 y después poner MORPH TO 12.
  - Dibujo: la fuente en grande, una flecha de pelotas que va hacia el slot y, mientras graba, la pantalla que se llena de rojo.
- **Lugar en la flash:** los dibujos de las páginas menos usadas (FX, TRIM, PUNCH, MORPH, RESAMPLE) y las tablas de ayuda pasaron al segmento de Bluetooth (`C2_FN`, `C2_RO`, detrás de `bt_hw_seg()`). Así quedan ~10 KB libres en la imagen.

### 0.54 Ninguna perilla muerta (beta45)
- **El pedido:** «hay muchos modos en las engines que dejan inútiles varios parámetros, eso no puede pasar; siempre todos los knobs deben poder hacer algo; si tiene un feedback, en cada modo debe aplicarse al sonido».
- **Cómo se buscó:** un banco de prueba en la computadora que, en cada motor y cada modo, lleva cada perilla de una punta a la otra y compara los dos sonidos. Cada render corre en un proceso aparte, así el azar no tapa el resultado.
- **Antes había perillas que no hacían nada en algunos modos:**
  - **SAMPLER:** SLICES (fuera de SLICE), XFADE (fuera de LOOP), y STRETCH y SHIFT (en REV y PING).
  - **GRAIN:** FEEDBACK (sobre un slot), FORMANT (en CLOUD) y DENSITY (en OSC).
  - **EXT:** GAIN y WIDTH (con THRU en OFF).
- **Qué hacen ahora:**
  - **SAMPLER, SLICES fuera de SLICE → CYCLE:** el sample se corta en 2 a 16 partes y cada nota toca la siguiente, en su MODE. En OFF suena como antes. Es un valor propio de la pista (`ear_alt`), así los proyectos viejos no cambian.
  - **SAMPLER, XFADE fuera de LOOP → FADE:** apaga el final de la región, o sea la cola. En PING baja el volumen en cada vuelta. Usa el mismo valor guardado.
  - **SAMPLER, STRETCH y SHIFT en REV y PING:** los granos leen hacia donde va el sample.
  - **GRAIN, FEEDBACK sobre un slot:** cada grano se repite desde donde empezó, cada vez más bajo (hasta 90 %). Es un eco granular, como el que ya hacía con LIVE y MST. Con SHIMMER, las repeticiones suben de octava.
  - **GRAIN, FORMANT en CLOUD:** transpone los granos ±2 octavas sin mover el lugar ni el tiempo.
  - **GRAIN, DENSITY en OSC → SKIP:** saltea periodos al azar, así el sonido se entrecorta y aparece una octava abajo.
  - **EXT, GAIN y WIDTH:** ahora también afectan a las voces, con THRU en ON o en OFF.
- **El nombre de la perilla cambia con el modo:** CYCLE, FADE o SKIP (`params.c ear_alt_desc`, dentro de `page_desc`). CYCLE y SKIP se guardan en el proyecto en bloques 'A' 'L', y un preset los apaga.
- **Tests:** `test_alive` lleva cada una de estas perillas de una punta a la otra y exige que el sonido cambie.
- **Lo que depende de otra perilla, a propósito:** BLEND, TO y MOVE de MORPH no hacen nada con MORPH en 0. TARGET es a qué slot graba REC.

### 0.55 Secuenciador de stutters: SLICER en modo SEQ (beta46)
- **El pedido:** «una especie de Gross Beat, un secuenciador de stutters: cada paso define cuántas veces se repite y puede apilar hasta 4 modificadores». Tiene que agarrar el sonido real, no sonar como un ratchet MIDI sobre la voz. Va en el master, y cada pista puede quedar adentro o afuera (por ejemplo, el bombo afuera).
- **Dónde está:** en la sala **FX**, pestaña **STUT**. Ahí el SLICER tiene un cuarto modo, **SEQ** (OFF, GATE, STUT, SEQ).
- **Página SLICER, en SEQ:**
  - **MODE**
  - **LEN:** cuántos pasos suenan (1 a 16).
  - **RATE:** el largo de cada paso.
  - **MIX:** cuánto efecto va sobre la mezcla. Con 0 suena igual que sin efecto.
- **STEPS:**
  - **STEP:** el paso que editás.
  - **RPT:** cuántas veces se repite ese paso: OFF (pasa el sonido en vivo), 2, 3, 4, 6, 8, 12 o 16.
  - **MOD 1, MOD 2:** dos de los cuatro modificadores del paso.
- **STEPS 2:**
  - **STEP**
  - **MOD 3, MOD 4:** los otros dos modificadores.
  - **LOAD:** elegís un patrón y apretás **OCT+**. Hay 8: ROLL, HALF, STOP, REV, SCRATCH, GATE, GATE RPT y STACK.
- **Modificadores (se apilan):**
  - **HALF:** mitad de velocidad, una octava abajo.
  - **STOP:** se frena como una cinta.
  - **REV:** al revés desde el paso.
  - **SCR:** ida y vuelta, como un disco.
  - **SPD:** cada repetición más rápida.
  - **CHOP:** corta la mezcla en vivo, sin repetir.
  - **GATE:** corta cada repetición a la mitad.
  - **DEC:** cada repetición más baja.
  - **LPF:** el filtro se va cerrando.
  - **PAN:** las repeticiones van de izquierda a derecha.
  - **CRU:** menos niveles, más sucio.
- **Qué pistas entran:** **TRACKS** y **TRACKS 2** tienen T1 a T6 y FX (los ecos y la reverb). Con T1 en OFF, por ejemplo, el bombo sigue firme mientras todo lo demás tartamudea. **PITCH** sigue igual que antes y, en SEQ, mueve las repeticiones a partir de la segunda.
- **Cómo funciona:**
  - El bus del SLICER graba sin parar en un anillo μ-law estéreo de 16384 cuadros (~743 ms). Usa el mismo buffer de 32 KB que ya tenía el SLICER, así que no pide RAM nueva.
  - Cada paso arranca justo en la grilla, con el reloj del SLICER (que tiene swing). Las repeticiones vuelven a leer el comienzo del paso.
  - Los cortes de GATE abren en 1 ms y cierran justo en la mitad de cada repetición.
  - Cuando el paso siguiente no tiene efecto, la mezcla vuelve sola al sonido en vivo antes del borde, así no hay clic.
- **El dibujo:**
  - 16 bloques con el color según RPT y franjas por cada repetición.
  - Una marca abajo por cada modificador.
  - El paso que suena se ve en negro y el que editás tiene una barra arriba.
  - Abajo se lee el paso editado, por ejemplo «PASO 3 X4 STOP».
- **Guardado:** el patrón va en el proyecto, en el bloque 'S' 'Q'. Los proyectos viejos cargan ROLL.
- **Tests (`test_seq`):**
  - GATE cierra justo en la grilla.
  - Los 8 patrones suenan distinto entre sí.
  - Cada modificador cambia el sonido.
  - Con MIX en 0 el sonido no cambia.
  - LEN y los pasos se guardan y vuelven iguales.
- **La pantalla entera cambia de color (beta47):**
  - El pedido: «me gustaría que la pantalla entera cambie de color, y se pueden dejar estáticos solamente los knobs».
  - Mientras el stutter actúa, la cabecera y el dibujo se pintan del color del paso que suena (el color de su RPT).
  - En las repeticiones largas, una de cada dos va más oscura. En GATE y CHOP, la mitad cerrada va en negro.
  - Las letras pasan a negro o crema según el fondo, y el paso que suena se ve como un marco.
  - En STUT y GATE, el color aparece en los pasos que cortan.
  - La franja de las perillas no cambia, así se lee siempre.
  - Cómo funciona: `pl_flash` (ui_play.c) cambia `ux.bg` y `ux.text` solo mientras dibuja la cabecera y el dibujo, y los vuelve a poner como estaban.

### 0.56 Destellos: como mucho 3 por segundo, y FLASH en el menú (beta48)
- **Por qué:** un comentario en YouTube: «careful with the blue / red flashes and epilepsy triggers». Para cuidar la epilepsia fotosensible, la regla de WCAG 2.3.1 es no más de 3 destellos en un segundo. Antes, la página EDIT podía cambiar el fondo entero hasta 8 veces por segundo, una vez por golpe, y el stutter de beta47 todavía más: GATE a 1/16 pasaba a negro unas 8 veces por segundo.
- **El límite, en todo el aparato y siempre prendido:**
  - El fondo de un dibujo cambia de color como mucho cada 334 ms. Si la música va más rápido, el fondo se queda en el color que tiene y se saltea los golpes del medio.
  - Esto vale para las escenas de cada golpe (`fl_scene`), el fondo del kit que sigue al último golpe (`fl_hold`), el DELAY (cada eco dura como mínimo 334 ms en el dibujo) y el stutter.
  - El stutter ya no pasa a negro con GATE o CHOP, y las repeticiones ya no se alternan claro y oscuro. El corte se ve en los bloques, no en el fondo.
  - Las formas que se mueven arriba del fondo no cambian.
- **MENU › DISPLAY › FLASH:**
  - **SOFT** (de fábrica): cada color nuevo entra de a poco, en unos 100 ms.
  - **ON:** el mismo límite, con el cambio seco.
  - **OFF:** el fondo no cambia nunca; solo se mueven las formas. El stutter no pinta la pantalla.
  - Se guarda en los bits 3 y 4 de `ui_help_off`. Las configuraciones viejas tienen 0 ahí, así que arrancan en SOFT.
- **Medido en el emulador**, contando los saltos de brillo del fondo, con la secuencia de fábrica sonando: EDIT pasó de 8 a 3 por segundo como máximo, y el stutter con el patrón GATE de 8 a 0.

### 0.57 La pantalla nueva: B4, la franja es el medidor (beta49)
- **El pedido:** «Dale B4, pero que lo de arriba ocupe toda la pantalla, sigo viendo vacíos». La pantalla es muy chica, así que no tiene que quedar espacio sin usar entre el dibujo y los parámetros. El mock con las opciones está en el lienzo «EAR UI: rediseños».
- **Reparto:** 22 px de bloques arriba, 142 de dibujo (antes 120) y 76 de franjas (antes 72 de pelotas). Entre las zonas solo hay líneas negras de 1 px.
- **Arriba (`play_top_`):** bloques planos de borde a borde.
  - La pista, en su color y con su número.
  - Un bloque por pestaña. La abierta va en crema, es 1,7 veces más ancha y lleva su página («DELAY 1/3»). Las otras se recortan sin puntos suspensivos (SEN, SPAC).
  - El tempo: crema mientras suena, rojo mientras graba.
  - Mientras girás una perilla, el centro del renglón toma el color de esa perilla y dice qué hace. Los mensajes se muestran igual.
  - Sin pestañas (HOME, una capa), va el nombre con el sonido más claro al lado.
- **Abajo (`play_bot`):** cuatro columnas de 60 px sobre las perillas.
  - Cada una se llena con el color de la sala hasta el valor (`pl_card.r`). Arriba de eso va el mismo color oscurecido un 32 %. Un valor sin recorrido la llena entera.
  - El nombre va arriba y el valor debajo, en la letra más grande que entre.
  - La perilla que girás lleva el nombre en una etiqueta negra.
  - Una acción (LOAD, SAVE) dice «OCT+».
- **El dibujo:**
  - Los dibujos hechos para 120 filas se dibujan corridos 11 px hacia abajo (`cv_oy = PL_MID_PAD`), así quedan centrados.
  - Su fondo cubre los 142 px (`pl_ground`, `pl_ground_h`), así no quedan franjas vacías arriba ni abajo.
  - El de STUT (`pm_slcr`) se rehízo de borde a borde:
    - Los 16 pasos ocupan todo el alto, con las bandas de las repeticiones y las marcas de los modificadores al pie.
    - El paso que suena va hueco, con un marco.
    - El paso que editás lleva una barra arriba.
- **Pendiente:** en EDIT ya no se ve el nombre del sonido arriba (está en HOME). La idea es mostrarlo un par de segundos al cambiar de sonido, en el mismo renglón.

### 0.58 Franja de perillas baja, números grandes y bolita (beta50)
- **El pedido:** «Las barras de los 4 knobs son extremadamente altas, tapan animaciones y pantallas, los números o parámetros están muy chiquitos ... no me gusta la diferenciación con el color más oscuro ... me gustaban mucho más los círculos, pero quizás es más claro con las barras».
- **Reparto:** 22 px de bloques arriba, 174 de dibujo (antes 142) y 44 de perillas (antes 76). Los dibujos de 120 filas quedan centrados (`PL_MID_PAD` 27) y su fondo llega a los bordes. El lienzo de la pantalla (`CV_MAX`) pasa a 240 × 174 (+11,5 KB del pool, que tenía lugar).
- **Cada perilla (`play_bot`):** un bloque de un solo color plano de la sala, sin la parte oscura. Arriba, el nombre chico. En el medio, el valor grande, en la letra de números (`AF_V`) si entra. Abajo, una línea fina con una bolita donde está el valor (la claridad de la barra con los círculos de antes). Si el valor no tiene rango, no hay línea. La que se gira lleva el nombre en una etiqueta negra. Las acciones (LOAD, SAVE) muestran OCT+.
- **Listas con el alto nuevo:** ARP, CHORD, TOOLS y las filas de GLO se reparten en las 174 filas, y la lista de sonidos muestra 7 en lugar de 5.

### 0.59 Pantallas nuevas a partir de los mocks elegidos (beta51)
- **El pedido:** el dueño eligió del lienzo de rediseños las pantallas que van bien, como «un punto medio entre todo esto». Todo plano, sin brillos, con tintas sobre noche.
- **ENV:** la envolvente como una sola forma plana que llena el dibujo: el ataque crema, el decay amarillo, el sustain rosa y el release celeste, con su nombre abajo si entra y un nodo negro en cada esquina (más grande el de la perilla que se gira).
- **LFO:** una luciérnaga amarilla que vuela por un bosque (troncos oscuros sobre cobalto) con la forma del LFO; su estela son puntos en amarillo, rosa y verde que crecen hacia ella. DEPTH es qué tan alto llega. El destino sigue en una píldora arriba a la derecha.
- **FX › DIST:** tres ondas rojas, prolijas con poca DIST y un garabato enredado a fondo (el enredo crece al cubo, así la primera mitad queda ordenada). TONE las lleva hacia el naranja y NOISE suma un garabato amarillo encima.
- **EDIT › GRAIN:** un bosque de noche; las luciérnagas son tantas como DENSITY, tan grandes como SIZE y tan lejos de POS como SPRAY. Cada grano que suena sube como una luciérnaga desde donde lee. En el medio, un bicho escondido del que solo se ven los ojos, que miran hacia POS.
- **EDIT › KIT (DRUM-S):** ocho dientes de león sobre tallos de dos tintas con nodos. Cada golpe abre las semillas en estrella y se cierran en menos de un segundo. Ya no cambia el fondo con cada golpe.
- **EDIT › EXT:** un estallido de 28 rayas de colores desde el centro; el largo de cada una sigue lo que entra, y GAIN las alarga todas.
- **EDIT › PUNCH:** tres capas planas espejadas: BOOM cobalto detrás (la más ancha), el cuerpo rojo y SNAP amarillo adelante.
- **SEQ › GEN:** vista previa de lo que va a sonar: seis renglones, uno por pista, con sus 16 pasos en su color; el paso que suena más claro; la tirada sacude los renglones.
- **SEQ › STEP (pista melódica):** el piano roll a pantalla completa: renglones alternados por altura (las teclas blancas más claras, cada Do nombrado), cada nota una barra plana del largo que dura, en una tinta según su altura, el acento un punto rojo, el paso que suena una banda clara y el cursor marcado arriba y abajo. Muestra hasta 19 semitonos para que las barras se lean.

### 0.60 KIT vuelve a las pelotitas que saltan (beta52)
- **El pedido:** «En kit prefiero las pelotitas que saltan, son hermosas, simples y dinámicas». Los dientes de león de la beta51 se sacaron y EDIT › KIT (DRUM-S) vuelve a ser el de la beta49: las ocho pelotas en fila, cada una en su tinta, y cada golpe tira la suya para arriba y la deja rebotar. El fondo sigue el último golpe a lo sumo tres veces por segundo (o se queda fijo con FLASH OFF).

### 0.61 LFO: el bosque corre (beta53)
- **El pedido:** «En LFO me gustaría que los árboles se muevan hacia la izquierda como si el LFO estuviese yendo rapidísimo entre los árboles, y algunos que le pasen por adelante. Las ramas no salieron bien».
- **El bosque:** los troncos del fondo, en azul oscuro, corren hacia la izquierda; más rápido cuanto más alto está RATE (de 100 a 600 px por segundo).
- **Los de adelante:** cada tanto pasa un árbol negro y más grueso al doble de velocidad, por delante de la luciérnaga y su estela.
- **Las ramas:** ahora son trazos redondeados (dos por tronco, cada una con una ramita); antes eran bandas finas que casi no se veían. GRAIN usa el mismo bosque, quieto.

### 0.62 GRAIN vuelve a las pelotas; LFO, pelota en la onda (beta54)
- **El pedido:** «Grains también prefiero las pelotitas, creo que prefiero las pelotitas nomás en todo; el nuevo ENV está bien; en el LFO aplicá este de las pelotitas» (el mock «B · Pelota en la onda»).
- **EDIT › GRAIN:** vuelve el de la beta49: la nube de discos que suben desde donde lee cada grano, sobre la forma de onda; se saca el bosque con luciérnagas.
- **LFO:** fondo negro; la onda es un trazo grueso de discos en amarillo, rosa y verde, en tramos de un mismo color que viajan con ella, y ocupa todo el alto (DEPTH, qué tan alta); una pelota grande crema la recorre. Se saca el bosque de las betas 51 a 53. El destino sigue en la píldora de arriba.

### 0.63 SENDS y SPACE con pelotas (beta55)
- **El pedido:** «Distortion está perfecto, space puede mejorar, sends también».
- **FX › SENDS:** fondo negro y cuatro pelotas sobre las columnas de las cuatro perillas (DIST roja, DELAY celeste, SPACE lila, CHORUS verde), cada una tan grande como su envío y latiendo con lo que suena la pista. Detrás de cada una, en tenue, el tamaño máximo que puede tener. Desde arriba le caen gotas de su color, más y más rápido cuanto más envío. El nombre arriba; la perilla que se gira, con un aro crema.
- **FX › SPACE:** fondo negro; anillos de pelotitas que salen de una pelota amarilla y llenan el dibujo. Cada anillo es de un color (celeste, lila, rosa) y sus pelotas se achican y apagan al alejarse. SIZE es hasta dónde llegan, DAMP las apaga antes, PRE deja un hueco alrededor de la pelota, WIDE los estira y MOD los ondula. Con SPRING (y los otros tipos) son cuadraditos.

### 0.64 SEQ › STEP de batería: la grilla con todos los sonidos (beta56)
- **El pedido:** «El step sequencer que sea tipo piano roll con todos los canales visibles».
- **La grilla:** en una pista de batería, la página STEP muestra los ocho sonidos del kit a la vez: un renglón por sonido con su nombre a la izquierda (cada uno en su color) y los 16 pasos en columnas, con una línea cada cuatro.
  - Cada golpe es una pelotita del color de su sonido. El acento es más grande y lleva aro crema; un paso con chance, más apagado. Los pasos vacíos, un puntito tenue.
  - El sonido que elige KNOB 2 (LANE) va en un renglón más claro con el nombre en crema.
  - El paso que suena es una banda clara; el del cursor se marca arriba y abajo; lo que pasa de LEN, oscuro.
- Las pistas melódicas siguen con el piano roll de notas.

### 0.65 MORPH del kit: BLEND SCALE y HIT (beta57)
- **El pedido:** «En el morph de kit ... hay un kit solo que toca diferentes notas ... el resto repite una nota con el morph y siempre la misma nota con el sonido, eso lo hace muy poco usable; habría que cuantizar a escala y generar secuencias ... o sintetizar los sonidos del banco B para que sean los golpes con el espectro del sample».
- **Por qué pasaba:** el kit B de fábrica son sonidos melódicos (KEYS, PAD, LEAD, BASS, BELL, AIR, LOOP, FX). MORPH los tocaba siempre a su altura grabada, una sola nota por sonido.
- **Dos BLEND nuevos**, los dos un cruce como XFADE:
  - **SCALE:** B suena en la tonalidad de la canción (ROOT y SCALE de la primera pista melódica), cerca de su propia altura. Cada sonido del kit arranca en su propio grado y se mueve uno o dos grados según el paso en que cae: una melodía por carril que se repite en cada vuelta (no es azar).
  - **HIT:** B se vuelve el golpe de su carril, con su propio timbre:
    - KICK y TOM: el cuerpo de B, una octava abajo, con un barrido desde dos octavas arriba (~90 ms) y oscurecido (~330 Hz).
    - SNARE, CLAP y RIM: el medio de B (~300 Hz a 5 kHz) con ruido tan fuerte como B.
    - CHAT y OHAT: la parte aguda de B (sobre ~4 kHz) con más ruido.
    - PERC: el medio de B, sin ruido.
    - Cada carril con su caída corta (de 40 ms el hat cerrado a 270 ms el abierto).
- En el emulador las tres mezclas suenan (MORPH al 100 %, 6 s): XFADE pico 0,20, SCALE 0,23, HIT 0,14, sin valores inválidos.

### 0.66 Identificador de acordes (beta58)
- **El pedido:** «cada vez que tocás 3 o más notas, que aparezca la root y el acorde con su extensión escrito en la pantalla en un cartelito, y que incluya acordes complejos».
- **Qué hace:** con 3 o más notas distintas sostenidas en una pista melódica (teclas o MIDI IN), arriba al centro de la pantalla PLAY aparece un cartel negro con el nombre del acorde. Queda mientras se sostiene y 1,5 s después de soltar.
- **Cómo lo nombra:**
  - Prueba cada nota como fundamental contra 47 formas: tríadas, sus, 6, 7, maj7, m7b5, dim7, add9, 9, 11, 13, alteradas (b9, #9, #11, b13, b5, #5, 7alt) y combinaciones (13#11, 7b9b13, mMaj9...).
  - Acepta la quinta omitida, como se toca en los voicings. Si el bajo no es la fundamental, lo escribe como inversión (C/E).
  - Si no corresponde a ninguno, muestra las notas (C C# D).
- **Escritura:** la letra de la pantalla es solo mayúsculas, así que menor se escribe MIN (DMIN7) y bemol con guion, como en la notación de jazz (G7-9, BMIN7-5).
- Las pistas DRUM-S no se analizan.

### 0.67 Animación del ARP (beta59)
- **El pedido:** «le hace falta una animación a arp».
- **ARP y ARP 2 tienen su dibujo**, antes mostraban filas de valores:
  - Las notas sostenidas forman una escalera de pelotitas, de grave a agudo, repetida en las octavas de OCT. Cada columna es tan alta como su nota y del color de su nota.
  - Una pelota crema salta (140 ms) a la columna que está sonando; en CHORD se encienden todas las que suenan juntas.
  - Sin notas sostenidas: DO MI SOL en dos octavas, con la pelota subiendo y bajando, para que la pantalla nunca quede vacía.
  - El modo (UP, DN, WALK...) en una píldora arriba a la izquierda.

### 0.68 PROJECT, SONG y TRACK con pelotitas, la selección del SEQ a la vista, GEN de a una pista (beta60)
- **El pedido:** «estas páginas están muy simples y aburridas (HOME TRACK, SAVE PROJECT); el modo selección del secuenciador no muestra la selección; el generador debería generar de a una pista si se activa desde SEQ».
- **HOME › TRACK:** mostraba la última página que había quedado en pantalla (con "NO ROWS"). Ahora muestra la figura del motor de la pista: el resorte del SAMPLER, las pelotas del KIT, los discos del GRAIN o las bandas de EXT, siempre en movimiento.
- **SAVE › PROJECT:** cada proyecto es una pelota con sus cuatro partes girando alrededor (llenas las guardadas). La elegida salta y gira más rápido. Su nombre, grande, abajo (SIN NOMBRE / VACÍO).
- **HOME › SONG (y PART SLOTS):**
  - Las partes A-D son pelotas grandes; la que suena salta.
  - El arreglo es un tren de pelotas sobre una línea: cada fila, del color de su parte y tan grande como sus compases.
  - Mientras suena la canción, una pelota crema salta sobre la fila en curso.
  - Sin filas: una línea de puntos y "ROW: AGREGA FILAS".
- **La selección del SEQ:** lo elegido con START/END en SEQ EDIT (SEQ sostenido), o con dos teclas de paso apretadas, se ve en el piano roll y en la grilla de batería como una franja celeste, con barras celestes arriba y abajo. Queda a la vista hasta borrarla con OCT-.
- **GEN tira solo en la pista elegida** (ALGORITHM cambia la pista):
  - Las demás no se tocan.
  - Lo que genera encaja con ellas: el bajo sigue los bombos del kit tal como está, y cada pista melódica toma su papel según su orden.
  - En el dibujo, la pista elegida está encendida y las otras apagadas.
- Para que entre, las páginas nuevas (y ARP) van en el segundo segmento de código.

### 0.69 Más movimiento: HOME estilo KIT, resorte de verdad, DELAY, MASTER, EQ, LIFE y MACROS (beta61)
- **El pedido:** «a estas todavía les falta movimiento o rediseño para que tengan más coherencia con el resto; HOME lo llevaría más al estilo de KIT, y los resortes de SAMPLER más resorte».
- **HOME › TRACKS:**
  - Las seis pistas son pelotas grandes en fila, cada una de su color y del tamaño de su nivel (las muteadas, chicas y apagadas).
  - Cuando una pista suena, su pelota salta y rebota como en KIT. El fondo toma el color de la última que sonó (como mucho 3 veces por segundo; con FLASH OFF queda fijo).
  - La pista elegida lleva un anillo.
- **HOME › TRACKS 2/3 (LIFE) y 3/3 (MACROS):** antes mostraban el dibujo de otra página.
  - LIFE: las seis pistas en una ronda de pelotas que laten con su sonido. Cada perilla es una corriente de pelotitas de su color corriendo de pista a pista, tantas y tan rápidas como esté subida. STEREO abre la ronda.
  - MACROS: cada macro es una columna de pelotitas tan alta como su valor, con una pelota grande arriba que se mueve; el recorrido posible queda marcado tenue.
- **SAMPLER:** el resorte es ahora una espiral de verdad, con las vueltas de adelante en color y las de atrás oscuras y finas. En EDIT 1 cada golpe lo hace estirarse y encogerse hasta quedarse quieto. En las demás páginas del motor, KNOB 4 le pasa una onda.
- **FX › DELAY:** antes la pantalla quedaba a veces toda de un color, vacía.
  - El sonido es una pelota crema y sus repeticiones, una fila de pelotas cada vez más chicas y tenues (FEEDBACK), separadas según TIME.
  - Cada una salta en su turno, así que una ola recorre la fila.
  - TONE elige el color (de azul oscuro a amarillo) y MIX la intensidad. PING alterna arriba y abajo; DIGITAL dibuja cuadrados y REVERSE, anillos.
- **FX › MASTER:** las seis pistas giran como pelotitas alrededor de la pelota roja, más grandes y más cerca cuando suenan. CLIP, PUNCH y DUCK siguen como antes.
- **FX › EQ:** 26 columnas de pelotitas que bailan con lo que suena, simétricas sobre una línea media. Cada banda las sube o las baja en su color, y su manija es una pelota grande a la altura de su ganancia.

### 0.70 Páginas oscuras: espinas, glitches, ruido de color (beta62)
- **El pedido:** «probar de agregar algunas páginas que no sean tan simples y alegres: espinas, glitches, ruido de color».
- **FX › GATE (espinas):** antes mostraba el dibujo genérico.
  - Dos mandíbulas de púas torcidas y con ganchos, rojas desde arriba y color hueso desde abajo, intercaladas, alrededor de un garabato amarillo que es el sonido.
  - Mientras una compuerta está cerrada muerden: las púas se cierran sobre el sonido y lo aplastan. Cuando abre (se oye la cola), se separan.
  - Con los dos GATE en 0 quedan abiertas.
- **FX › STUTTER, STEPS y TRACKS (glitches):** la misma grilla de pasos, con un grano de ruido de colores encima (más denso con el STUTTER prendido). Mientras corta, bandas de la pantalla se corren de costado, cuatro por cuadro.
- **FX › TAPE (ruido de color):**
  - Estática de colores (el hiss), más densa y brillante con TAPE.
  - Con WOW las filas ondulan de costado.
  - Encima, dos bobinas negras girando, unidas por una cinta oscura.
- El ruido cambia cada 80 ms en puntitos chicos y oscuros, nunca la pantalla entera: no cuenta como destello.

### 0.71 Las skins funcionan (beta63)
- **El pedido:** «también habría que hacer funcionar los skins».
- **Por qué no andaban:** MENU › DISPLAY › COLOR guardaba la elección, pero la interfaz de las salas dibuja con sus propias tintas fijas y nunca la leía.
- **Ahora:** la skin se aplica como una transformación de color justo antes de mandar la imagen al display. Cambia todo a la vez: cabecera, dibujos, perillas y menú, en todas las páginas.
  - **JIANT:** como está dibujado.
  - **SELVA:** los tonos girados (el rojo pasa a verde, el amarillo a turquesa).
  - **CONTRAST:** invertida (fondo claro, texto oscuro).
  - **BRASA:** brasas, todo hacia el rojo y el naranja.
  - **ABISAL:** los tonos girados al revés (el rojo pasa a azul, el amarillo a violeta).
  - **HUESO:** un solo gris cálido.
  - **NEON:** más saturada.
- El cambio se ve al instante: girá KNOB 1 sobre COLOR. Queda guardada con la configuración.
- Costo: dos filas de 240 píxeles en RAM (960 B). Con JIANT no se hace ninguna cuenta extra.

### 0.72 HOME a toda altura, el resorte un rulo plano (beta64)
- **El pedido:** «en HOME las pelotas están en la mitad de la pantalla y se desperdicia espacio usable; el resorte se deshace en cada sección, queda feísimo: hacelo plano y un rulo constante».
- **HOME › TRACKS:** el piso bajó al fondo de la pantalla y las pelotas son más grandes (radio 14 a 20). Cada golpe las tira casi hasta arriba (antes, hasta la mitad).
- **El resorte del SAMPLER** (EDIT 1 y las otras páginas del motor) es una sola línea continua y plana que da vueltas: todas las vueltas del mismo tamaño, sin cortes entre secciones, de un solo color.
  - En EDIT 1, la parte del sample que se toca (START a END) va en color y el resto, apagado.
  - Sigue estirándose con el sonido y rebotando con cada golpe.
  - En las otras páginas: KNOB 1 la altura, KNOB 2 el largo y las vueltas, KNOB 3 el grosor, KNOB 4 qué tan abiertos los rulos.

### 0.73 Tinta: blanco y negro, estética apocalíptica (beta65)
- **El pedido:** «tengo un problema de identidad con este firmware, es demasiado colorido... ¿podemos tomar un camino blanco y negro?»; «un rediseño completo basado en las referencias, quedate solo con los knobs y las cosas estructurales»; «esta estética apocalíptica»; «sobre todo pantallas de glitches negros».
- **JIANT (la skin por defecto) ahora es tinta:**
  - Lo gris (texto, líneas) queda en grises.
  - Un color claro pasa a papel blanco y uno intermedio, a una trama de puntos blancos sobre negro.
  - Las salas oscuras quedan en negro y las claras en papel.
  - Las tarjetas de las perillas son blancas con el valor en negro.
- **COLOR** (el lugar de HUESO en MENU › DISPLAY › COLOR) devuelve los colores de antes. SELVA, CONTRAST, BRASA, ABISAL y NEON siguen igual.
- **Cuatro figuras para todos los dibujos.** Cada perilla mueve su figura y el sonido también.
  - **TRAMA:** píxeles gruesos en grilla, más grandes cuanto más fuerte; llenos se unen en tinta sólida. Va en negro sobre papel o en blanco sobre la noche con la grilla tenue.
    - HOME › TRACKS: las seis pistas son seis nubes que crecen con su sonido, con el número abajo; la elegida va invertida.
    - SAMPLER: el sample es una montaña de píxeles; START a END va sólido y cada voz es una columna blanca.
    - También GRAIN, ENV, LFO, SENDS, MACROS, EQ, LIFE, DELAY, CHORUS y TAPE.
  - **RAYOS:** líneas de velocidad con grano. Están en DRUM-S (una ráfaga por golpe, con el nombre del sonido), DIST, PUNCH y MORPH.
  - **DOMO:** la cúpula negra en el horizonte, el cielo girando, la luz en su base y el suelo en estrías que vienen hacia uno. Está en SPACE, MASTER, GLOBAL y los otros motores.
  - **GRIETAS:** vidrio roto, que se raja más con el sonido. Está en GATE y en los FX sin figura propia.
- **Glitch negro sobre papel:** filas corridas de costado, barras negras con goteos abajo y un código de barras al pie.
  - Salta con cada golpe en HOME, SAMPLER, DELAY, CHORUS, TAPE y SENDS.
  - En STUTTER, mientras corta, se desplazan bandas de la pantalla.
  - Se renueva cada 110 ms en bandas, nunca la pantalla entera.
- **Sin cambios:** la grilla de pasos, el piano roll, las escalas, la lista de proyectos, ARP, los sonidos del kit y REC/TRIM conservan su forma y salen en blanco y negro.
- **Espacio:** quedan 10.9 KB libres en el firmware (se sacaron los dibujos viejos).

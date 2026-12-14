# Traspaso JIANT FM → Grok (2026-12-14)

Este archivo es solo un traspaso: no publica nada. Escribile a Juan en español rioplatense, corto.

## Estado
- **Beta publicada:** V10.9.24 (`dabb8c3`). Instalador: https://juanjiant-bit.github.io/JIANT/preview/webapp/installer/
- **V10.9.25** (`95390fc` en `codex/v66-clean`, `8e12986` en `codex/visual-ui`; los dos con el mismo árbol): la página visual manda solo las celdas que cambian. Antes mandaba la pantalla entera en cada cuadro, unos 77 ms por el bus de 12 MHz, y eso hacía entrecortadas las animaciones.
  - Juan pidió publicarla **directo como pública** en cuanto el CI "V23 editing and WEST beta" esté verde.
  - Si esta sesión no llegó a publicarla, seguí los pasos de abajo.
- **Pública ahora:** V10.9.20 (`b03fa18`).

## Qué trae desde la V10.9.20 (betas V10.9.21–V10.9.25)
- Página visual sin lag: zoom de números optimizado y glifos fuera de la banda descartados.
- No queda nada detrás de los cuatro parámetros. El nombre del preset y el del acorde van abajo de todo.
- Modo SLOW: arranca en 70 % de CPU (vuelve bajo 60 %) y en SLOW los dibujos van a 20 cuadros por segundo.
- Cada parámetro queda en el lugar de su perilla aunque la página tenga menos de cuatro.
- **ARRANGE es una grilla** (compás × pista):
  - K1: compás. K2: carril (SONG, T1–T6, SCENE).
  - En una pista: K3 la parte (pasando la D, calla) y K4 la variación.
  - F3–B3 pintan; OCT+ copia el compás anterior; OCT− vuelve la casilla a la parte del tramo.
  - Al editar, los tramos se parten y se unen solos. El límite son 16 tramos.
- **REC en ARRANGE** (también con SAVE + E5): cada parte tocada queda como un tramo. **JAM y TAKE ya no están.**
- **OCTAVE** en EDIT › LEVEL, KNOB 4: TRANS en octavas, de −2 a +2.

## Reglas del firmware (Juan)
- Nunca sacar nada en silencio.
- El CPU no puede subir para quien no usa una función.
- Código de terceros: solo ideas.
- No poner ids de modelo en los commits.
- Cada commit va a `codex/v66-clean` y a `codex/visual-ui`.
- Publicar = push a `main` desde un worktree aparte de main.
- Las betas se publican cuando el CI está verde. Una versión pública necesita el OK de Juan. Para la V10.9.25 ya lo dio.
- Compilar: `AC79_SDK=… JIELI_TOOLCHAIN=… python3 tools/build.py`, y después `git checkout tools/audio_map.txt`. La excepción es un re-pin: con `FELUCCA_REPIN=1` se commitean juntos `audio_layout.txt` y `audio_map.txt`.
- Si aparece "layout gap … exceeds", agregar la función a `late_fns` en `tools/build.py`.
- Tests: `cc -O1 -w -Itests -Ibuild/gen -Ifirmware/src tests/ui_test.c -lm` y `tests/jam_test.c`.
  - `rec_play_test`, `anim_test` y otros que no corre el CI ya fallaban antes.

## Publicar la V10.9.25 como pública (en main)
1. Los sha256 de `build/felucca.fwsc` y `build/emu/felucca.wasm` están en los logs de los jobs del run del CI.
2. `web/PUBLIC_RELEASE.json`:
   - `source` = commit completo de v66-clean
   - `version` = "V10.9.25"
   - `candidate_run_id` = el run del CI
   - `released_site_run` = el último "Publish verified ADD beta" con éxito
   - `previous_public_source` = b03fa18011f4c11decd382a4f08c9661566ca93b
   - `sha256` y `emulator_sha256` = los de los logs
3. `web/STABLE` y `web/EMULATOR` = el commit completo.
4. `web/CLASSIC`: agregar arriba `b03fa18011f4c11decd382a4f08c9661566ca93b  # V10.9.20`.
5. `web/VERSION_NOTES.json`: entrada V10.9.25 con `status: public` (copiar la de V10.9.24 y cambiar el summary).
6. README, CHANGELOG (EN/ES) y docs/MANUAL (EN/ES): entrada "New in V10.9.25 (since V10.9.20)" con lo de arriba. Avisar en compatibilidad que JAM y TAKE ya no están.
7. Verificar:
   - el workflow "Publish public firmware release" en verde;
   - https://juanjiant-bit.github.io/JIANT/emu/ muestra `<small class="version">V10.9.25`.

## Pendiente (pedidos de Juan)
- Ampliar ARRANGE a 32 tramos: índice v5, NSONG_IDX 6, mudar `song_idx` al pool (RAM), migración desde v4, backup del Studio.
- Comandos de guardado:
  - HOME+SAVE: proyecto. SEQ+SAVE: secuencia (después F3–B3 elige A–D). EDIT+SAVE: preset. REC+HOME: REC de ARRANGE.
  - Cada uno muestra en grande qué está haciendo.
  - Página COMMANDS en SAVE.
  - CLEAR ALL (hoy SEQ+REC) pasa a SAVE › TOOLS.
- Sacar el código muerto de JAM y TAKE para liberar flash. Quedan unos 800 B libres.
- REC con grabación abierta hasta el límite: Juan nunca aclaró cómo lo quiere.
- Diferencia previa de 36 píxeles en la página MOD entre un dibujo forzado y uno normal. Es menor, pero vale revisarla.

## La V10.9.25 se publicó como pública (Juan: "Funciona perfecto")

## Pedidos nuevos de Juan para DRUM-X (2026-12-14), todavía sin empezar
1. **Una forma de onda distinta en A y en B, con MORPH por forma de onda.**
   - Juan quiere recorrer un ciclo e interpolar punto a punto hacia los valores de la otra forma de onda.
   - Tiene que ser muy liviano: el CPU no puede subir para quien no lo usa.
   - Idea: dos tablas de un ciclo con la misma cantidad de puntos (por ejemplo 256) y una interpolación lineal por muestra. Por cada muestra eso cuesta una lectura extra y una multiplicación (`a + (b - a) * morph >> 15`).
   - Además, que los usuarios puedan subir sus wavetables a DRUM-X o generarlas en el Studio. Se puede reusar el mecanismo de tablas de usuario de WAVE (U1–U6) y el protocolo del editor.
2. **El volumen salta al doble o al triple** al pasar de las formas de onda nativas de DRUM-X a las wavetables nuevas (las generadas desde float). Hay que normalizar el pico o el RMS de esas tablas al nivel de las nativas.
3. **El selector de lado A/B está lejos del principio del editor** de DRUM-X. Tiene que ir al principio de las páginas de edición, en la primera página o en KNOB 1 de la primera página del sonido.

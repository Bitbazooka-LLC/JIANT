# Traspaso EAR (para Grok)

Rama de trabajo: `ear/base` (repo juanjiant-bit/JIANT). Studio vive en `main` (web/studio/ear).

## Estado
- **beta118** publicada: firmware + emulador en el artifact privado de Juan y fusionada a Studio (PR #426).
  Si https://juanjiant-bit.github.io/JIANT/studio/ear/firmware/versions.json todavía dice beta117, el job
  "emulator" de Pages quedó colgado: re-correr los jobs fallidos
  (`gh api -X POST repos/juanjiant-bit/JIANT/actions/runs/<id>/rerun-failed-jobs`).
- beta118 = ARRANGE como grilla compás × pista, REC en ARRANGE, perilla OCTAVE (EDIT > LEVEL KNOB 4, −3..+3),
  portado de FM V10.9.23/24. Probado en emulador, **no probado en el aparato**.

## Qué verificar en el aparato (beta118)
1. SAVE + G5 abre ARRANGE; KNOB 1 compás, KNOB 2 carril (tira, T1..T6, escenas).
2. En T1..T6: F3..B3 pintan A..D, C4 ALL; KNOB 3 parte (más allá de ALL = silencio), KNOB 4 variación;
   OCT+ copia el compás anterior, OCT− limpia la celda.
3. REC en ARRANGE: arranca PLAY, F3..C4 saltan de parte al próximo compás, REC o STOP termina → filas nuevas.
4. OCTAVE cambia el transpose por octavas sin perder los semitonos.
5. Noir y Color: la grilla se lee, sin parpadeos ni inversiones; fluidez de UI igual que antes.

## Build
`env FELUCCA_REPIN=1 JIELI_TOOLCHAIN=<toolchain> [EAR_COLOR=1] ./build.sh` (Color primero, Noir último).
Espacio: **Noir 164 B libres, Color 1164 B**. Lo próximo en Noir necesita liberar espacio
(tools/size_fns.py ya compila para tamaño GEN/RAND/ROOM/PADS/CHOP/editor_smp/seq_pads;
ui_play.c NO, porque dibuja cada cuadro — liberaría ~3.4 KB pero hay que medir fluidez en el aparato).
No commitear tools/audio_layout.txt ni tools/audio_map.txt.

## Reglas de Juan
- Responder en castellano. Cada perilla tiene que hacer algo.
- Nada de estrobos ni inversiones (epilepsia); glitch máx. 3 eventos/s.
- Sin líneas negras entre píxeles.
- Fusionar a main (Studio) solo con aprobación explícita de Juan para ese PR. Nunca force-push.
- Al publicar, mandarle: el instalador HTML standalone y el link del emulador de Studio
  https://juanjiant-bit.github.io/JIANT/studio/ear/emu/

## Pendiente
- Probar beta118 en el aparato (lista de arriba).
- UI etapa 2: salas una por una y sacar páginas heredadas.
- Página PUNCH para SAMPLER/GRAIN/RADIO, animación de arranque, domar FEEDBK.

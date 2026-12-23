# JIANT SMK Rescue — LÉEME

App de Android que cambia el firmware de un **M-VAVE SMK-37 Pro / Elite que ya tiene JIANT**. Las versiones de JIANT para
el SMK-37 no escriben en su memoria, así que no pueden actualizarse ni volver a M-VAVE por USB (docs/SMK37.md). Esta app
usa el modo de arranque del chip (WL80UBOOT, 4C4A:8057), con el teléfono y un cable OTG. No hace falta un RP2040.

> **Estado: 0.3 (trae JIANT FM V10.9.56 y JIANT BYTE v1.9.7, cada uno normal o arrancando como controlador MIDI). En un SMK-37 Pro real entró a UBOOT y contestó (clave 980F, memoria 856014); leer y escribir, sin probar.** El protocolo es el de `rescue/firmware` (FM-1); la lógica está probada
> contra un SMK-37 simulado (`test/run.sh`). Bajo tu responsabilidad.

## Uso
1. Prendé el SMK-37 **sin tocar nada**, esperá la pantalla de JIANT y conectalo al teléfono (OTG).
2. Mantené **OCTAVE − y OCTAVE +** 5 s, hasta que diga UBOOT. (Apretadas al prender, abren la calibración: no es eso.)
3. **Leer y guardar la copia**: lee 1 MB dos veces y lo guarda en Descargas/JIANT-SMK37. No escribe nada.
4. Elegí: JIANT FM, JIANT FM MIDI, un `.fwsc` (el oficial V016 de M-VAVE para tu modelo) o volver a la copia.

## Qué escribe
Solo sectores de `0x04000..0x9CFFF` (el firmware) y, con JIANT, `0x9D000..0xACFFF` (la segunda parte de su código).
Nunca el arranque (`0x00000..0x03FFF`), el emparejamiento Bluetooth, la calibración, el mapa de teclas ni los recursos de
fábrica. Antes comprueba: chip y memoria, dos lecturas iguales, el arranque, el firmware instalado, el modelo, el mapa de
memoria y los CRC del paquete; para el oficial, que su arranque sea el mismo que tiene el teclado.

La cabecera del firmware se borra primero y se escribe última; una escritura cortada se retoma con la misma app.

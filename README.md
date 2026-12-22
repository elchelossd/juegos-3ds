# Juegos para New Nintendo 3DS

| Carpeta | Qué es |
|---|---|
| `abuse-3ds/` | Port de Abuse (1995). Detalles en `README-3DS.md`. |
| `last-call/` | Last Call, juego original (antes "La última ronda"). |
| `mundo-abierto/` | Imágenes de la idea de mundo abierto. |

## Compilar
Hace falta devkitARM con libctru y las herramientas de 3DS (`DEVKITPRO` y `DEVKITARM` en el entorno).
En la carpeta de cada juego:

- `make` crea el `.3dsx`.
- `make cia` crea el `.cia`; necesita `makerom` (github.com/3DSGuy/Project_CTR) y
  `bannertool` (github.com/carstene1ns/3ds-bannertool) en el PATH.

Los `.3dsx` y `.cia` no se guardan aquí porque se generan con esos comandos.

## Origen y licencias
- Abuse parte de github.com/Xenoveritas/abuse, commit `be3f22ea777e657bf171c68d94da8b481975c9e1`. Licencias en `abuse-3ds/COPYING*`.
- Parte de sus efectos viene de Freedoom (BSD): `abuse-3ds/tools/audio/freedoom/`.
- `abuse-3ds/tools/prueba/` tiene los guiones de prueba en PC; sus rutas hay que adaptarlas.

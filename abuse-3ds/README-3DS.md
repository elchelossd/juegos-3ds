# Abuse para New Nintendo 3DS

Port de Abuse (Crack dot Com, 1995) a partir de https://github.com/Xenoveritas/abuse.
Motor y niveles de dominio publico; partes de SDL port GPL v2+; `src/lol` WTFPL (ver COPYING).

- `src/n3ds/`: capa propia. `platform_3ds.cpp` (consola), `platform_host.cpp` (prueba en PC sin ventana),
  `video.cpp`, `event.cpp` (controles), `hud.cpp` (pantalla de abajo), `setup.cpp`, `sound.cpp` (mezclador).
- `make` genera `abuse-3ds.3dsx` (necesita DEVKITPRO y DEVKITARM).
- `make -f host.mk` genera `abuse-host`, con AddressSanitizer; ver el guion en `platform_host.cpp`.
- Partidas, brillo y registro: `sdmc:/3ds/abuse/` (`log.txt` sirve para diagnosticar fallos).

## Sonido
- `tools/audio/gen_sfx.py` -> `data/sfx` y `tools/audio/gen_music.py` -> `data/music` (musica original de este port).
- Parte de los efectos usa grabaciones del proyecto Freedoom, licencia BSD de 3 clausulas:
  ver `tools/audio/freedoom/COPYING.adoc` y `CREDITS`; copia dentro del .3dsx en `romfs:/licencias/`.
- En PC, `ABUSE_AUDIO=archivo.pcm` graba lo que sonaria. El volumen se guarda en `/3ds/abuse/volume.txt`.

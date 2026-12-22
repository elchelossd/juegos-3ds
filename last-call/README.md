# Last Call
Juego para New Nintendo 3DS (homebrew). Se compila con `make` (devkitARM, libctru, citro2d).

- `source/`: codigo. `game.c` son las reglas, `lines.def` los dialogos, `draw.c` las pantallas.
- `host/`: herramientas y pruebas en PC. `art.js` dibuja el arte, `gen_music.py` la musica, `gen_audio.py` los efectos, `gen_voice.py` la voz.
- `cia/`: icono y ficha para el menu HOME (`make cia`, necesita makerom y bannertool).

Voz: sintetizada con Kokoro-82M (Apache 2.0). Arte, musica, efectos y textos: originales del proyecto.

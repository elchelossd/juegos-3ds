#pragma once
#include "sfx.h"
bool audio_init(void); // false si falta dspfirm.cdc u otro error: el juego sigue sin sonido
void audio_update(const Game *was, const Game *now, float time);
float audio_mouth(void); // volumen de la voz en este instante, 0..1
bool audio_toggle_music(void);
bool audio_toggle_voice(void);
void audio_exit(void);

#pragma once
#include "game.h"
typedef struct { float time, mouth; bool english, sound, voice, music; } Ui; // mouth: volumen de la voz, 0..1
void draw_top(const Game *g, const Ui *u, float eye); // eye: -1..1, desplazamiento 3D
void draw_bottom(const Game *g, const Ui *u);

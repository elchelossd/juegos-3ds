// Que sonidos tocan segun lo que cambio en el juego. Sin dependencias de la 3DS.
#pragma once
#include "game.h"
enum { FX_CLICK, FX_SWAP, FX_CLINK, FX_GULP, FX_CARD, FX_WIN, FX_LOSE, FX_COIN, FX_CANDLE, NFX };
unsigned sfx_events(const Game *was, const Game *now); // un bit por efecto

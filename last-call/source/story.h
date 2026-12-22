#pragma once
#include "game.h"
typedef struct { const char *title, *text[4]; } Ending;
typedef struct { int group; const char *en, *es; } Line;
extern const char *const nightName[4];
extern const Ending endingInfo[NENDINGS];
extern const Line lines[];
extern const int nlines;
int story_pages(int scene);
int game_line(const Game *g);                        // frase actual de Brasa, o -1 si calla
int voice_event(const Game *was, const Game *now);   // frase que empieza ahora, o -1

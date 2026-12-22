// Reglas del juego. Sin dependencias de la 3DS: tambien se compila en PC para probarlas.
#pragma once
#include <stdbool.h>
#define MY_LIMIT 20
#define LAST_DUEL 9     // tres noches de tres duelos
#define MAX_CANDLES 3
enum { ST_TITLE, ST_STORY, ST_OFFER, ST_SHUFFLE, ST_PICK, ST_DRINK, ST_WIN, ST_LOSE, ST_DRAW, ST_SAVED, ST_SHOP, ST_CHOICE, ST_ENDING };
enum { CARD_PEEK, CARD_WATER, CARD_DOUBLE, CARD_ICE, CARD_TRADE, NCARDS };
#define ITEM_CANDLE NCARDS
#define NITEMS (NCARDS + 1)
enum { END_DISHES, END_SUBSTITUTE, END_PAID, END_SHIFT, END_LAST, NENDINGS };
typedef struct {
	int talk;                      // elige la variante de cada frase
	int entered;                   // cuenta los cambios de estado
	int state; float t;            // estado y segundos dentro de el
	int glass[3]; bool peeked[3];  // graduacion por posicion
	int veil;                      // vaso tapado en la oferta (-1: ninguno)
	int swapA, swapB, swapsLeft; float swapT, swapDur;
	int me, her, herLimit;         // puntos de borrachera
	float meShown, herShown;       // valores animados para los medidores
	int myPick, herPick, myDrink, herDrink;
	int match, best, coins, reward, changes;
	int cards[NCARDS]; int newCard; bool peeking, doubled, iced, trading;
	int candles, burned;           // vidas, y cuantas se han gastado en la partida
	int story, page;               // escena 0-2: noches, 3: final
	int ending; unsigned endings;  // finales vistos, un bit por final
	bool endless;
	unsigned rng;
} Game;
void game_init(Game *g, unsigned seed);
void game_update(Game *g, float dt);
void game_confirm(Game *g);         // boton principal
void game_skip(Game *g);            // saltar la escena
void game_change(Game *g);          // cambiar los vasos
void game_glass(Game *g, int slot); // tocar un vaso
void game_card(Game *g, int card);
void game_buy(Game *g, int item);
void game_choose(Game *g, bool freeHer);
void game_endless(Game *g);         // se abre al terminar la historia
bool game_endless_open(const Game *g);
int  game_change_cost(const Game *g);
int  game_price(int item);
bool game_can_buy(const Game *g, int item);
int  game_night(const Game *g);     // 0, 1 o 2
void game_touch(Game *g, int x, int y); // pantalla tactil, 320x240

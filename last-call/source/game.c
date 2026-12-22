#include "game.h"
#include "story.h"
#include <string.h>
static int rnd(Game *g, int n) {
	g->rng ^= g->rng << 13; g->rng ^= g->rng >> 17; g->rng ^= g->rng << 5;
	return (int)(g->rng % (unsigned)n);
}
static void go(Game *g, int s) { g->state = s; g->t = 0; g->entered++; g->talk = rnd(g, 840); }
int game_night(const Game *g) { int n = (g->match - 1) / 3; return n > 2 ? 2 : n; }
static void deal(Game *g) { // tres graduaciones distintas: 1-9, o 2-10 en la noche 3
	int extra = game_night(g) == 2;
	for (int i = 0; i < 3; i++) {
		bool rep;
		do { g->glass[i] = 1 + extra + rnd(g, 9); rep = false;
			for (int j = 0; j < i; j++) rep |= g->glass[j] == g->glass[i];
		} while (rep);
	}
	g->veil = game_night(g) ? rnd(g, 3) : -1;
}
static void new_round(Game *g) {
	deal(g); memset(g->peeked, 0, sizeof g->peeked);
	g->changes = 0; g->peeking = g->doubled = g->iced = g->trading = false; g->myPick = g->herPick = -1;
	go(g, ST_OFFER);
}
static void new_match(Game *g) {
	g->me = g->her = 0; g->herLimit = 18 + 2 * g->match + (g->match > LAST_DUEL ? 4 * (g->match - LAST_DUEL) : 0); // el infinito siempre acaba
	new_round(g);
}
static void scene(Game *g, int s) { g->story = s; g->page = 0; go(g, ST_STORY); }
static void new_run(Game *g, bool endless) {
	g->endless = endless; g->match = 1; g->coins = 3; g->candles = 1; g->burned = 0;
	g->me = g->her = 0; g->herLimit = 20;
	for (int i = 0; i < NCARDS; i++) g->cards[i] = i <= CARD_DOUBLE;
	if (endless) new_match(g); else scene(g, 0);
}
static void to_title(Game *g) { g->me = g->her = 0; g->match = 1; go(g, ST_TITLE); }
static void finish(Game *g, int e) { g->ending = e; g->endings |= 1u << e; go(g, ST_ENDING); }
void game_init(Game *g, unsigned seed) {
	memset(g, 0, sizeof *g); g->rng = seed ? seed : 1; g->match = 1; g->herLimit = 20;
	g->myPick = g->herPick = g->veil = -1;
}
int game_change_cost(const Game *g) { return g->changes; }
void game_change(Game *g) {
	if (g->state != ST_OFFER || g->coins < g->changes) return;
	g->coins -= g->changes++; deal(g);
}
int game_price(int item) { static const int p[NITEMS] = {3, 3, 5, 4, 5, 8}; return p[item]; }
bool game_can_buy(const Game *g, int i) {
	if (g->coins < game_price(i)) return false;
	return i == ITEM_CANDLE ? g->candles < MAX_CANDLES : g->cards[i] < 9;
}
void game_buy(Game *g, int i) {
	if (g->state != ST_SHOP || i < 0 || i >= NITEMS || !game_can_buy(g, i)) return;
	g->coins -= game_price(i);
	if (i == ITEM_CANDLE) g->candles++; else g->cards[i]++;
}
bool game_endless_open(const Game *g) { return g->endings >> END_PAID; }
void game_endless(Game *g) { if (g->state == ST_TITLE && game_endless_open(g)) new_run(g, true); }
static void story_done(Game *g) { if (g->story == 3) go(g, ST_CHOICE); else new_match(g); }
void game_skip(Game *g) { if (g->state == ST_STORY) story_done(g); }
void game_choose(Game *g, bool freeHer) {
	if (g->state == ST_CHOICE && g->t > 0.4f) finish(g, !freeHer ? END_PAID : g->burned ? END_SHIFT : END_LAST);
}
static void next_swap(Game *g) {
	g->swapA = rnd(g, 3); g->swapB = (g->swapA + 1 + rnd(g, 2)) % 3; g->swapT = 0;
}
void game_confirm(Game *g) {
	bool ready = g->t > 0.6f; // evita saltarse un resultado con un toque doble
	switch (g->state) {
	case ST_TITLE: new_run(g, false); break;
	case ST_STORY: if (++g->page >= story_pages(g->story)) story_done(g); break;
	case ST_OFFER:
		g->swapsLeft = 3 + g->match; if (g->swapsLeft > 9) g->swapsLeft = 9;
		g->swapDur = 0.50f - 0.035f * g->match; if (g->swapDur < 0.18f) g->swapDur = 0.18f;
		next_swap(g); go(g, ST_SHUFFLE); break;
	case ST_WIN: if (ready) { if (!g->endless && g->match == LAST_DUEL) scene(g, 3); else go(g, ST_SHOP); } break;
	case ST_SHOP:
		if (g->t < 0.4f) break;
		g->match++;
		if (!g->endless && g->match % 3 == 1) scene(g, game_night(g)); else new_match(g);
		break;
	case ST_DRAW: case ST_SAVED: if (ready) new_match(g); break;
	case ST_LOSE: if (ready) { if (g->endless) to_title(g); else finish(g, game_night(g) == 2 ? END_SUBSTITUTE : END_DISHES); } break;
	case ST_ENDING: if (ready) to_title(g); break;
	}
}
void game_glass(Game *g, int s) {
	if (g->state != ST_PICK || s < 0 || s > 2) return;
	if (g->peeking) {
		if (g->peeked[s]) return;
		g->peeked[s] = true; g->peeking = false; g->cards[CARD_PEEK]--; return;
	}
	int a = (s + 1) % 3, b = (s + 2) % 3;
	int lo = g->glass[a] < g->glass[b] ? a : b, hi = a + b - lo;
	int smart = 15 + 8 * g->match; if (smart > 80) smart = 80; // % de veces que acierta
	bool sharp = rnd(g, 100) < smart || rnd(g, 2);
	if (g->trading) { g->herPick = s; g->myPick = sharp ? hi : lo; } // ella elige por ti, y no es amable
	else { g->myPick = s; g->herPick = sharp ? lo : hi; }
	g->myDrink = g->glass[g->myPick]; if (g->iced) g->myDrink = (g->myDrink + 1) / 2;
	g->herDrink = g->glass[g->herPick] * (g->doubled ? 2 : 1);
	g->me += g->myDrink; g->her += g->herDrink;
	go(g, ST_DRINK);
}
void game_card(Game *g, int c) {
	if (g->state != ST_PICK || c < 0 || c >= NCARDS || !g->cards[c]) return;
	if (c == CARD_PEEK) { g->peeking = !g->peeking; return; } // se gasta al mirar
	g->peeking = false;
	bool *flag = c == CARD_DOUBLE ? &g->doubled : c == CARD_ICE ? &g->iced : c == CARD_TRADE ? &g->trading : 0;
	if (flag) { if (*flag) return; *flag = true; }
	else { if (!g->me) return; g->me -= 4; if (g->me < 0) g->me = 0; }
	g->cards[c]--;
}
static void approach(float *v, float to, float d) {
	if (*v < to) { *v += d; if (*v > to) *v = to; } else { *v -= d; if (*v < to) *v = to; }
}
void game_update(Game *g, float dt) {
	g->t += dt;
	if (g->state != ST_DRINK || g->t > 0.9f) {
		approach(&g->meShown, g->me, 16 * dt); approach(&g->herShown, g->her, 16 * dt);
	}
	if (g->state == ST_SHUFFLE) {
		if (g->t < 0.5f) return; // un momento para memorizar
		g->swapT += dt / g->swapDur;
		if (g->swapT >= 1) {
			int v = g->glass[g->swapA]; g->glass[g->swapA] = g->glass[g->swapB]; g->glass[g->swapB] = v;
			if (--g->swapsLeft > 0) next_swap(g); else { g->swapT = 0; go(g, ST_PICK); }
		}
	} else if (g->state == ST_DRINK && g->t > 2.8f) {
		bool m = g->me >= MY_LIMIT, h = g->her >= g->herLimit;
		if (m && h) go(g, ST_DRAW);
		else if (m && g->candles) { g->candles--; g->burned++; go(g, ST_SAVED); }
		else if (m) go(g, ST_LOSE);
		else if (h) {
			g->reward = 4 + game_night(g) + (g->her >= g->herLimit + 5 ? 2 : 0); g->coins += g->reward;
			g->newCard = rnd(g, NCARDS); if (g->cards[g->newCard] < 9) g->cards[g->newCard]++;
			if (g->match > g->best) g->best = g->match; // al ganar, por si sales a media racha
			go(g, ST_WIN);
		} else new_round(g);
	}
}
void game_touch(Game *g, int x, int y) {
	switch (g->state) {
	case ST_TITLE:
		if (game_endless_open(g) && y >= 160 && x >= 164) game_endless(g); else game_confirm(g);
		break;
	case ST_STORY: if (y >= 180 && x >= 220) game_skip(g); else game_confirm(g); break;
	case ST_OFFER: if (y >= 180) { if (x < 160) game_confirm(g); else game_change(g); } break;
	case ST_PICK:
		if (y >= 172) game_card(g, x * NCARDS / 320); else if (y >= 50) game_glass(g, x * 3 / 320);
		break;
	case ST_SHOP:
		if (y >= 192) game_confirm(g); else if (y >= 48) game_buy(g, x * 3 / 320 + (y >= 120 ? 3 : 0));
		break;
	case ST_CHOICE: if (y >= 100) game_choose(g, x >= 160); break;
	case ST_SHUFFLE: case ST_DRINK: break;
	default: game_confirm(g);
	}
}

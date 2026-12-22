// Juega un duelo entero y cuenta los efectos que se disparan.
#include "../source/sfx.h"
#include <assert.h>
#include <stdio.h>
int main(void) {
	Game g; game_init(&g, 99); int n[NFX] = {0}, rounds = 0, swaps = 0, ends = 0, wins = 0, cards = 0, saved = 0;
	for (int f = 0; f < 200000; f++) {
		Game was = g;
		if (f % 40 == 0) {
			if (g.state == ST_PICK) { if (g.cards[CARD_DOUBLE] && !g.doubled) { game_card(&g, CARD_DOUBLE); cards++; } else { game_glass(&g, f/40%3); rounds++; } }
			else { if (g.state == ST_OFFER) swaps += g.match + 3 > 9 ? 9 : g.match + 3; game_confirm(&g); }
		}
		game_update(&g, 1/60.f);
		if (g.state != was.state) { wins += g.state == ST_WIN || (g.state == ST_ENDING && g.ending >= END_PAID); saved += g.state == ST_SAVED; ends += g.state == ST_LOSE || g.state == ST_DRAW; }
		unsigned e = sfx_events(&was, &g); for (int i = 0; i < NFX; i++) n[i] += e >> i & 1;
	}
	printf("rondas %d brindis %d tragos %d | mezclas %d/%d | cartas %d/%d | ganar %d/%d perder %d/%d\n", rounds, n[FX_CLINK], n[FX_GULP], swaps, n[FX_SWAP], cards, n[FX_CARD], wins, n[FX_WIN], ends, n[FX_LOSE]);
	assert(n[FX_CLINK] == rounds && rounds - n[FX_GULP] <= 1 && swaps - n[FX_SWAP] <= 9 && swaps >= n[FX_SWAP] && cards == n[FX_CARD] && wins == n[FX_WIN] && ends == n[FX_LOSE] && saved == n[FX_CANDLE] && saved > 0);
	puts("OK");
}

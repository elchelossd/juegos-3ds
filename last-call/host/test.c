// Prueba las reglas en PC: simula partidas completas y comprueba invariantes.
#include "../source/game.h"
#include <assert.h>
#include <stdio.h>
static unsigned R = 1; static int rr(int n) { R = R*1103515245u + 12345; return (R >> 16) % n; }
static void play(int track, bool endless) { // track: % de veces que sigue bien los vasos
	int N = 6000, clears = 0, won = 0, end[NENDINGS] = {0}; Game g;
	for (int r = 0; r < N; r++) {
		game_init(&g, r*2654435761u + 7); if (endless) { g.endings = 1u << END_PAID; game_endless(&g); } else game_confirm(&g);
		for (int steps = 0;; steps++) {
			assert(steps < 200000); int st = g.state;
			if (st == ST_TITLE) break;
			if (st == ST_PICK) {
				bool sees = rr(100) < track; int lo = 0, hi = 0;
				for (int i = 1; i < 3; i++) { if (g.glass[i] < g.glass[lo]) lo = i; if (g.glass[i] > g.glass[hi]) hi = i; }
				if (track) { if (g.me >= 6) game_card(&g, CARD_WATER); if (g.me >= 12) { game_card(&g, CARD_ICE); } if (sees && g.me >= 8) { game_card(&g, CARD_DOUBLE); game_card(&g, CARD_TRADE); }
					if (!sees && g.cards[CARD_PEEK]) { game_card(&g, CARD_PEEK); game_glass(&g, lo); assert(g.peeked[lo] && !g.peeking); sees = true; } }
				int before = g.cards[CARD_PEEK]; game_glass(&g, !sees ? rr(3) : g.trading ? hi : lo); assert(g.state == ST_DRINK && g.cards[CARD_PEEK] == before);
			} else if (st == ST_SHOP && track) { game_buy(&g, ITEM_CANDLE); if (g.candles == MAX_CANDLES || g.match > 5) for (int k = 0; k < 4; k++) game_buy(&g, rr(NCARDS)); game_confirm(&g); }
			else if (st == ST_CHOICE) game_choose(&g, r & 1);
			else if (st != ST_SHUFFLE && st != ST_DRINK) { if (st == ST_OFFER && rr(5) == 0) game_change(&g); game_confirm(&g); }
			
			if (g.state == ST_ENDING && st != ST_ENDING) { end[g.ending]++; clears += g.ending >= END_PAID; }
			int sum = g.glass[0]+g.glass[1]+g.glass[2]; st = g.state; game_update(&g, 0.05f); if (st == ST_DRINK && g.state == ST_WIN) won++;
			if (st == ST_SHUFFLE) assert(sum == g.glass[0]+g.glass[1]+g.glass[2]);
			assert(g.coins >= 0 && g.me >= 0 && g.candles >= 0 && g.candles <= MAX_CANDLES);
			assert(endless || g.match <= LAST_DUEL);
			for (int c = 0; c < NCARDS; c++) assert(g.cards[c] >= 0 && g.cards[c] <= 9);
		}
	}
	printf("%s sigue %3d%%: termina %4.1f%%, finales", endless ? "infinito" : "historia", track, 100.0*clears/N);
	for (int i = 0; i < NENDINGS; i++) printf(" %d", end[i]);
	if (endless) printf(", racha media %.1f", (double)won/N);
	puts("");
}
static void taps(void) { // toques y botones al azar: nada debe romperse
	Game g; game_init(&g, 3); g.endings = 31; unsigned seen = 0;
	for (int i = 0; i < 3000000; i++) {
		if (rr(3) == 0) game_touch(&g, rr(320), rr(240));
		if (rr(40) == 0) game_skip(&g);
		if (rr(40) == 0) game_change(&g);
		game_update(&g, 0.05f); seen |= 1u << g.state; assert(g.coins >= 0 && g.me >= 0);
	}
	printf("toques al azar OK, estados vistos %#x\n", seen);
}
int main(void) { int t[] = {0, 50, 75, 90, 100}; for (int i = 0; i < 5; i++) play(t[i], false); play(75, true); taps(); puts("OK"); }

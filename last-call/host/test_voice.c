// Recorre partidas al azar: toda frase debe poder salir, sonar una vez por entrada y tener su audio.
#include "../source/story.h"
#include <assert.h>
#include <stdio.h>
int main(void) {
	static int heard[200]; Game g; game_init(&g, 77); g.endings = 31; unsigned R = 9; int events = 0, max = 0;
	for (int i = 0; i < 6000000; i++) {
		Game was = g; R = R*1103515245u + 12345; int r = R >> 16;
		if (g.state == ST_PICK) { if (r % 9 == 0) game_card(&g, r / 9 % NCARDS); else if (r % 9 < 3) { int k = r / 9 % 3; if (r % 9 == 1 || i > 3000000) for (int j = 0; j < 3; j++) if (g.glass[j] < g.glass[k]) k = j; game_glass(&g, k); } }
		else if (g.state == ST_CHOICE) game_choose(&g, r & 1);
		else if (g.state == ST_SHOP && r % 3) game_buy(&g, r % NITEMS);
		else if (r % 4 == 0) game_confirm(&g);
		game_update(&g, .05f); int l = voice_event(&was, &g);
		if (l >= 0) { assert(l < nlines && l == game_line(&g)); heard[l]++; events++; }
		if (g.entered == was.entered && game_line(&g) == game_line(&was)) assert(l < 0);
	}
	int missing = 0;
	for (int i = 0; i < nlines; i++) {
		char p[64]; snprintf(p, sizeof p, "romfs/voice/%02d.pcm", i); FILE *f = fopen(p, "rb"); assert(f); fseek(f, 0, SEEK_END); int n = ftell(f); fclose(f);
		assert(n > 8000 && n % 2 == 0 && n <= 512*1024); if (n > max) max = n;
		if (!heard[i]) { missing++; printf("nunca sale: %s\n", lines[i].en); }
	}
	printf("%d frases, %d sin salir, %d eventos, la mayor %d KB\n", nlines, missing, events, max/1024); return missing;
}

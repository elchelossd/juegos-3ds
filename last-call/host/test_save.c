#include "../source/save.h"
#include "../source/game.h"
#include <assert.h>
#include <stdio.h>
int main(int c, char **v) { const char *p = v[c-1]; int b; unsigned e; remove(p);
	save_load(p, &b, &e); assert(!b && !e); assert(save_store(p, 12, 5)); save_load(p, &b, &e); assert(b == 12 && e == 5);
	FILE *f = fopen(p, "w"); fputs("ronda1 7 .\n", f); fclose(f); save_load(p, &b, &e); assert(b == 7 && !e); // guardado anterior
	const char *bad[] = {"", "ronda1 1", "ronda1 -4 .", "basura", "ronda2 3 1", "ronda2 3 99 .", "ronda2 99999 1 ."};
	for (int i = 0; i < 7; i++) { f = fopen(p, "w"); fputs(bad[i], f); fclose(f); save_load(p, &b, &e); assert(!b && !e); }
	assert(!save_store("/no/existe/x", 1, 0)); puts("guardado OK"); }

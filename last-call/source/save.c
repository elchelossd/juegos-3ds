#include "save.h"
#include "game.h"
#include <stdio.h>
void save_load(const char *path, int *best, unsigned *endings) {
	char b[64] = ""; int v = 0; unsigned e = 0; char end = 0; *best = 0; *endings = 0;
	FILE *f = fopen(path, "r"); if (!f) return;
	if (!fgets(b, sizeof b, f)) b[0] = 0;
	fclose(f);
	// el punto final detecta archivos cortados; "ronda1" es el formato anterior, sin finales
	bool good = sscanf(b, "ronda2 %d %u %c", &v, &e, &end) == 3 && end == '.';
	if (!good) { e = 0; good = sscanf(b, "ronda1 %d %c", &v, &end) == 2 && end == '.'; }
	if (good && v >= 0 && v < 10000 && e < (1u << NENDINGS)) { *best = v; *endings = e; }
}
bool save_store(const char *path, int best, unsigned endings) {
	FILE *f = fopen(path, "w"); if (!f) return false;
	bool good = fprintf(f, "ronda2 %d %u .\n", best, endings) > 0;
	return fclose(f) == 0 && good;
}

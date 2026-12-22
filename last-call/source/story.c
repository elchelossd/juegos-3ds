#include "story.h"
enum { G_SCENE0, G_SCENE1, G_SCENE2, G_SCENE3, G_OFFER, G_OFFER_ME, G_OFFER_HER, G_SHUFFLE, G_PICK, G_PEEK, G_DOUBLE, G_TRADE,
	G_CHEERS, G_BURN, G_HAHA, G_EASY, G_WIN, G_LOSE, G_DRAW, G_SAVED, G_SHOP, G_CHOICE, G_ENDING };
#define L(g, en, es) {G_##g, en, es},
const Line lines[] = {
#include "lines.def"
};
const int nlines = sizeof lines / sizeof *lines;
const char *const nightName[4] = {"Noche 1: La cuenta", "Noche 2: Media luz", "Noche 3: Fuego", "El amanecer"};
static int count(int g) { int n = 0; for (int i = 0; i < nlines; i++) n += lines[i].group == g; return n; }
static int nth(int g, int k) { for (int i = 0; i < nlines; i++) if (lines[i].group == g && k-- == 0) return i; return -1; }
int story_pages(int s) { return count(G_SCENE0 + s); }
int game_line(const Game *g) {
	int grp;
	switch (g->state) {
	case ST_STORY: return nth(G_SCENE0 + g->story, g->page);
	case ST_ENDING: return nth(G_ENDING, g->ending);
	case ST_OFFER: grp = g->her * 4 >= g->herLimit * 3 ? G_OFFER_HER : g->me >= 15 ? G_OFFER_ME : G_OFFER; break;
	case ST_SHUFFLE: if (g->talk % 2) return -1; grp = G_SHUFFLE; break; // a veces calla
	case ST_PICK:
		if (g->peeking) grp = G_PEEK; else if (g->trading) grp = G_TRADE; else if (g->doubled) grp = G_DOUBLE;
		else { if (g->talk % 2) return -1; grp = G_PICK; }
		break;
	case ST_DRINK: grp = g->t < 0.9f ? G_CHEERS : g->herDrink >= 7 ? G_BURN : g->myDrink >= 7 ? G_HAHA : G_EASY; break;
	case ST_WIN: grp = G_WIN; break;
	case ST_LOSE: grp = G_LOSE; break;
	case ST_DRAW: grp = G_DRAW; break;
	case ST_SAVED: grp = G_SAVED; break;
	case ST_SHOP: grp = G_SHOP; break;
	case ST_CHOICE: grp = G_CHOICE; break;
	default: return -1;
	}
	return nth(grp, g->talk / 2 % count(grp));
}
int voice_event(const Game *a, const Game *b) {
	int l = game_line(b); return l >= 0 && (b->entered != a->entered || l != game_line(a)) ? l : -1;
}
const Ending endingInfo[NENDINGS] = {
	{"Lavaplatos eterno", {"Caíste demasiado pronto.", "Ahora lavas los vasos del infierno.", "Son muchos. Y siempre", "aparece uno más."}},
	{"Cantinero suplente", {"Estuviste a punto de lograrlo.", "Brasa te guardó un delantal", "y te enseña a mezclar vasos.", "No se te da mal."}},
	{"Cuenta saldada", {"Te llevas tu alma y sales al sol.", "El bar se cierra a tu espalda.", "A veces, al brindar, te parece", "oír una risa conocida."}},
	{"Cambio de turno", {"Pagas la cuenta de Brasa.", "Ella cruza la puerta, libre.", "Tú te quedas detrás de la barra", "y llega un cliente nuevo..."}},
	{"Last Call", {"Tu vela nunca se apagó, y su luz", "alcanza para pagar las dos cuentas.", "Salen juntos y dejan el letrero", "de CERRADO. Para siempre."}}};

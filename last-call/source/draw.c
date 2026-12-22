#include "draw.h"
#include "gfx.h"
#include "story.h"
#include <math.h>
#include <stdlib.h>
#include <stdio.h>
#include <string.h>
#define INK    RGB(38,14,28)
#define CREAM  RGB(255,238,214)
#define GOLD   RGB(255,200,84)
#define EMBER  RGB(226,78,48)
#define TEAL   RGB(44,142,130)
#define PLUM   RGB(92,44,80)
#define DIM    RGB(158,122,136)
static const char *const itemName[NITEMS] = {"Ojo", "Agua", "Doble", "Hielo", "Trueque", "Vela"};
static const char *const itemDesc[NITEMS] = {"Ver un vaso", "-4 para ti", "Ella bebe x2", "Tu trago a 1/2", "Tú le sirves", "Una vida más"};
static float clamp1(float v) { return v < 0 ? 0 : v > 1 ? 1 : v; }

static void panel(float x, float y, float w, float h, float r, unsigned c) { // rectangulo redondeado, solo colores opacos
	float s = r / 10;
	g_tinted(A_DISC, x, y, s, c); g_tinted(A_DISC, x+w-2*r, y, s, c); g_tinted(A_DISC, x, y+h-2*r, s, c); g_tinted(A_DISC, x+w-2*r, y+h-2*r, s, c);
	g_rect(x+r, y, w-2*r, h, c); g_rect(x, y+r, w, h-2*r, c);
}
static void raised(float x, float y, float w, float h, unsigned c) { // boton con borde, relieve y brillo
	panel(x, y+3, w, h, 7, RGB(28,10,16)); panel(x, y, w, h, 7, INK); panel(x+2, y+2, w-4, h-4, 6, c);
	g_rect(x+9, y+3, w-18, 1.5f, RGBA(255,255,255,120)); g_rect(x+8, y+h-6, w-16, 3, RGBA(0,0,0,40));
}
static void button(float x, float y, float w, float h, unsigned c, const char *a, const char *b, unsigned tc) {
	raised(x, y, w, h, c);
	g_text(x+w/2, y+h/2-20, 0.65f, AL_CENTER, w-12, tc, "%s", a); g_text(x+w/2, y+h/2+3, 0.46f, AL_CENTER, w-12, tc, "%s", b);
}
static void meter(float x, float w, const char *name, float v, int lim, unsigned c, float time) {
	float f = clamp1(v / lim); bool hot = f >= 0.75f;
	panel(x, 5, w, 40, 7, INK);
	g_text(x+9, 6, 0.5f, AL_LEFT, w-66, CREAM, "%s", name);
	g_text(x+w-30, 6, 0.5f, AL_CENTER, 54, hot ? GOLD : CREAM, "%d/%d", (int)(v+0.5f), lim);
	g_rect(x+8, 26, w-16, 12, RGB(74,36,62));
	g_rect(x+8, 26, (w-16)*f, 12, hot ? (sinf(time*8) > 0 ? RGB(255,110,60) : EMBER) : c);
	g_rect(x+8, 27, (w-16)*f, 3, RGBA(255,255,255,90));
	for (int i = 1; i < 4; i++) g_rect(x+8+(w-16)*i/4, 26, 1, 12, RGBA(0,0,0,90));
}
// --- Brasa: capas en un lienzo cuyo centro (120) cae en el centro de la pantalla ---
static void part(int id, float dx, float dy, float alpha) { g_sprite(id, 80+artPart[id].x+dx, artPart[id].y+dy, 1, alpha); }
typedef struct { int eyes, brow, mouth; } Face;
static Face face(const Game *g) {
	static const Face smug = {A_EYES_OPEN, A_BROW_CALM, A_M_SMIRK}, wink = {A_EYES_WINK, A_BROW_CALM, A_M_SMIRK}, shock = {A_EYES_WIDE, A_BROW_UP, A_M_OH},
		angry = {A_EYES_OPEN, A_BROW_ANGRY, A_M_FROWN}, soft = {A_EYES_OPEN, A_BROW_SOFT, A_M_SOFT}, sly = {A_EYES_HALF, A_BROW_CALM, A_M_SMIRK},
		laugh = {A_EYES_GLAD, A_BROW_UP, A_M_LAUGH}, out = {A_EYES_DIZZY, A_BROW_SOFT, A_M_WOOZY}, drink = {A_EYES_SHUT, A_BROW_UP, A_M_SOFT}, tipsy = {A_EYES_HALF, A_BROW_SOFT, A_M_WOOZY};
	switch (g->state) {
	case ST_TITLE: return sly;
	case ST_STORY: return g->story == 3 || (g->story == 2 && g->page) ? soft : g->page % 3 == 0 ? smug : g->page % 3 == 1 ? sly : wink;
	case ST_PICK: if (g->peeking) return angry; if (g->doubled || g->trading) return shock; break;
	case ST_DRINK: if (g->t < 1.1f) return drink; if (g->herDrink >= 7) return shock; if (g->myDrink >= 7) return laugh; return g->herDrink <= 3 ? wink : smug;
	case ST_WIN: case ST_DRAW: return out;
	case ST_LOSE: return laugh;
	case ST_SAVED: return angry;
	case ST_SHOP: return wink;
	case ST_CHOICE: return soft;
	case ST_ENDING: return g->ending == END_LAST ? laugh : g->ending == END_DISHES ? sly : soft;
	}
	return g->herShown * 3 >= g->herLimit * 2 ? tipsy : g->state == ST_SHUFFLE ? sly : smug;
}
static void rival(const Game *g, const Ui *u, float x) {
	float t = u->time, d = clamp1(g->herShown / g->herLimit); Face f = face(g); bool out = f.eyes == A_EYES_DIZZY;
	float sway = sinf(t*(1.1f+0.8f*d)) * (1.5f+8*d), bob = sinf(t*2)*1.3f + (out ? 34 : 0) - 2.5f*u->mouth;
	float laugh = f.eyes == A_EYES_GLAD ? fabsf(sinf(t*11))*2 : 0, hx = x+sway, hy = bob-laugh;
	part(A_HAIR_BACK, x+sway*0.7f, hy*0.8f, 1); part(A_BODY, x+sway*0.35f, out ? 34 : sinf(t*2)*0.7f, 1);
	part(A_HEAD, hx, hy, 1); part(A_BLUSH, hx, hy, 0.25f+0.75f*d);
	if (f.eyes != A_EYES_GLAD && !out && f.eyes != A_EYES_WINK && fmodf(t, 3.7f) < 0.13f) f.eyes = A_EYES_SHUT;
	if (!out && u->mouth > 0.07f) f.mouth = u->mouth > 0.22f ? A_M_TALK2 : A_M_TALK1; // mueve los labios con la voz
	part(f.eyes, hx, hy, 1); part(f.mouth, hx, hy, 1); part(A_HAIR_FRONT, hx, hy, 1); part(f.brow, hx, hy, 1);
	if (d > 0.6f && !out) g_sprite(A_SWEAT, 238+hx, 74+hy+fmodf(t*9, 14), 1, 1-fmodf(t*9, 14)/14);
	if (g->state == ST_DRINK && g->t < 1.5f) { // levanta el vaso y bebe
		float p = clamp1(g->t/0.55f); if (g->t > 1.1f) p = 1-(g->t-1.1f)/0.4f; p = p*p*(3-2*p);
		g_sprite(A_ARM, 226-30*p+hx, 206-88*p+hy, 1, 1);
	}
}
static void balloon(const Game *g, const Ui *u) {
	int l = game_line(g); if (l < 0) return;
	const char *s = u->english ? lines[l].en : lines[l].es; char a[100]; int n = strlen(s), cut = 0;
	if (n > 46) for (int i = 1; i < n; i++) if (s[i] == ' ' && abs(i-n/2) < abs(cut-n/2)) cut = i; // parte por el espacio mas centrado
	float y = cut ? 188 : 203, h = cut ? 48 : 32;
	panel(16, y+2, 368, h, 9, RGB(30,10,18)); panel(16, y, 368, h, 9, CREAM); g_tri(190, y+1, 210, y+1, 200, y-9, CREAM);
	if (!cut) { g_text(200, y+6, 0.6f, AL_CENTER, 350, INK, "%s", s); return; }
	snprintf(a, sizeof a, "%.*s", cut, s);
	g_text(200, y+4, 0.58f, AL_CENTER, 350, INK, "%s", a); g_text(200, y+24, 0.58f, AL_CENTER, 350, INK, "%s", s+cut+1);
}
void draw_top(const Game *g, const Ui *u, float eye) {
	float far = eye*5, mid = eye*2, t = u->time; int night = game_night(g);
	bool dawn = (g->state == ST_STORY && g->story == 3) || g->state == ST_CHOICE || (g->state == ST_ENDING && g->ending >= END_PAID);
	int bg = dawn ? A_BG3 : A_BG0+night;
	g_sprite(bg, far-10, -6, 1.05f, 1); // algo mayor que la pantalla para que el 3D no ensene los bordes
	if (night == 2 && !dawn) g_sprite(A_GLOW, 200-144+far, -50, 3, 0.25f+0.10f*sinf(t*7)+0.05f*sinf(t*17)); // fuego
	for (int i = 0; i < 12; i++) { // ascuas, o estrellitas azules en la noche 2
		float p = fmodf(t*(0.07f+0.01f*(i%4)) + i*0.37f, 1), s = 0.15f+0.03f*(i%3);
		unsigned c = night == 1 && !dawn ? RGBA(170,180,255,(int)(150*(1-p))) : dawn ? RGBA(255,244,200,(int)(170*(1-p))) : RGBA(255,150,60,(int)(210*(1-p)));
		g_tinted(A_DISC, 12+i*34+sinf(t+i)*9+mid, 205-200*p, s, c);
	}
	if (!(g->state == ST_ENDING && g->ending == END_PAID)) rival(g, u, mid);
	g_sprite(A_BAR, 0, 196, 1, 1);
	if (g->state == ST_TITLE) {
		g_rect(0, 150, 400, 90, RGBA(24,8,18,215)); g_rect(0, 150, 400, 2, GOLD);
		g_text(202, 152, 1.35f, AL_CENTER, 380, RGB(120,40,20), "Last Call"); g_text(200, 150, 1.35f, AL_CENTER, 380, GOLD, "Last Call");
		g_text(200, 192, 0.55f, AL_CENTER, 380, CREAM, "Haz que Brasa llegue a su límite antes que tú");
		if (g->best) g_text(200, 214, 0.5f, AL_CENTER, 380, GOLD, "Mejor racha: %d", g->best);
		return;
	}
	balloon(g, u);
	if (g->state == ST_STORY || g->state == ST_CHOICE) return;
	if (g->state == ST_ENDING) {
		g_rect(0, 4, 400, 34, RGBA(24,8,18,215)); g_text(200, 6, 0.85f, AL_CENTER, 380, GOLD, "%s", endingInfo[g->ending].title); return;
	}
	meter(6, 126, "Tú", g->meShown, MY_LIMIT, TEAL, t); meter(268, 126, "Brasa", g->herShown, g->herLimit, RGB(190,66,130), t);
	for (int i = 0; i < g->candles; i++) {
		g_sprite(A_CANDLE, 12+i*20, 66, 1, 1); g_sprite(A_FLAME, 8+i*20, 43+sinf(t*9+i*2), 1, 0.85f+0.15f*sinf(t*13+i));
	}
	if (g->state == ST_DRINK && g->t > 0.9f) {
		float up = clamp1((g->t-0.9f)*4)*8;
		panel(82, 58-up, 54, 26, 8, INK); g_text(109, 59-up, 0.7f, AL_CENTER, 48, GOLD, "+%d", g->myDrink);
		panel(274, 58-up, 54, 26, 8, INK); g_text(301, 59-up, 0.7f, AL_CENTER, 48, GOLD, "+%d", g->herDrink);
	}
}
static void header(const Game *g) {
	g_rect(0, 0, 320, 27, INK); g_rect(0, 27, 320, 1.5f, RGB(200,120,60));
	if (g->endless) g_text(10, 4, 0.55f, AL_LEFT, 180, CREAM, "Infinito: duelo %d", g->match);
	else g_text(10, 4, 0.55f, AL_LEFT, 180, CREAM, "Noche %d, duelo %d", game_night(g)+1, (g->match-1)%3+1);
	g_sprite(A_COIN, 262, 5, 1, 1); g_text(284, 4, 0.55f, AL_LEFT, 34, GOLD, "%d", g->coins);
}
static void glass(float x, float y, int v, bool open) { // x: centro
	g_sprite(A_SHADOW, x-38, y+72, 1, 0.6f);
	g_sprite(open ? (v <= 3 ? A_GLASS_LOW : v <= 6 ? A_GLASS_MID : A_GLASS_HIGH) : A_CUP, x-33, y, 1, 1);
	if (open) { g_text(x+1, y+29, 1.1f, AL_CENTER, 50, RGBA(255,255,255,150), "%d", v); g_text(x, y+28, 1.1f, AL_CENTER, 50, INK, "%d", v); }
}
static void title(const Game *g, const Ui *u) {
	static const char *how[4] = {"Mira los tres vasos y no los pierdas.", "Elige uno: eso es lo que bebes.", "Brasa toma uno de los otros dos.", "Quien llega a su límite, pierde."};
	panel(10, 8, 300, 116, 9, RGB(44,18,26));
	for (int i = 0; i < 4; i++) {
		g_tinted(A_DISC, 20, 15+i*27, 1, GOLD); g_text(30, 16+i*27, 0.5f, AL_CENTER, 18, INK, "%d", i+1);
		g_text(48, 14+i*27, 0.55f, AL_LEFT, 254, CREAM, "%s", how[i]);
	}
	int seen = 0; for (int i = 0; i < NENDINGS; i++) seen += g->endings >> i & 1;
	if (seen) g_text(160, 127, 0.5f, AL_CENTER, 300, GOLD, "Finales descubiertos: %d de %d", seen, NENDINGS);
	if (game_endless_open(g)) {
		button(8, 148, 148, 50, GOLD, "Historia (A)", "Tres noches", INK); button(164, 148, 148, 50, TEAL, "Infinito (X)", "¿Hasta dónde llegas?", CREAM);
	} else button(60, 148, 200, 50, GOLD, "Jugar", "Toca o pulsa A", INK);
	if (!u->sound) g_text(160, 214, 0.45f, AL_CENTER, 310, GOLD, "Sin sonido: falta sdmc:/3ds/dspfirm.cdc");
	else g_text(160, 206, 0.45f, AL_CENTER, 310, CREAM, "SELECT: música %s     R: voz %s", u->music ? "sí" : "no", u->voice ? "sí" : "no");
	if (u->sound) g_text(160, 221, 0.45f, AL_CENTER, 310, CREAM, "L: subtítulos en %s", u->english ? "inglés" : "español");
}
static void shop(const Game *g) {
	g_text(160, 29, 0.48f, AL_CENTER, 310, CREAM, "Toca lo que quieras comprar");
	for (int i = 0; i < NITEMS; i++) {
		float x = 5+(i%3)*105, y = 48+(i/3)*72; bool ok = game_can_buy(g, i), full = i == ITEM_CANDLE ? g->candles >= MAX_CANDLES : g->cards[i] >= 9;
		unsigned tc = ok ? INK : DIM;
		raised(x, y, 100, 65, ok ? CREAM : RGB(74,46,56));
		g_sprite(A_IC_PEEK+i, x+6, y+5, 0.8f, ok ? 1 : 0.4f);
		g_text(x+65, y+3, 0.52f, AL_CENTER, 62, tc, "%s", itemName[i]); g_text(x+65, y+17, 0.44f, AL_CENTER, 62, tc, "tienes %d", i == ITEM_CANDLE ? g->candles : g->cards[i]);
		g_text(x+50, y+31, 0.44f, AL_CENTER, 90, tc, "%s", itemDesc[i]);
		if (full) g_text(x+50, y+44, 0.5f, AL_CENTER, 90, tc, "Al máximo");
		else { g_sprite(A_COIN, x+32, y+45, 0.8f, ok ? 1 : 0.5f); g_text(x+52, y+44, 0.5f, AL_LEFT, 40, ok ? RGB(160,60,20) : DIM, "%d", game_price(i)); }
	}
	raised(60, 196, 200, 36, GOLD); g_text(160, 203, 0.65f, AL_CENTER, 190, INK, "Siguiente duelo (A)");
}
static void result(const Game *g) {
	bool w = g->state == ST_WIN, lose = g->state == ST_LOSE;
	panel(20, 42, 280, 112, 10, RGB(44,18,26));
	g_text(160, 48, 1.1f, AL_CENTER, 270, w ? GOLD : CREAM, "%s", w ? "¡Ganaste!" : lose ? "Perdiste" : g->state == ST_SAVED ? "¡La vela te salvó!" : "Empate");
	if (w) {
		g_sprite(A_COIN, 98, 92, 1, 1); g_text(120, 90, 0.6f, AL_LEFT, 40, GOLD, "+%d", g->reward);
		g_sprite(A_IC_PEEK+g->newCard, 158, 86, 0.9f, 1); g_text(192, 90, 0.6f, AL_LEFT, 100, CREAM, "%s", itemName[g->newCard]);
		g_text(160, 124, 0.5f, AL_CENTER, 270, CREAM, "%s", g->her >= g->herLimit+5 ? "¡Paliza! Incluye 2 monedas extra" : !g->endless && g->match == LAST_DUEL ? "Era el último duelo..." : "Ahora aguantará más");
	} else if (lose) { g_text(160, 90, 0.6f, AL_CENTER, 270, CREAM, "Duelos ganados: %d", g->match-1); g_text(160, 116, 0.6f, AL_CENTER, 270, GOLD, "Mejor racha: %d", g->best); }
	else { g_text(160, 92, 0.6f, AL_CENTER, 270, CREAM, "Se repite el duelo"); if (g->state == ST_SAVED) g_text(160, 118, 0.55f, AL_CENTER, 270, GOLD, "Velas que te quedan: %d", g->candles); }
	button(60, 170, 200, 50, GOLD, w || lose ? "Continuar" : "Repetir", "Toca o pulsa A", INK);
}
static void duel(const Game *g, float time) {
	const char *hint = g->state == ST_OFFER ? "¿Aceptas estos vasos?" : g->state == ST_SHUFFLE ? "¡Síguelos!" : g->state != ST_PICK ? "" :
		g->peeking ? "Toca el vaso que quieres ver" : g->trading ? "Toca el vaso que beberá Brasa" : "Elige tu vaso o usa una carta";
	g_text(160, 34, 0.6f, AL_CENTER, 310, CREAM, "%s", hint);
	for (int pass = 0; pass < 2; pass++) for (int i = 0; i < 3; i++) { // el vaso que pasa por delante, al final
		bool front = g->state == ST_SHUFFLE && i == g->swapB; if (front != pass) continue;
		float x = 53+i*107, y = 70; bool open = (g->state == ST_OFFER && i != g->veil) || g->peeked[i];
		if (g->state == ST_SHUFFLE && (i == g->swapA || i == g->swapB)) {
			float p = g->swapT; p = p*p*(3-2*p); int o = i == g->swapA ? g->swapB : g->swapA;
			x += (o-i)*107*p; y += (i == g->swapA ? -18 : 22)*sinf(p*3.14159f);
		}
		if (g->state == ST_DRINK) {
			open = g->t > 0.9f;
			if (i == g->myPick || i == g->herPick) {
				bool me = i == g->myPick; y -= 5; g_sprite(A_GLOW, x-48, y-12, 1, me ? 0.55f : 0.2f);
				panel(x-34, 162, 68, 24, 8, me ? GOLD : PLUM); g_text(x, 164, 0.55f, AL_CENTER, 60, me ? INK : CREAM, "%s", me ? "Tú" : "Brasa");
			}
		}
		if (g->state == ST_PICK && (g->peeking || g->trading)) g_sprite(A_GLOW, x-48, y-12, 1, 0.5f+0.25f*sinf(time*6));
		glass(x, y, g->glass[i], open);
	}
	if (g->state == ST_OFFER) {
		int c = game_change_cost(g); bool ok = g->coins >= c; char cost[24]; snprintf(cost, sizeof cost, c ? "Cuesta %d" : "Gratis", c);
		button(8, 182, 148, 48, GOLD, "Aceptar (A)", "Mezclar los vasos", INK);
		button(164, 182, 148, 48, ok ? TEAL : RGB(84,60,66), "Cambiar (Y)", cost, ok ? CREAM : DIM);
	} else if (g->state == ST_PICK) for (int i = 0; i < NCARDS; i++) {
		bool on = (i == CARD_PEEK && g->peeking) || (i == CARD_DOUBLE && g->doubled) || (i == CARD_ICE && g->iced) || (i == CARD_TRADE && g->trading), has = g->cards[i] > 0;
		float x = 2+i*64, y = on ? 168 : 172;
		raised(x, y, 60, 62, on ? GOLD : has ? CREAM : RGB(84,60,66));
		g_sprite(A_IC_PEEK+i, x+14, y+6, 1, on || has ? 1 : 0.35f);
		g_text(x+30, y+39, 0.46f, AL_CENTER, 54, on || has ? INK : DIM, "%s", itemName[i]);
		g_tinted(A_DISC, x+41, y+1, 0.9f, has ? EMBER : RGB(60,40,46)); g_text(x+50, y+1, 0.48f, AL_CENTER, 16, CREAM, "%d", g->cards[i]);
	}
}
void draw_bottom(const Game *g, const Ui *u) {
	g_sprite(A_TABLE, 0, 0, 1, 1);
	if (g->state == ST_TITLE) { title(g, u); return; }
	if (g->state != ST_STORY && g->state != ST_CHOICE && g->state != ST_ENDING) header(g);
	switch (g->state) {
	case ST_STORY:
		panel(20, 56, 280, 84, 10, RGB(44,18,26));
		g_text(160, 64, 0.95f, AL_CENTER, 270, GOLD, "%s", nightName[g->story]);
		for (int i = 0, n = story_pages(g->story); i < n; i++) g_tinted(A_DISC, 160-n*9+i*18, 110, 0.6f, i <= g->page ? GOLD : PLUM);
		button(8, 184, 204, 48, GOLD, "Continuar", "Toca o pulsa A", INK); button(220, 184, 92, 48, CREAM, "Saltar", "Pulsa B", INK); break;
	case ST_CHOICE:
		g_text(160, 46, 0.8f, AL_CENTER, 300, GOLD, "¿Qué cuenta pagas?");
		button(8, 104, 148, 84, GOLD, "La mía", "Recuperar mi alma", INK); button(164, 104, 148, 84, EMBER, "La de Brasa", "Dejarla libre", CREAM); break;
	case ST_ENDING:
		panel(10, 14, 300, 152, 10, RGB(44,18,26));
		g_text(160, 20, 0.55f, AL_CENTER, 280, GOLD, "Final %d de %d", g->ending+1, NENDINGS);
		for (int i = 0; i < 4; i++) g_text(160, 50+i*26, 0.6f, AL_CENTER, 286, CREAM, "%s", endingInfo[g->ending].text[i]);
		button(60, 180, 200, 50, GOLD, "Volver al inicio", "Toca o pulsa A", INK); break;
	case ST_SHOP: shop(g); break;
	case ST_WIN: case ST_LOSE: case ST_DRAW: case ST_SAVED: result(g); break;
	default: duel(g, u->time);
	}
}

#include "sfx.h"
unsigned sfx_events(const Game *a, const Game *b) {
	unsigned e = 0;
	if (b->state != a->state) switch (b->state) {
		case ST_DRINK: e = 1u << FX_CLINK; break;
		case ST_WIN: e = 1u << FX_WIN; break;
		case ST_LOSE: case ST_DRAW: e = 1u << FX_LOSE; break;
		case ST_SAVED: e = 1u << FX_CANDLE; break;
		case ST_ENDING: e = 1u << (b->ending >= END_PAID ? FX_WIN : FX_CLICK); break;
		case ST_PICK: break;
		case ST_OFFER: if (a->state != ST_DRINK) e = 1u << FX_CLICK; break;
		default: e = 1u << FX_CLICK;
	}
	else if (b->state == ST_OFFER && b->changes != a->changes) e = 1u << FX_CLICK;
	else if (b->state == ST_STORY && b->page != a->page) e = 1u << FX_CLICK;
	else if (b->state == ST_SHOP && b->coins < a->coins) e = 1u << FX_COIN;
	else if (b->state == ST_PICK) {
		for (int i = 0; i < NCARDS; i++) if (b->cards[i] < a->cards[i]) e = 1u << FX_CARD;
		if (!e && b->peeking != a->peeking) e = 1u << FX_CLICK;
	}
	if (b->state == ST_SHUFFLE && a->swapT == 0 && b->swapT > 0) e |= 1u << FX_SWAP;
	if (b->state == ST_DRINK && a->state == ST_DRINK && a->t <= 0.9f && b->t > 0.9f) e |= 1u << FX_GULP;
	return e;
}

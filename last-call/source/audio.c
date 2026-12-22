#include <3ds.h>
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "audio.h"
#include "story.h"
#include "click_bin.h"
#include "swap_bin.h"
#include "clink_bin.h"
#include "gulp_bin.h"
#include "card_bin.h"
#include "win_bin.h"
#include "lose_bin.h"
#include "coin_bin.h"
#include "candle_bin.h"
#define RATE 22050.0f
#define VRATE 24000.0f
enum { CH_MUSIC = NFX, CH_VOICE, NCH };
#define MBUFS 3
#define MSAMPLES 16384      // 0,74 s por trozo de musica
#define VBYTES (512 * 1024) // la frase mas larga cabe de sobra
static bool ok, musicOn = true, voiceOn = true;
static ndspWaveBuf fx[NFX], mus[MBUFS], voc[2]; static int vcur;
static FILE *mf; static int track = -1;
static float duck = 1;
static void volume(int ch, float v) { float m[12] = {v, v}; ndspChnSetMix(ch, m); }
static void channel(int ch, float rate, float vol) {
	ndspChnReset(ch); ndspChnSetInterp(ch, NDSP_INTERP_LINEAR); ndspChnSetRate(ch, rate); ndspChnSetFormat(ch, NDSP_FORMAT_MONO_PCM16); volume(ch, vol);
}
static bool buffer(ndspWaveBuf *w, const void *src, u32 size) { // el DSP solo lee memoria lineal
	void *p = linearAlloc(size); if (!p) return false;
	if (src) { memcpy(p, src, size); DSP_FlushDataCache(p, size); }
	w->data_vaddr = p; w->nsamples = size / 2; w->status = NDSP_WBUF_FREE; return true;
}
bool audio_init(void) {
	if (R_FAILED(ndspInit())) return false;
	ndspSetOutputMode(NDSP_OUTPUT_STEREO); ok = true;
	bool l = buffer(&fx[FX_CLICK], click_bin, click_bin_size) && buffer(&fx[FX_SWAP], swap_bin, swap_bin_size) && buffer(&fx[FX_CLINK], clink_bin, clink_bin_size)
		&& buffer(&fx[FX_GULP], gulp_bin, gulp_bin_size) && buffer(&fx[FX_CARD], card_bin, card_bin_size) && buffer(&fx[FX_WIN], win_bin, win_bin_size)
		&& buffer(&fx[FX_LOSE], lose_bin, lose_bin_size) && buffer(&fx[FX_COIN], coin_bin, coin_bin_size) && buffer(&fx[FX_CANDLE], candle_bin, candle_bin_size)
		&& buffer(&voc[0], 0, VBYTES) && buffer(&voc[1], 0, VBYTES);
	for (int i = 0; i < MBUFS; i++) l = l && buffer(&mus[i], 0, MSAMPLES * 2);
	if (!l) { audio_exit(); return false; }
	for (int i = 0; i < NFX; i++) channel(i, RATE, 0.65f);
	channel(CH_MUSIC, RATE, 0); channel(CH_VOICE, VRATE, 1);
	return true;
}
static void stream(int want) { // la musica se lee de romfs por trozos, y el final enlaza con el principio
	if (want != track) {
		char p[40]; track = want; ndspChnWaveBufClear(CH_MUSIC); duck = 0; // la nueva entra poco a poco
		if (mf) fclose(mf);
		snprintf(p, sizeof p, "romfs:/music/%d.pcm", want); mf = fopen(p, "rb"); if (mf) setvbuf(mf, NULL, _IONBF, 0);
		for (int i = 0; i < MBUFS; i++) mus[i].status = NDSP_WBUF_FREE;
	}
	if (!mf) return;
	for (int i = 0; i < MBUFS; i++) if (mus[i].status == NDSP_WBUF_FREE || mus[i].status == NDSP_WBUF_DONE) {
		s16 *d = (s16 *)mus[i].data_vaddr; size_t n = fread(d, 2, MSAMPLES, mf);
		if (n < MSAMPLES) { rewind(mf); n += fread(d + n, 2, MSAMPLES - n, mf); }
		if (!n) return;
		mus[i].nsamples = n; DSP_FlushDataCache(d, n * 2); ndspChnWaveBufAdd(CH_MUSIC, &mus[i]);
		break; // como mucho un trozo por fotograma, para no dar tirones
	}
}
static void say(int line) {
	char p[40]; snprintf(p, sizeof p, "romfs:/voice/%02d.pcm", line);
	ndspChnWaveBufClear(CH_VOICE); FILE *f = fopen(p, "rb"); if (!f) return;
	setvbuf(f, NULL, _IONBF, 0); // de un tiron, directo a la memoria del DSP
	ndspWaveBuf *w = &voc[vcur ^= 1]; size_t n = fread((void *)w->data_vaddr, 2, VBYTES / 2, f); fclose(f);
	if (!n) return;
	w->nsamples = n; w->status = NDSP_WBUF_FREE; DSP_FlushDataCache(w->data_vaddr, n * 2); ndspChnWaveBufAdd(CH_VOICE, w);
}
float audio_mouth(void) {
	if (!ok || !ndspChnIsPlaying(CH_VOICE)) return 0;
	const s16 *d = voc[vcur].data_vaddr; u32 at = ndspChnGetSamplePos(CH_VOICE), n = voc[vcur].nsamples; int sum = 0;
	if (at + 480 > n) return 0;
	for (int i = 0; i < 480; i += 4) sum += abs(d[at + i]);
	float v = sum / (120 * 16000.0f); return v > 1 ? 1 : v;
}
void audio_update(const Game *was, const Game *now, float time) {
	if (!ok) return;
	unsigned e = sfx_events(was, now);
	for (int i = 0; i < NFX; i++) if (e >> i & 1) { // reinicia el efecto si aun sonaba
		ndspChnWaveBufClear(i); fx[i].status = NDSP_WBUF_FREE; ndspChnWaveBufAdd(i, &fx[i]);
	}
	int line = voice_event(was, now);
	if (line >= 0 && voiceOn) say(line);
	if (now->state == ST_TITLE && was->state != ST_TITLE) ndspChnWaveBufClear(CH_VOICE);
	bool dawn = now->state == ST_CHOICE || (now->state == ST_ENDING && now->ending >= END_PAID) || (now->state == ST_STORY && now->story == 3);
	stream(dawn ? 3 : now->state == ST_TITLE ? 0 : game_night(now));
	bool jingle = now->state == ST_WIN || now->state == ST_LOSE || now->state == ST_DRAW || now->state == ST_SAVED;
	duck += ((jingle ? 0.35f : ndspChnIsPlaying(CH_VOICE) ? 0.55f : 1.0f) - duck) * 0.06f;
	volume(CH_MUSIC, musicOn ? 0.42f * duck : 0);
	float drunk = now->state == ST_TITLE ? 0 : now->meShown / MY_LIMIT; if (drunk > 1) drunk = 1;
	ndspChnSetRate(CH_MUSIC, RATE * (1 + 0.03f * drunk * drunk * sinf(time * 2.2f))); // la musica se marea contigo
}
bool audio_toggle_music(void) { return musicOn = !musicOn; }
bool audio_toggle_voice(void) { voiceOn = !voiceOn; if (ok && !voiceOn) ndspChnWaveBufClear(CH_VOICE); return voiceOn; }
void audio_exit(void) {
	if (!ok) return;
	ok = false;
	for (int i = 0; i < NCH; i++) ndspChnWaveBufClear(i);
	ndspExit(); if (mf) fclose(mf);
	mf = NULL;
	for (int i = 0; i < NFX; i++) if (fx[i].data_vaddr) linearFree((void *)fx[i].data_vaddr);
	for (int i = 0; i < MBUFS; i++) if (mus[i].data_vaddr) linearFree((void *)mus[i].data_vaddr);
	for (int i = 0; i < 2; i++) if (voc[i].data_vaddr) linearFree((void *)voc[i].data_vaddr);
}

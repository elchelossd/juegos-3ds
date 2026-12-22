#include <3ds.h>
#include <citro2d.h>
#include <stdarg.h>
#include <stdio.h>
#include "audio.h"
#include "draw.h"
#include "gfx.h"
#include "save.h"
#include <sys/stat.h>
#define SAVE_DIR "sdmc:/3ds/ultima-ronda"
#define SAVE_FILE SAVE_DIR "/racha.txt"
static C2D_TextBuf tbuf;
static C2D_SpriteSheet sheet[3];
static bool art_load(void) {
	static const char *const f[3] = {"romfs:/gfx/brasa.t3x", "romfs:/gfx/ui.t3x", "romfs:/gfx/bg.t3x"};
	for (int i = 0; i < 3; i++) if (!(sheet[i] = C2D_SpriteSheetLoad(f[i]))) return false;
	return true;
}
static C2D_Image art(int id) { return C2D_SpriteSheetGetImage(sheet[artPart[id].sheet], artPart[id].index); }
void g_sprite(int id, float x, float y, float s, float alpha) {
	C2D_ImageTint t; C2D_AlphaImageTint(&t, alpha < 0 ? 0 : alpha); C2D_DrawImageAt(art(id), x, y, 0, &t, s, s);
}
void g_tinted(int id, float x, float y, float s, unsigned c) {
	C2D_ImageTint t; C2D_PlainImageTint(&t, c, 1); C2D_DrawImageAt(art(id), x, y, 0, &t, s, s);
}
void g_rect(float x, float y, float w, float h, unsigned c) { C2D_DrawRectSolid(x, y, 0, w, h, c); }
void g_ellipse(float cx, float cy, float rx, float ry, unsigned c) { C2D_DrawEllipseSolid(cx-rx, cy-ry, 0, rx*2, ry*2, c); }
void g_tri(float x0, float y0, float x1, float y1, float x2, float y2, unsigned c) { C2D_DrawTriangle(x0,y0,c, x1,y1,c, x2,y2,c, 0); }
void g_line(float x0, float y0, float x1, float y1, float w, unsigned c) { C2D_DrawLine(x0,y0,c, x1,y1,c, w, 0); }
void g_text(float x, float y, float s, int align, float maxw, unsigned c, const char *fmt, ...) {
	char b[160]; va_list v; va_start(v, fmt); vsnprintf(b, sizeof b, fmt, v); va_end(v);
	C2D_Text t; C2D_TextParse(&t, tbuf, b); C2D_TextOptimize(&t);
	float w, h; C2D_TextGetDimensions(&t, s, s, &w, &h);
	float sx = w > maxw ? s*maxw/w : s; // se estrecha si no cabe
	C2D_DrawText(&t, C2D_WithColor | (align == AL_CENTER ? C2D_AlignCenter : 0), x, y, 0, sx, s, c);
}
int main(void) {
	gfxInitDefault(); osSetSpeedupEnable(true); // modo rapido de la New 3DS
	C3D_Init(C3D_DEFAULT_CMDBUF_SIZE); C2D_Init(C2D_DEFAULT_MAX_OBJECTS); C2D_Prepare();
	gfxSet3D(true);
	C3D_RenderTarget *L = C2D_CreateScreenTarget(GFX_TOP, GFX_LEFT), *R = C2D_CreateScreenTarget(GFX_TOP, GFX_RIGHT);
	C3D_RenderTarget *B = C2D_CreateScreenTarget(GFX_BOTTOM, GFX_LEFT);
	tbuf = C2D_TextBufNew(4096);
	static Game g; game_init(&g, (unsigned)svcGetSystemTick() ^ (unsigned)osGetTime());
	bool fs = R_SUCCEEDED(romfsInit());
	if (!fs || !art_load()) { // sin arte no se puede jugar: avisa en vez de cerrarse
		consoleInit(GFX_BOTTOM, NULL); printf("No se pudieron cargar los graficos.\nCopia otra vez el archivo del juego.\n\nSTART para salir.");
		while (aptMainLoop()) { hidScanInput(); if (hidKeysDown() & KEY_START) break; gfxFlushBuffers(); gfxSwapBuffers(); gspWaitForVBlank(); }
		C2D_Fini(); C3D_Fini(); gfxExit(); return 0;
	}
	mkdir(SAVE_DIR, 0777); save_load(SAVE_FILE, &g.best, &g.endings);
	Ui ui = {.voice = true, .music = true}; ui.sound = audio_init();
	u64 last = osGetTime(); float time = 0;
	while (aptMainLoop()) {
		Game was = g; hidScanInput(); u32 k = hidKeysDown();
		if (k & KEY_START) break;
		if (k & KEY_TOUCH) { touchPosition p; hidTouchRead(&p); game_touch(&g, p.px, p.py); }
		else if (k & KEY_A) game_confirm(&g);
		else if (k & KEY_Y) game_change(&g);
		else if (k & KEY_X) game_endless(&g);
		else if (k & KEY_B) game_skip(&g);
		if (k & KEY_SELECT) ui.music = audio_toggle_music();
		if (k & KEY_R) ui.voice = audio_toggle_voice();
		if (k & KEY_L) ui.english = !ui.english;
		u64 now = osGetTime(); float dt = (now-last)/1000.0f; last = now;
		if (dt > 0.05f) dt = 0.05f;
#ifdef AUTOPLAY // demostracion para probar en emulador
		static float wait; wait += dt;
		if (wait > 1.5f) { wait = 0; if (g.state == ST_PICK) game_glass(&g, 1); else game_confirm(&g); }
#endif
		time += dt; game_update(&g, dt); audio_update(&was, &g, time);
		if (g.best != was.best || g.endings != was.endings) save_store(SAVE_FILE, g.best, g.endings);
		ui.time = time; ui.mouth += (audio_mouth() - ui.mouth) * 0.5f;
		float slider = osGet3DSliderState();
		C3D_FrameBegin(C3D_FRAME_SYNCDRAW); C2D_TextBufClear(tbuf);
		C2D_TargetClear(L, C2D_Color32(0,0,0,255)); C2D_SceneBegin(L); draw_top(&g, &ui, -slider);
		if (slider > 0) { C2D_TargetClear(R, C2D_Color32(0,0,0,255)); C2D_SceneBegin(R); draw_top(&g, &ui, slider); }
		C2D_TargetClear(B, C2D_Color32(0,0,0,255)); C2D_SceneBegin(B); draw_bottom(&g, &ui);
		C3D_FrameEnd(0);
	}
	audio_exit(); for (int i = 0; i < 3; i++) C2D_SpriteSheetFree(sheet[i]);
	romfsExit(); C2D_TextBufDelete(tbuf); C2D_Fini(); C3D_Fini(); gfxExit();
	return 0;
}

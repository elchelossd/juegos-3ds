//  Abuse para Nintendo 3DS: lo minimo que necesita de la maquina.
//  Hay dos versiones: platform_3ds.cpp (consola) y platform_host.cpp (PC, pruebas).
#ifndef N3DS_PLATFORM_H
#define N3DS_PLATFORM_H

#include <stdint.h>

enum { TOP_W = 400, TOP_H = 240, BOT_W = 320, BOT_H = 240 };

enum PadButton
{
    PAD_A = 1 << 0, PAD_B = 1 << 1, PAD_X = 1 << 2, PAD_Y = 1 << 3,
    PAD_L = 1 << 4, PAD_R = 1 << 5, PAD_ZL = 1 << 6, PAD_ZR = 1 << 7,
    PAD_START = 1 << 8, PAD_SELECT = 1 << 9,
    PAD_UP = 1 << 10, PAD_DOWN = 1 << 11, PAD_LEFT = 1 << 12, PAD_RIGHT = 1 << 13
};

struct PadState
{
    uint32_t held;     // PadButton
    int cx, cy;        // Circle Pad, -100..100, y hacia abajo
    int rx, ry;        // C-Stick, igual
    bool touch;
    int tx, ty;
};

void plat_init();                       // pantallas, romfs, registro
char const *plat_data_dir();
char const *plat_save_dir();            // termina en '/'
void plat_poll(PadState &pad);          // puede terminar el programa (HOME > cerrar)
uint32_t plat_ms();
// pal: 256 colores 0xRRGGBB. bottom puede ser NULL si no cambio.
void plat_present(uint8_t const *top, uint8_t const *bottom, uint32_t const *pal);

// Sonido: la maquina llama a mix(salida estereo, muestras) desde su hilo.
enum { AUDIO_RATE = 22050, AUDIO_BLOCK = 320 };
bool plat_audio_start(void (*mix)(int16_t *, int));
void plat_audio_stop();
void plat_audio_lock();
void plat_audio_unlock();

void plat_fatal(char const *msg);       // lo muestra y espera un boton

// HUD de la pantalla de abajo (hud.cpp)
class image;
extern image *hud_screen;
extern bool hud_dirty;
void hud_init();
void hud_frame();                       // al empezar a redibujar la barra
bool hud_in_game();                     // jugando, sin ventanas abiertas
int hud_weapon_at(int x, int y);        // 0..6, o -1

enum { HUD_BAR_Y = 0, HUD_AIM_Y = 52 };

#endif

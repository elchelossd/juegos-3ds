//  Pantalla: el juego dibuja en 8 bits con paleta y aqui se manda a las dos pantallas.
#if defined HAVE_CONFIG_H
#   include "config.h"
#endif

#include "common.h"

#include <stdio.h>
#include <string.h>

#include "filter.h"
#include "video.h"
#include "image.h"
#include "platform.h"

image *main_screen = NULL;
int xres, yres;

extern palette *lastl;

static uint8_t surface[TOP_W * TOP_H];
static uint8_t bottom[BOT_W * BOT_H];
static uint32_t colors[256];

void set_mode(int argc, char **argv)
{
    main_screen = new image(ivec2(xres, yres), NULL, 2);
    main_screen->clear();
    hud_init();
    update_dirty(main_screen);
}

void close_graphics()
{
    if (lastl)
        delete lastl;
    lastl = NULL;
    delete main_screen;
    main_screen = NULL;
    delete hud_screen;
    hud_screen = NULL;
}

// Copia la zona [x1,x2) x [y1,y2) de la imagen a la pantalla en (x,y)
void put_part_image(image *im, int x, int y, int x1, int y1, int x2, int y2)
{
    if (x < 0) { x1 -= x; x = 0; }
    if (y < 0) { y1 -= y; y = 0; }
    if (x1 < 0) { x -= x1; x1 = 0; }
    if (y1 < 0) { y -= y1; y1 = 0; }
    int w = Min(Min(x2, im->Size().x) - x1, xres - x);
    int h = Min(Min(y2, im->Size().y) - y1, yres - y);
    if (w <= 0 || h <= 0)
        return;
    for (int i = 0; i < h; i++)
        memcpy(surface + (y + i) * TOP_W + x, im->scan_line(y1 + i) + x1, w);
}

void palette::load()
{
    if (lastl)
        delete lastl;
    lastl = copy();

    if (ncolors > 256)
        ncolors = 256;
    for (int i = 0; i < ncolors; i++)
        colors[i] = (red(i) << 16) | (green(i) << 8) | blue(i);

    update_window_done();
}

void palette::load_nice()
{
    load();
}

void update_window_done()
{
    if (hud_screen && hud_in_game())
    {
        if (hud_dirty)
            for (int y = 0; y < BOT_H; y++)
                memcpy(bottom + y * BOT_W, hud_screen->scan_line(y), BOT_W);
        hud_dirty = false;
    }
    else
    {
        // En menus la pantalla tactil repite el centro de la de arriba, asi se
        // puede tocar cada boton donde se ve.
        for (int y = 0; y < BOT_H; y++)
            memcpy(bottom + y * BOT_W,
                   surface + y * TOP_W + (TOP_W - BOT_W) / 2, BOT_W);
        hud_dirty = true;
    }
    plat_present(surface, bottom, colors);
}

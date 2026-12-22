//  Pantalla de abajo mientras se juega: vida, armas, municion y zona para apuntar.
#if defined HAVE_CONFIG_H
#   include "config.h"
#endif

#include "common.h"

#include "image.h"
#include "game.h"
#include "platform.h"

image *hud_screen = NULL;
bool hud_dirty = true;

void hud_init()
{
    hud_screen = new image(ivec2(BOT_W, BOT_H));
    hud_screen->clear();
}

bool hud_in_game()
{
    return the_game && wm && the_game->state == RUN_STATE && !wm->has_visible_window();
}

static void text(int x, int y, char const *s, int color)
{
    wm->font()->PutString(hud_screen, ivec2(x, y), s, color);
}

void hud_frame()
{
    hud_dirty = true;
    hud_screen->clear(wm->black());
    int dark = wm->dark_color(), med = wm->medium_color(), hi = wm->bright_color();
    ivec2 aa(4, HUD_AIM_Y), bb(BOT_W - 5, BOT_H - 5);
    hud_screen->Rectangle(aa, bb, dark);

    // Mira en el centro de la zona tactil
    ivec2 c = (aa + bb) / 2;
    hud_screen->Line(ivec2(c.x - 12, c.y), ivec2(c.x - 4, c.y), dark);
    hud_screen->Line(ivec2(c.x + 4, c.y), ivec2(c.x + 12, c.y), dark);
    hud_screen->Line(ivec2(c.x, c.y - 12), ivec2(c.x, c.y - 4), dark);
    hud_screen->Line(ivec2(c.x, c.y + 4), ivec2(c.x, c.y + 12), dark);

    text(12, HUD_AIM_Y + 8, "TOUCH HERE OR USE C-STICK TO AIM", med);
    static char const *const help[][2] =
    {
        { "R / ZR", "FIRE" }, { "L / ZL", "SPECIAL" },
        { "A / UP", "JUMP" }, { "B / DOWN", "USE" },
        { "X / Y", "WEAPON" }, { "START", "MENU" },
    };
    for (int i = 0; i < 6; i++)
    {
        int x = i % 2 ? 176 : 12, y = BOT_H - 46 + (i / 2) * 11;
        text(x, y, help[i][0], hi);
        text(x + 60, y, help[i][1], med);
    }
}

int hud_weapon_at(int x, int y)
{
    // Mismas medidas que statbar.cpp: iconos de 34 px desde x = 40
    if (y >= HUD_AIM_Y || x < 40 || x >= 40 + 34 * 7)
        return -1;
    return (x - 40) / 34;
}

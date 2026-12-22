//  Arranque en 3DS: carpetas, resolucion, teclas. Sin opciones de linea de comandos.
#if defined HAVE_CONFIG_H
#   include "config.h"
#endif

#include <stdio.h>
#include <stdarg.h>
#include <string.h>
#include <strings.h>
#include <string>

#include "specs.h"
#include "keys.h"
#include "sdlport/setup.h"
#include "sdlport/errorui.h"
#include "platform.h"

flags_struct flags;
keys_struct keys;

extern int xres, yres;

void setup(int argc, char **argv)
{
    plat_init();

    xres = flags.xres = TOP_W;
    yres = flags.yres = TOP_H;

    keys.up = keys.up_2 = JK_UP;
    keys.down = keys.down_2 = JK_DOWN;
    keys.left = keys.left_2 = JK_LEFT;
    keys.right = keys.right_2 = JK_RIGHT;
    keys.b1 = JK_SHIFT_L;               // especial
    keys.b2 = JK_SPACE;                 // disparo
    keys.b3 = JK_CTRL_R;                // arma anterior
    keys.b4 = JK_INSERT;                // arma siguiente

    set_filename_prefix(plat_data_dir());
    set_save_filename_prefix(plat_save_dir());

    // 16 deja los colores originales; mas alto aclara (la pantalla es pequena y oscura).
    // Sin esto el juego abre un ajuste de brillo antes de empezar.
    std::string gamma = std::string(plat_save_dir()) + "gamma.lsp";
    if (FILE *f = fopen(gamma.c_str(), "rb"))
        fclose(f);
    else if (FILE *g = fopen(gamma.c_str(), "wb"))
    {
        fprintf(g, "(setq darkest_gray 32)\n");
        fclose(g);
    }
}

int get_key_binding(char const *dir, int i)
{
    static const struct { char const *name; int keys_struct::*key; } table[] =
    {
        { "left", &keys_struct::left }, { "left2", &keys_struct::left_2 },
        { "right", &keys_struct::right }, { "right2", &keys_struct::right_2 },
        { "up", &keys_struct::up }, { "up2", &keys_struct::up_2 },
        { "down", &keys_struct::down }, { "down2", &keys_struct::down_2 },
        { "b1", &keys_struct::b1 }, { "b2", &keys_struct::b2 },
        { "b3", &keys_struct::b3 }, { "b4", &keys_struct::b4 },
    };
    for (auto const &t : table)
        if (!strcasecmp(dir, t.name))
            return keys.*t.key;
    return 0;
}

void show_error_message(char const *title, char const *format, ...)
{
    char buffer[1024];
    va_list args;
    va_start(args, format);
    vsnprintf(buffer, sizeof buffer, format, args);
    va_end(args);
    printf("%s: %s\n", title, buffer);
}

void show_startup_error(char const *format, ...)
{
    char buffer[1024];
    va_list args;
    va_start(args, format);
    vsnprintf(buffer, sizeof buffer, format, args);
    va_end(args);
    plat_fatal(buffer);
}

int joy_init(int argc, char **argv) { return 0; }
void joy_status(int &b1, int &b2, int &b3, int &xv, int &yv) { b1 = b2 = b3 = xv = yv = 0; }
void joy_calibrate() {}

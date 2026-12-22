//  Version de PC, sin ventana: sigue un guion de botones y guarda capturas.
//  ABUSE_SCRIPT: lineas "ms orden args". Ordenes:
//    hold BOTONES | circle x y | stick x y | touch x y | untouch | shot nombre | quit
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <string>
#include <vector>
#include <sys/stat.h>
#include <time.h>

#include "platform.h"

struct Step { uint32_t ms; std::string cmd; char arg[64]; int a, b; };
static std::vector<Step> script;
static size_t next_step;
static PadState cur;
static uint8_t last_top[TOP_W * TOP_H], last_bot[BOT_W * BOT_H];
static uint32_t last_pal[256];
static uint32_t frames;

static uint32_t real_ms()
{
    timespec t; clock_gettime(CLOCK_MONOTONIC, &t);
    return t.tv_sec * 1000 + t.tv_nsec / 1000000;
}
uint32_t plat_ms() { static uint32_t t0 = real_ms(); return real_ms() - t0; }

void plat_init()
{
    plat_ms();
    char const *f = getenv("ABUSE_SCRIPT");
    if (FILE *fp = f ? fopen(f, "r") : NULL)
    {
        char line[256];
        while (fgets(line, sizeof line, fp))
        {
            Step s; char cmd[32] = ""; s.arg[0] = 0; s.a = s.b = 0;
            if (line[0] == '#' || sscanf(line, "%u %31s", &s.ms, cmd) < 2) continue;
            s.cmd = cmd;
            sscanf(line, "%*u %*s %63s", s.arg);
            sscanf(line, "%*u %*s %d %d", &s.a, &s.b);
            script.push_back(s);
        }
        fclose(fp);
    }
    mkdir(plat_save_dir(), 0777);
}
char const *plat_data_dir() { return getenv("ABUSE_DATA"); }
char const *plat_save_dir() { return getenv("ABUSE_SAVES"); }

static void shot(char const *name)
{
    char fn[512];
    snprintf(fn, sizeof fn, "%s/%s.ppm", getenv("ABUSE_SHOTS"), name);
    FILE *f = fopen(fn, "wb");
    fprintf(f, "P6\n400 480\n255\n");
    for (int y = 0; y < 480; y++)
        for (int x = 0; x < 400; x++)
        {
            uint32_t c = 0x202020;
            if (y < 240) c = last_pal[last_top[y * 400 + x]];
            else if (x >= 40 && x < 360) c = last_pal[last_bot[(y - 240) * 320 + x - 40]];
            fputc(c >> 16, f); fputc(c >> 8, f); fputc(c, f);
        }
    fclose(f);
}

// Graba lo que sonaria en ABUSE_AUDIO (PCM estereo de 16 bits, 22050 Hz)
static void (*audio_mix)(int16_t *, int);
static FILE *audio_out;
static uint64_t audio_done;
static void audio_tick()
{
    if (!audio_mix) return;
    uint64_t want = (uint64_t)plat_ms() * AUDIO_RATE / 1000;
    while (audio_done < want)
    {
        int16_t b[AUDIO_BLOCK * 2];
        audio_mix(b, AUDIO_BLOCK);
        if (audio_out) fwrite(b, 4, AUDIO_BLOCK, audio_out);
        audio_done += AUDIO_BLOCK;
    }
}
bool plat_audio_start(void (*mix)(int16_t *, int))
{
    char const *f = getenv("ABUSE_AUDIO");
    audio_out = f ? fopen(f, "wb") : NULL;
    audio_mix = mix;
    return true;
}
void plat_audio_stop() { audio_mix = NULL; if (audio_out) fclose(audio_out); audio_out = NULL; }
void plat_audio_lock() {}
void plat_audio_unlock() {}

void plat_poll(PadState &pad)
{
    audio_tick();
    static struct { char const *n; uint32_t b; } const names[] = {
        {"A",PAD_A},{"B",PAD_B},{"X",PAD_X},{"Y",PAD_Y},{"L",PAD_L},{"R",PAD_R},
        {"ZL",PAD_ZL},{"ZR",PAD_ZR},{"START",PAD_START},{"SELECT",PAD_SELECT},
        {"UP",PAD_UP},{"DOWN",PAD_DOWN},{"LEFT",PAD_LEFT},{"RIGHT",PAD_RIGHT} };
    while (next_step < script.size() && script[next_step].ms <= plat_ms())
    {
        Step const &s = script[next_step++];
        if (s.cmd == "hold")
        {
            cur.held = 0;
            char b[64]; strcpy(b, s.arg);
            for (char *p = strtok(b, "+"); p; p = strtok(NULL, "+"))
                for (auto const &n : names) if (!strcmp(p, n.n)) cur.held |= n.b;
        }
        else if (s.cmd == "circle") { cur.cx = s.a; cur.cy = s.b; }
        else if (s.cmd == "stick") { cur.rx = s.a; cur.ry = s.b; }
        else if (s.cmd == "touch") { cur.touch = true; cur.tx = s.a; cur.ty = s.b; }
        else if (s.cmd == "untouch") cur.touch = false;
        else if (s.cmd == "shot") shot(s.arg);
        else if (s.cmd == "quit") { fprintf(stderr, "frames %u in %u ms\n", frames, plat_ms()); exit(0); }
        // Un paso con cambio de botones por lectura, para no perder pulsaciones.
        break;
    }
    pad = cur;
}

void plat_present(uint8_t const *top, uint8_t const *bottom, uint32_t const *pal)
{
    memcpy(last_top, top, sizeof last_top);
    if (bottom) memcpy(last_bot, bottom, sizeof last_bot);
    memcpy(last_pal, pal, sizeof last_pal);
    frames++;
}
void plat_fatal(char const *msg) { fprintf(stderr, "FATAL: %s\n", msg); exit(1); }
extern "C" void plat_mark_clean_exit() {}

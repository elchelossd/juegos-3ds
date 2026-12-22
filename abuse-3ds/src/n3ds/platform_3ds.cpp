#include <3ds.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <sys/stat.h>

#include "platform.h"

// El juego usa bastante pila (interprete Lisp); 32 KB no alcanzan.
extern "C" { u32 __stacksize__ = 1024 * 1024; }

#define SAVE_DIR "/3ds/abuse/"
#define LOG_FILE SAVE_DIR "log.txt"

static bool clean_exit = false;
static bool gfx_on = false;

static bool booting = true;             // consola de texto abajo mientras carga

extern "C" char *getlogin() { return (char *)"player"; }

static void end_boot_console()
{
    // Lo que se escriba en stderr durante el juego va a un buffer que no se ve.
    static u16 hidden[320 * 240];
    static PrintConsole dummy;
    dummy = *consoleGetDefault();
    dummy.frameBuffer = hidden;
    consoleSelect(&dummy);
    gfxSetScreenFormat(GFX_BOTTOM, GSP_RGBA8_OES);
    gfxSetDoubleBuffering(GFX_BOTTOM, true);
    booting = false;
}

static void show_log_tail()
{
    // Si el juego se cierra solo, mostrar las ultimas lineas del registro.
    fflush(stdout);
    gfxSetScreenFormat(GFX_BOTTOM, GSP_RGB565_OES);
    gfxSetDoubleBuffering(GFX_BOTTOM, false);
    consoleInit(GFX_BOTTOM, NULL);
    fprintf(stderr, "\x1b[31mAbuse se cerro. Ultimas lineas:\x1b[0m\n\n");
    if (FILE *f = fopen(LOG_FILE, "rb"))
    {
        fseek(f, 0, SEEK_END);
        long n = ftell(f), from = n > 700 ? n - 700 : 0;
        fseek(f, from, SEEK_SET);
        char buf[701];
        size_t got = fread(buf, 1, 700, f);
        buf[got] = 0;
        fclose(f);
        fprintf(stderr, "%s\n", buf);
    }
    fprintf(stderr, "\nManda una foto de esto.\nSTART para salir.");
    while (aptMainLoop())
    {
        hidScanInput();
        if (hidKeysDown() & KEY_START)
            break;
        gspWaitForVBlank();
    }
}

// --- sonido: un hilo con mas prioridad que el juego rellena bloques cortos (58 ms en total) ---
static void (*audio_mix)(int16_t *, int);
static ndspWaveBuf audio_buf[4];
static s16 *audio_mem;
static LightLock audio_mutex;
static Thread audio_thread;
static volatile bool audio_run;
static volatile unsigned audio_gaps;

static void audio_loop(void *)
{
    int at = 0;
    bool primed = false;
    while (audio_run)
    {
        int idle = 0;
        for (auto const &b : audio_buf)
            idle += b.status == NDSP_WBUF_DONE || b.status == NDSP_WBUF_FREE;
        if (idle == 4 && primed)
            audio_gaps++;
        for (; idle > 0; idle--, at = (at + 1) & 3)
        {
            ndspWaveBuf &b = audio_buf[at];
            LightLock_Lock(&audio_mutex);
            audio_mix(b.data_pcm16, AUDIO_BLOCK);
            LightLock_Unlock(&audio_mutex);
            DSP_FlushDataCache(b.data_pcm16, AUDIO_BLOCK * 4);
            ndspChnWaveBufAdd(0, &b);
        }
        primed = true;
        svcSleepThread(4000000);
    }
}

bool plat_audio_start(void (*mix)(int16_t *, int))
{
    LightLock_Init(&audio_mutex);
    Result r = ndspInit();
    if (R_FAILED(r))
    {
        printf("ndspInit fallo: %08lx (falta /3ds/dspfirm.cdc?)\n", (unsigned long)r);
        return false;
    }
    audio_mem = (s16 *)linearAlloc(4 * AUDIO_BLOCK * 4);
    if (!audio_mem) { ndspExit(); return false; }
    memset(audio_buf, 0, sizeof audio_buf);
    for (int i = 0; i < 4; i++)
    {
        audio_buf[i].data_pcm16 = audio_mem + i * AUDIO_BLOCK * 2;
        audio_buf[i].nsamples = AUDIO_BLOCK;
    }
    ndspSetOutputMode(NDSP_OUTPUT_STEREO);
    ndspChnReset(0);
    ndspChnSetInterp(0, NDSP_INTERP_POLYPHASE);
    ndspChnSetRate(0, AUDIO_RATE);
    ndspChnSetFormat(0, NDSP_FORMAT_STEREO_PCM16);
    float vol[12] = { 1, 1 };
    ndspChnSetMix(0, vol);
    audio_mix = mix;
    s32 prio = 0x30;
    svcGetThreadPriority(&prio, CUR_THREAD_HANDLE);
    audio_run = true;
    audio_thread = threadCreate(audio_loop, NULL, 32 * 1024, prio - 4, -2, false);
    if (!audio_thread)
    {
        audio_run = false;
        ndspExit(); linearFree(audio_mem);
        return false;
    }
    return true;
}

void plat_audio_stop()
{
    if (!audio_run)
        return;
    audio_run = false;
    threadJoin(audio_thread, U64_MAX);
    threadFree(audio_thread);
    ndspChnWaveBufClear(0);
    ndspExit();
    linearFree(audio_mem);
    printf("Sonido: %u cortes\n", audio_gaps);
}

void plat_audio_lock() { LightLock_Lock(&audio_mutex); }
void plat_audio_unlock() { LightLock_Unlock(&audio_mutex); }

static void on_exit_handler()
{
    plat_audio_stop();
    if (!gfx_on)
        return;
    if (!clean_exit)
        show_log_tail();
    gfx_on = false;
    romfsExit();
    gfxExit();
}

void plat_init()
{
    osSetSpeedupEnable(true);           // New 3DS: 804 MHz y cache L2
    gfxInit(GSP_RGBA8_OES, GSP_RGBA8_OES, false);
    gfx_on = true;
    atexit(on_exit_handler);

    chdir("sdmc:/");
    mkdir("/3ds", 0777);
    mkdir("/3ds/abuse", 0777);
    if (freopen(LOG_FILE, "w", stdout))
        setvbuf(stdout, NULL, _IOLBF, 1024);
    consoleInit(GFX_BOTTOM, NULL);
    fprintf(stderr, "\n  ABUSE (1995)\n  New Nintendo 3DS\n\n  Cargando...\n\n");
    if (R_FAILED(romfsInit()))
        plat_fatal("No se pudo abrir romfs (los datos del juego).");
    printf("Memoria: %lu KB para la aplicacion\n",
           (unsigned long)(osGetMemRegionSize(MEMREGION_APPLICATION) / 1024));
}

char const *plat_data_dir() { return "romfs:/"; }
char const *plat_save_dir() { return SAVE_DIR; }

uint32_t plat_ms() { return (uint32_t)osGetTime(); }

static int axis(int v)
{
    // Los dos sticks llegan a unos 150; zona muerta y escala a 100.
    if (abs(v) < 18)
        return 0;
    v = v * 100 / 145;
    return v > 100 ? 100 : v < -100 ? -100 : v;
}

void plat_poll(PadState &pad)
{
    if (!aptMainLoop())
    {
        clean_exit = true;
        exit(0);
    }
    hidScanInput();
    u32 k = hidKeysHeld();
    static const struct { u32 key; uint32_t pad; } map[] =
    {
        { KEY_A, PAD_A }, { KEY_B, PAD_B }, { KEY_X, PAD_X }, { KEY_Y, PAD_Y },
        { KEY_L, PAD_L }, { KEY_R, PAD_R }, { KEY_ZL, PAD_ZL }, { KEY_ZR, PAD_ZR },
        { KEY_START, PAD_START }, { KEY_SELECT, PAD_SELECT },
        { KEY_DUP, PAD_UP }, { KEY_DDOWN, PAD_DOWN },
        { KEY_DLEFT, PAD_LEFT }, { KEY_DRIGHT, PAD_RIGHT },
    };
    pad.held = 0;
    for (auto const &m : map)
        if (k & m.key)
            pad.held |= m.pad;

    circlePosition c, r;
    hidCircleRead(&c);
    irrstCstickRead(&r);
    pad.cx = axis(c.dx); pad.cy = -axis(c.dy);
    pad.rx = axis(r.dx); pad.ry = -axis(r.dy);

    pad.touch = (k & KEY_TOUCH) != 0;
    if (pad.touch)
    {
        touchPosition t;
        hidTouchRead(&t);
        pad.tx = t.px; pad.ty = t.py;
    }
}

static void blit(gfxScreen_t which, uint8_t const *src, int w, int h, u32 const *lut)
{
    // La pantalla esta girada: cada columna es una linea de memoria, de abajo a arriba.
    u32 *dst = (u32 *)gfxGetFramebuffer(which, GFX_LEFT, NULL, NULL);
    for (int x = 0; x < w; x++)
    {
        uint8_t const *s = src + x + (h - 1) * w;
        for (int y = 0; y < h; y++, s -= w)
            *dst++ = lut[*s];
    }
}

void plat_present(uint8_t const *top, uint8_t const *bottom, uint32_t const *pal)
{
    if (booting)
    {
        end_boot_console();
        printf("Carga lista\n");
    }
    u32 lut[256];
    for (int i = 0; i < 256; i++)
        lut[i] = (pal[i] << 8) | 0xff;
    blit(GFX_TOP, top, TOP_W, TOP_H, lut);
    if (bottom)
        blit(GFX_BOTTOM, bottom, BOT_W, BOT_H, lut);
    gfxFlushBuffers();
    gfxScreenSwapBuffers(GFX_TOP, false);
    if (bottom)
        gfxScreenSwapBuffers(GFX_BOTTOM, false);
    gspWaitForVBlank();
}

void plat_fatal(char const *msg)
{
    printf("ERROR: %s\n", msg);
    exit(1);                            // el manejador de salida lo ensena
}

extern "C" void plat_mark_clean_exit() { clean_exit = true; }

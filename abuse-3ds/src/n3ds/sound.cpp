//  Sonido: 16 voces de efectos y una cancion en bucle, mezcladas aqui mismo.
//  La maquina solo pide bloques de muestras (platform_3ds: ndsp; platform_host: un .wav).
//  Efectos: WAV mono de 16 bits. Musica: IMA ADPCM estereo (tools/audio/ima.c). Todo a 22050 Hz.
#if defined HAVE_CONFIG_H
#   include "config.h"
#endif

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <string>

#include "sdlport/sound.h"
#include "platform.h"

extern int sfx_volume, music_volume;

namespace
{

struct Chunk { int16_t *data; int len; };
struct Voice { Chunk const *c; int pos, l, r; };        // l, r: 0..256

enum { VOICES = 16, SAME_MAX = 3, SAME_GAP = AUDIO_RATE / 25 };
Voice voices[VOICES];

struct Track
{
    FILE *f;
    char name[16];
    uint32_t frames, left;
    int16_t pred0[2]; uint8_t idx0[2];                  // estado al empezar el bucle
    int pred[2], idx[2];
    uint8_t buf[4096]; int at, got;
};
Track cur, next;                                        // next espera a que cur se apague
int fade, fade_to;                                      // 0..4096
int song_vol = 127;
bool ready;

int16_t const step_table[89] =
{
    7,8,9,10,11,12,13,14,16,17,19,21,23,25,28,31,34,37,41,45,50,55,60,66,73,80,88,97,107,118,130,143,
    157,173,190,209,230,253,279,307,337,371,408,449,494,544,598,658,724,796,876,963,1060,1166,1282,1411,
    1552,1707,1878,2066,2272,2499,2749,3024,3327,3660,4026,4428,4871,5358,5894,6484,7132,7845,8630,9493,
    10442,11487,12635,13899,15289,16818,18500,20350,22385,24623,27086,29794,32767
};
int8_t const index_table[8] = { -1, -1, -1, -1, 2, 4, 6, 8 };

inline int decode(Track &t, int ch, int n)
{
    int st = step_table[t.idx[ch]], d = st >> 3;
    if (n & 4) d += st;
    if (n & 2) d += st >> 1;
    if (n & 1) d += st >> 2;
    int p = t.pred[ch] + ((n & 8) ? -d : d);
    t.pred[ch] = p = p > 32767 ? 32767 : p < -32768 ? -32768 : p;
    int i = t.idx[ch] + index_table[n & 7];
    t.idx[ch] = i < 0 ? 0 : i > 88 ? 88 : i;
    return p;
}

void rewind_track(Track &t)
{
    fseek(t.f, 16, SEEK_SET);
    t.left = t.frames; t.at = t.got = 0;
    for (int i = 0; i < 2; i++) { t.pred[i] = t.pred0[i]; t.idx[i] = t.idx0[i]; }
}

void close_track(Track &t)
{
    if (t.f) fclose(t.f);
    t.f = NULL; t.name[0] = 0;
}

bool open_track(Track &t, char const *name)
{
    std::string fn = std::string(plat_data_dir()) + "music/" + name + ".abm";
    uint8_t h[16];
    t.f = fopen(fn.c_str(), "rb");
    if (!t.f) { printf("Musica: falta %s\n", fn.c_str()); return false; }
    setvbuf(t.f, NULL, _IONBF, 0);                      // ya leemos de 4 KB en 4 KB
    if (fread(h, 1, 16, t.f) != 16 || memcmp(h, "ABM1", 4)) { close_track(t); return false; }
    memcpy(&t.frames, h + 4, 4);
    memcpy(t.pred0, h + 8, 4);
    t.idx0[0] = h[12] > 88 ? 88 : h[12]; t.idx0[1] = h[13] > 88 ? 88 : h[13];
    if (!t.frames) { close_track(t); return false; }
    snprintf(t.name, sizeof t.name, "%s", name);
    rewind_track(t);
    return true;
}

// Siguiente par de muestras de la cancion; false si no se puede leer
inline bool music_frame(Track &t, int &l, int &r)
{
    if (!t.left) rewind_track(t);
    if (t.at == t.got)
    {
        t.got = (int)fread(t.buf, 1, sizeof t.buf, t.f); t.at = 0;
        if (t.got <= 0) { t.got = 0; return false; }
    }
    int b = t.buf[t.at++]; t.left--;
    l = decode(t, 0, b & 15); r = decode(t, 1, b >> 4);
    return true;
}

// Limitador suave: por debajo de 3/4 no toca nada
inline int16_t squash(int v)
{
    int a = v < 0 ? -v : v;
    if (a > 24576)
    {
        a -= 24576;
        a = 24576 + (int)((int64_t)a * 8191 / (a + 8191));
    }
    return (int16_t)(v < 0 ? -a : a);
}

void mix(int16_t *out, int n)
{
    static int acc[AUDIO_BLOCK * 2];
    while (n > 0)
    {
        int len = n < AUDIO_BLOCK ? n : AUDIO_BLOCK;
        memset(acc, 0, len * 2 * sizeof(int));
        if (!cur.f && next.f)
        {
            cur = next; next.f = NULL; next.name[0] = 0;
            fade = 0; fade_to = 4096;
        }
        if (cur.f)
        {
            for (int i = 0; i < len; i++)
            {
                int l, r;
                if (!music_frame(cur, l, r)) { close_track(cur); break; }
                if (fade < fade_to) fade++; else if (fade > fade_to) fade -= 2;
                if (fade < 0) fade = 0;
                int g = fade * song_vol >> 7;           // 0..4064
                acc[i * 2] += (l * g >> 12) * 9 >> 4;
                acc[i * 2 + 1] += (r * g >> 12) * 9 >> 4;
            }
            if (cur.f && fade == 0 && fade_to == 0) close_track(cur);
        }
        for (Voice &v : voices)
        {
            if (!v.c) continue;
            int m = v.c->len - v.pos; if (m > len) m = len;
            int16_t const *s = v.c->data + v.pos;
            for (int i = 0; i < m; i++)
            {
                acc[i * 2] += s[i] * v.l >> 8;
                acc[i * 2 + 1] += s[i] * v.r >> 8;
            }
            v.pos += m;
            if (v.pos >= v.c->len) v.c = NULL;
        }
        for (int i = 0; i < len * 2; i++) out[i] = squash(acc[i]);
        out += len * 2; n -= len;
    }
}

struct Lock { Lock() { plat_audio_lock(); } ~Lock() { plat_audio_unlock(); } };

uint32_t u32(uint8_t const *p) { return p[0] | p[1] << 8 | p[2] << 16 | (uint32_t)p[3] << 24; }

std::string volume_file() { return std::string(plat_save_dir()) + "volume.txt"; }

} // namespace

int sound_init(int argc, char **argv)
{
    if (FILE *f = fopen(volume_file().c_str(), "r"))
    {
        int s, m;
        if (fscanf(f, "%d %d", &s, &m) == 2 && s >= 0 && s <= 127 && m >= 0 && m <= 127)
            { sfx_volume = s; music_volume = m; }
        fclose(f);
    }
    ready = plat_audio_start(mix);
    printf("Sonido: %s\n", ready ? "listo" : "no disponible");
    return ready ? SFX_INITIALIZED | MUSIC_INITIALIZED : 0;
}

void sound_save_volume()
{
    if (FILE *f = fopen(volume_file().c_str(), "w"))
    {
        fprintf(f, "%d %d\n", sfx_volume, music_volume);
        fclose(f);
    }
}

void sound_uninit()
{
    if (!ready) return;
    ready = false;
    plat_audio_stop();
    close_track(cur); close_track(next);
}
void print_sound_options() {}

sound_effect::sound_effect(char const *filename)
{
    Chunk *c = new Chunk; c->data = NULL; c->len = 0;
    m_chunk = c;
    std::string fn = std::string(plat_data_dir()) + filename;
    FILE *f = fopen(fn.c_str(), "rb");
    if (!f) { printf("Efecto: falta %s\n", fn.c_str()); return; }
    uint8_t h[44];                                      // cabecera fija: los escribe gen_sfx.py
    if (fread(h, 1, 44, f) == 44 && !memcmp(h, "RIFF", 4) && !memcmp(h + 36, "data", 4)
        && h[22] == 1 && h[34] == 16 && u32(h + 24) == AUDIO_RATE)
    {
        int n = u32(h + 40) / 2;
        if (n > 0 && n < AUDIO_RATE * 20 && (c->data = (int16_t *)malloc(n * 2)))
            c->len = (int)fread(c->data, 2, n, f);
    }
    else
        printf("Efecto: formato raro en %s\n", fn.c_str());
    fclose(f);
}

sound_effect::~sound_effect()
{
    Chunk *c = (Chunk *)m_chunk;
    {
        Lock lock;                                      // que nadie siga sonando con esta memoria
        for (Voice &v : voices) if (v.c == c) v.c = NULL;
    }
    free(c->data);
    delete c;
}

void sound_effect::play(int volume, int pitch, int panpot)
{
    Chunk *c = (Chunk *)m_chunk;
    if (!ready || !c->len || volume <= 0) return;
    if (volume > 127) volume = 127;
    if (panpot < 0) panpot = 0; else if (panpot > 255) panpot = 255;
    // 128 es el centro; 255 izquierda del todo. El lado contrario nunca se apaga entero.
    int l = panpot >= 128 ? 256 : 64 + panpot * 3 / 2, r = panpot <= 128 ? 256 : 64 + (255 - panpot) * 3 / 2;
    l = l * volume >> 7; r = r * volume >> 7;

    Lock lock;
    Voice *slot = NULL, *oldest = NULL; int same = 0;
    for (Voice &v : voices)
    {
        if (!v.c) { if (!slot) slot = &v; continue; }
        if (v.c != c) continue;
        if (v.pos < SAME_GAP)                           // repetido casi a la vez: basta uno
        {
            if (l > v.l) v.l = l;
            if (r > v.r) v.r = r;
            return;
        }
        same++;
        if (!oldest || v.pos > oldest->pos) oldest = &v;
    }
    if (same >= SAME_MAX) slot = oldest;
    if (!slot)
    {
        slot = voices;                                  // lleno: quitar al que menos se oye
        for (Voice &v : voices) if (v.l + v.r < slot->l + slot->r) slot = &v;
        if (slot->l + slot->r > l + r) return;
    }
    slot->c = c; slot->pos = 0; slot->l = l; slot->r = r;
}

// El motor pide "music/abuseNN.hmi" (NN: nivel), "music/intro.hmi" o "music/victory.hmi"
song::song(char const *filename)
{
    static char const *const by_level[] =
    {
        "acero", "acero", "tuneles", "colmena", "turbina", "sotano", "alarma",
        "oxido", "reactor", "colmena", "vacio", "caza", "tuneles", "turbina",
        "alarma", "sotano", "oxido", "caza", "reactor", "vacio", "caza", "alarma"
    };
    int n; char const *t = "intro";
    if (sscanf(filename, "music/abuse%d", &n) == 1)
        t = by_level[(unsigned)n % (sizeof by_level / sizeof *by_level)];
    else if (strstr(filename, "victory"))
        t = "victoria";
    m_track = t;
}

song::~song() { stop(); }

void song::play(unsigned char volume)
{
    if (!ready) return;
    Track t; memset(&t, 0, sizeof t);
    {
        Lock lock;
        song_vol = volume;
        if (cur.f && !strcmp(cur.name, m_track))        // la misma: seguir donde iba
        {
            close_track(next); fade_to = 4096;
            return;
        }
    }
    if (!open_track(t, m_track)) return;
    printf("Musica: %s\n", m_track);
    Lock lock;
    close_track(next);
    next = t; fade_to = 0;
}

void song::stop(long fadeout_time)
{
    if (!ready) return;
    Lock lock;
    close_track(next); fade_to = 0;
}

int song::playing()
{
    if (!ready) return 1;
    Lock lock;
    return next.f || (cur.f && fade_to);
}

void song::set_volume(int volume)
{
    Lock lock;
    song_vol = volume < 0 ? 0 : volume > 127 ? 127 : volume;
}

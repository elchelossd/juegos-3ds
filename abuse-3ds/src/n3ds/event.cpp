//  Controles de 3DS convertidos en el teclado y raton que espera Abuse.
#if defined HAVE_CONFIG_H
#   include "config.h"
#endif

#include "common.h"

#include <math.h>
#include <deque>

#include "image.h"
#include "palette.h"
#include "video.h"
#include "event.h"
#include "sprite.h"
#include "game.h"
#include "platform.h"

struct RawEvent { int type, key, button; ivec2 pos; };

static std::deque<RawEvent> queue;
static uint32_t last_poll;
static uint32_t held;                   // botones que el juego cree pulsados
static uint32_t press_ms[16];
static int sent_key[16];
static int key_refs[JK_MAX_KEY + 1];
static float mouse_x = 200, mouse_y = 120;
static int buttons;
static bool touching, touch_clicked;
static int touch_weapon = -1;
static bool dpad_last;                  // en menus: A = Enter en vez de clic
static float aim_x = 1, aim_y = 0;
static uint32_t aim_ms;
static bool was_in_game;
static int center_x = -1, center_y = -1;

// Minimo que dura una pulsacion: el juego solo mira los botones 15 veces por segundo.
enum { MIN_PRESS = 100, AIM_RADIUS = 80, GUN_HEIGHT = 16 };

static ivec2 mouse_pos()
{
    return ivec2(Min(Max((int)mouse_x, 0), xres - 1),
                 Min(Max((int)mouse_y, 0), yres - 1));
}

static void push(int type, int key = 0)
{
    RawEvent e = { type, key, buttons, mouse_pos() };
    queue.push_back(e);
}

static void key_event(int key, bool down)
{
    // Varios botones pueden dar la misma tecla (A y arriba).
    if (down ? key_refs[key]++ == 0 : --key_refs[key] == 0)
        push(down ? EV_KEY : EV_KEYRELEASE, key);
}

static void click(int button, bool down)
{
    buttons = down ? buttons | button : buttons & ~button;
    push(EV_MOUSE_BUTTON);
}

enum { CLICK = -1, NOTHING = 0 };

static int key_for(int bit, bool in_game)
{
    switch (1 << bit)
    {
    case PAD_UP: return JK_UP;
    case PAD_DOWN: return JK_DOWN;
    case PAD_LEFT: return JK_LEFT;
    case PAD_RIGHT: return JK_RIGHT;
    }
    if (in_game)
        switch (1 << bit)
        {
        case PAD_A: return JK_UP;               // saltar
        case PAD_B: return JK_DOWN;             // usar / bajar
        case PAD_R: case PAD_ZR: return JK_SPACE;       // disparar
        case PAD_L: case PAD_ZL: return JK_SHIFT_L;     // poder especial
        case PAD_X: return JK_INSERT;           // arma siguiente
        case PAD_Y: return JK_CTRL_R;           // arma anterior
        case PAD_START: return JK_ESC;
        case PAD_SELECT: return 'p';
        }
    bool paused = the_game && the_game->state == PAUSE_STATE;
    if (!in_game)
        switch (1 << bit)
        {
        case PAD_B: if (paused) return JK_ENTER; return JK_ESC;
        case PAD_A: return dpad_last || paused ? JK_ENTER : (int)CLICK;
        case PAD_START:
            // En el menu principal, START vuelve a la partida
            if (the_game && the_game->state == MENU_STATE && current_level
                && !wm->has_visible_window())
                return JK_ESC;
            return JK_ENTER;
        case PAD_SELECT: return JK_ENTER;
        case PAD_R: case PAD_L: return CLICK;
        }
    return NOTHING;
}

static void release(int bit)
{
    int key = sent_key[bit];
    held &= ~(1u << bit);
    sent_key[bit] = NOTHING;
    if (key == CLICK)
        click(LEFT_BUTTON, false);
    else if (key != NOTHING)
        key_event(key, false);
}

// Lee los controles y encola lo que haya cambiado. Se llama tambien mientras
// el juego espera al siguiente cuadro, para no perder toques cortos.
void n3ds_pump()
{
    uint32_t now = plat_ms();
    uint32_t dt = now - last_poll;
    if (dt < 4)
        return;
    last_poll = now;
    if (dt > 50)
        dt = 50;

    PadState pad;
    plat_poll(pad);
    if (!main_screen)
        return;

    bool in_game = hud_in_game();
    if (in_game != was_in_game)
    {
        // Soltar todo al cambiar de modo: la misma tecla significa otra cosa.
        for (int b = 0; b < 16; b++)
            if (held & (1u << b))
            {
                release(b);
                held |= 1u << b;        // no repetir hasta que se suelte de verdad
            }
        if (buttons)
            click(buttons, false);
        touch_weapon = -1;
        touch_clicked = false;
        dpad_last = false;
        was_in_game = in_game;
    }

    uint32_t want = pad.held;
    if (in_game)
    {
        if (pad.cx < -35) want |= PAD_LEFT;
        if (pad.cx > 35) want |= PAD_RIGHT;
        // Arriba salta: pedir mas inclinacion para no saltar sin querer.
        if (pad.cy < -65) want |= PAD_UP;
        if (pad.cy > 65) want |= PAD_DOWN;
    }

    ivec2 before = mouse_pos();

    if (in_game)
    {
        float len = sqrtf((float)(pad.rx * pad.rx + pad.ry * pad.ry));
        bool aim_touch = pad.touch && pad.ty >= HUD_AIM_Y;
        if (len > 25)
        {
            aim_x = pad.rx / len;
            aim_y = pad.ry / len;
            aim_ms = now;
        }
        else if (now - aim_ms > 400 && ((pad.cx > 35 || (want & PAD_RIGHT)) ? aim_x < 0
                                      : (pad.cx < -35 || (want & PAD_LEFT)) ? aim_x > 0 : false))
            aim_x = -aim_x;             // sin apuntar, mirar hacia donde se camina

        if (aim_touch)
        {
            mouse_x = pad.tx * (float)TOP_W / BOT_W;
            mouse_y = (pad.ty - HUD_AIM_Y) * (float)TOP_H / (BOT_H - HUD_AIM_Y);
            float dx = mouse_x - center_x, dy = mouse_y - (center_y - GUN_HEIGHT);
            float l = sqrtf(dx * dx + dy * dy);
            if (l > 4)
            {
                aim_x = dx / l;
                aim_y = dy / l;
                aim_ms = now;
            }
        }
        else if (center_x >= 0)
        {
            mouse_x = center_x + aim_x * AIM_RADIUS;
            mouse_y = center_y - GUN_HEIGHT + aim_y * AIM_RADIUS;
        }

        int w = pad.touch && !touching ? hud_weapon_at(pad.tx, pad.ty) : -1;
        if (w >= 0)
        {
            touch_weapon = w;
            key_event('1' + w, true);
        }
        else if (!pad.touch && touch_weapon >= 0)
        {
            key_event('1' + touch_weapon, false);
            touch_weapon = -1;
        }
    }
    else
    {
        int sx = pad.cx + pad.rx, sy = pad.cy + pad.ry;
        mouse_x += sx * abs(sx) * 0.000022f * dt;
        mouse_y += sy * abs(sy) * 0.000022f * dt;
        if (pad.touch)
        {
            mouse_x = pad.tx + (TOP_W - BOT_W) / 2;
            mouse_y = pad.ty;
        }
        mouse_x = Min(Max(mouse_x, 0.f), (float)(xres - 1));
        mouse_y = Min(Max(mouse_y, 0.f), (float)(yres - 1));
    }

    if (mouse_pos() != before)
    {
        if (!in_game)
            dpad_last = false;
        push(EV_MOUSE_MOVE);
    }

    if (!in_game && pad.touch && !touching)
    {
        touch_clicked = true;
        click(LEFT_BUTTON, true);
    }
    else if (!pad.touch && touch_clicked)
    {
        touch_clicked = false;
        click(LEFT_BUTTON, false);
    }
    touching = pad.touch;

    for (int b = 0; b < 14; b++)
    {
        uint32_t bit = 1u << b;
        if ((want & bit) && !(held & bit))
        {
            if (!in_game && (bit & (PAD_UP | PAD_DOWN | PAD_LEFT | PAD_RIGHT)))
                dpad_last = true;
            held |= bit;
            press_ms[b] = now;
            sent_key[b] = key_for(b, in_game);
            if (sent_key[b] == CLICK)
                click(LEFT_BUTTON, true);
            else if (sent_key[b] != NOTHING)
                key_event(sent_key[b], true);
        }
        else if (!(want & bit) && (held & bit) && now - press_ms[b] >= MIN_PRESS)
            release(b);
    }
}

void EventHandler::SysInit()
{
    m_right_stick_x = m_right_stick_y = -1;
    m_ignore_wheel_events = false;
}

void EventHandler::SysWarpMouse(ivec2 pos)
{
    mouse_x = pos.x;
    mouse_y = pos.y;
}

int EventHandler::IsPending()
{
    if (!m_pending)
    {
        center_x = m_right_stick_x;
        center_y = m_right_stick_y;
        n3ds_pump();
        if (!queue.empty() || m_events.first())
            m_pending = 1;
    }
    return m_pending;
}

void EventHandler::SysEvent(Event &ev)
{
    m_pending = 0;

    ev.type = EV_SPURIOUS;
    ev.key = 0;
    ev.mouse_move = m_pos;
    ev.mouse_button = m_button;
    if (queue.empty())
        return;

    RawEvent e = queue.front();
    queue.pop_front();
    ev.type = e.type;
    ev.key = e.key;
    ev.mouse_move = m_pos = e.pos;
    ev.mouse_button = m_button = e.button;
}

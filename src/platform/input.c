/* Keyboard/joystick input — port of TDEGA 0x5C24, 0x67DD..0x6939, 0x7864, 0x8AFD, 0x92A8, 0x95B0, 0x95D9,
 * 0x95F4 (reduced), 0xA12F (port/spec/platform.md §4.5, §5; game_flow.md scores_enter_name).
 *
 * Register note: after a Ctrl hotkey or a pause, 0x5C24 returns 0xFF00 | DH where DX is whatever the
 * called routines left in it (the drained key, the last key read by the pause's getkey_wait, or 0x201
 * from the joystick reader). The internal helpers below thread that DX value explicitly. */
#include "input.h"
#include <string.h>

#include "../host.h"
#include "../symbols.h"
#include "gfx.h"
#include "timer.h"

static void joy_calibrate_screen(void);

bool input_paused(void)
{
    return DSB(DS_modal_pause) != 0;
}

/* INT 16h AH=00h repeated while AH=01h reports a key: returns the LAST buffered key. */
static u16 kbd_drain_last(void)
{
    u16 k = 0;
    do {
        host_kbd_read(&k);
    } while (host_kbd_peek(NULL));
    return k;
}

/* 0xA12F joy_read with its DX side effect (DX = 201h when the reader runs). */
static u8 joy_read_dx(u16 *dx)
{
    if (DSB(DS_joy_enabled) == 0) return 0;
    *dx = 0x201;
    return joy_read();
}

/* 0xA12F joy_read */
u8 joy_read(void)
{
    if (DSB(DS_joy_enabled) == 0) return 0;
    /* PORT: port 201h one-shot timing and the adaptive min/max calibration (DS:6A3E..6A5A) are replaced by
     * fixed thresholds on the host gamepad (platform.md §5). The returned bit format is kept:
     * 1 up, 2 down, 4 right, 8 left, 0x10 button A, 0x20 button B. No gamepad -> no bits. */
    u8 res = 0;
    s16 x, y;
    u8 buttons;
    if (host_joy_read(&x, &y, &buttons)) {
        if (x < -16384) res |= 8;
        else if (x >= 16384) res |= 4;
        if (y < -16384) res |= 1;
        else if (y >= 16384) res |= 2;
        if (buttons & 1) res |= 0x10;
        if (buttons & 2) res |= 0x20;
    }
    DSB(DS_joy_result) = res;
    return res;
}

/* 0x6846 getkey_kbd_ctrl: drain the buffer, keep the last key, handle Ctrl hotkeys. */
static u16 getkey_kbd_ctrl(u16 *dx);
static u16 getkey_wait_dx(u16 *dx);

/* ---------------------------------------------------------------- mouse (PORT) */

/* Steering is absolute. Only menus use vertical movement. */
static bool mouse_selecting;
static int menu_mode;
static bool showing_scores;
static MouseScroll menu_scroll;
static int clicked_row;

/* Latch the original target through a drag. Use event timestamps so two quick
 * clicks between simulation ticks still count as a double click. */
static uint64_t press_ns;        /* 0 = no press in progress */
static int      press_cell;      /* cell latched at press time, CELL_NONE = road */
static uint64_t pending_fire_ns;
static u8       fire_polls;
static u8       gear_polls;
static s16      gear_dir;
static u16      key_pending;     /* GBOX tap: the 'd' character word, returned by the next poll */

/* PORT: on-screen keyboard owns clicks while set; getkey()/mouse_menu() leave them queued for
 * text_input_line instead of converting them into Enter/Esc. */
static bool mouse_ui_capture;

void input_reset_mouse(void)
{
    if (!host_mouse_enabled()) return;
    host_mouse_flush();
    press_ns = pending_fire_ns = 0;
    menu_scroll = (MouseScroll){0};
    gear_polls = fire_polls = key_pending = 0;
}

static void mouse_sound_toggle(void)
{
    if (DSB(DS_snd_flags) & 4) {
        DSB(DS_snd_flags) &= 3;
    } else {
        DSB(DS_snd_flags) |= 4;
        if (DSB(DS_snd_flags) & 2) DSB(DS_snd_playing) |= 2;
    }
}

static void mouse_pause(void)
{
    if (DSB(DS_modal_pause) != 0) return;
    u16 dx = 0;
    DSB(DS_modal_pause) = 1;
    getkey_wait_dx(&dx);
    DSB(DS_modal_pause) = 0;
}

/* True when a completed QUIT hold needs to be delivered on this poll. */
static bool mouse_gestures(void)
{
    MouseEvent event;
    while (host_mouse_event(&event)) {
        if (!event.down) {
            if (press_ns && press_cell == CELL_QUIT && mouse_is_quit_hold(press_ns, event.ns)) {
                press_ns = 0;
                return true;  /* release landed between the last poll and this one */
            }
            if (press_ns && mouse_is_tap(press_ns, event.ns)) {
                if (press_cell == CELL_NONE) pending_fire_ns = event.ns;
                else if (press_cell == CELL_STEER_L || press_cell == CELL_STEER_R || press_cell == CELL_BRAKE)
                    fire_polls = FIRE_PULSE_POLLS;
            }
            press_ns = 0;
            continue;
        }
        press_cell = drive_cell_at(event.x, event.y);
        if (press_cell == CELL_NONE && mouse_is_double(event.ns, pending_fire_ns)) {
            pending_fire_ns = press_ns = 0;
            mouse_pause();
            return false;
        }
        press_ns = event.ns;
        if (press_cell == CELL_GEAR_UP || press_cell == CELL_GEAR_DOWN) {
            gear_dir = press_cell == CELL_GEAR_UP ? 1 : -1;
            gear_polls = FIRE_PULSE_POLLS;
        } else if (press_cell == CELL_SOUND) mouse_sound_toggle();
        else if (press_cell == CELL_GBOX) key_pending = 0xFF00u | 'd';
    }
    if (!host_mouse_held()) press_ns = 0;    /* focus lost or pointer left the viewport */
    if (pending_fire_ns && host_time_ns() >= pending_fire_ns + (uint64_t)MOUSE_DOUBLE_MS * 1000000u) {
        pending_fire_ns = 0;
        fire_polls = FIRE_PULSE_POLLS;
    }
    return false;
}

/* PORT: the strip cell latched by the press in progress, for the renderer's pressed highlight. */
int mouse_press_cell(void)
{
    return press_ns && host_mouse_held() ? press_cell : CELL_NONE;
}

static u16 mouse_drive(void)
{
    s16 x = 0, y = 0;
    if (mouse_gestures()) return 0xFFFFu;
    uint64_t now = host_time_ns();

    /* PORT: fire is emitted neutral (direction 0) — simulation ignores it for gear selection, so a
     * tap can never shift a gear while still satisfying wait_fire_button's bit 0x10. */
    if (fire_polls > 0) { fire_polls--; return 0x10u; }
    if (gear_polls > 0) {                                /* deliberate ▲ ▼ pulse: fire + direction */
        gear_polls--;
        return (u16)((gear_dir > 0 ? 1u : 5u) | 0x10u);
    }
    if (key_pending != 0) {                              /* GBOX tap: same word as the 'd' key */
        u16 k = key_pending;
        key_pending = 0;
        return k;
    }
    /* PORT: QUIT held for MOUSE_QUIT_MS is the keyboard Esc word (0xFFFF). The press is consumed
     * so its release is not a tap; a release before that is a tap that does nothing. */
    if (press_ns != 0 && press_cell == CELL_QUIT && host_mouse_held() && mouse_is_quit_hold(press_ns, now)) {
        press_ns = 0;
        return 0xFFFFu;
    }

    /* PORT: absolute pointer steering. In demo mode a parked pointer must not count as input
     * (sim_tick ends the demo on any nonzero word), so only gestures reach the simulation there. */
    bool known = host_mouse_pos(&x, &y);
    s16 steer = DSW(DS_demo_mode) != 0 ? 0 : mouse_steer_abs(known, x, y);
    bool up = false, down = false;
    bool holding = press_ns != 0 && host_mouse_held() && mouse_is_hold(press_ns, now);
    if (holding) {
        switch (press_cell) {
        case CELL_STEER_L: steer = (s16)-MOUSE_OFF_THRESH; up = true; break;   /* accelerate + turn */
        case CELL_STEER_R: steer = (s16) MOUSE_OFF_THRESH; up = true; break;
        case CELL_NONE:    up = true; break;                                   /* accelerate */
        case CELL_BRAKE:   down = true; break;
        default: break;                                                        /* gear/sound: no hold */
        }
    }
    return mouse_direction(steer, up, down);
}

static u16 getkey_kbd_ctrl(u16 *dx)
{
    u16 k = kbd_drain_last();
    *dx = k;
    u8 al = (u8)k;
    if ((s8)al >= 0x20) return al;              /* ASCII, AH = 0 */
    if (al == 0) return k;                      /* extended: scan << 8 */
    /* PORT: AL >= 0x80 indexes past the CS:686B jump table in the original (crash); ignore the key. */
    if (al >= 0x80) return 0;
    switch (al) {                               /* CS:686B */
    case 0x0A:                                  /* Ctrl-J: joystick on (no modal_pause here) */
        DSB(DS_joy_enabled) = 1;
        if (DSB(DS_joy_calibrated) == 0) joy_calibrate_screen();
        return 0;
    case 0x0B:                                  /* Ctrl-K: keyboard only */
        DSB(DS_joy_enabled) = 0;
        return 0;
    case 0x10:                                  /* Ctrl-P: pause */
        DSB(DS_modal_pause) = 1;
        getkey_wait_dx(dx);
        DSB(DS_modal_pause) = 0;
        return 0;
    case 0x11:                                  /* Ctrl-Q: sound off */
        DSB(DS_snd_flags) &= 3;
        return 0;
    case 0x13:                                  /* Ctrl-S: sound on, resume loop at the stale pointer */
        DSB(DS_snd_flags) |= 4;
        if (DSB(DS_snd_flags) & 2) DSB(DS_snd_playing) |= 2;
        return 0;
    default:                                    /* Enter 0x0D, BS 0x08, Esc 0x1B, ... */
        return al;
    }
}

/* 0x67F8 getkey_kbd (mode 0) */
static u16 getkey_kbd(void)
{
    u16 k;
    if (!host_kbd_peek(NULL)) return 0;
    host_kbd_read(&k);
    if ((u8)k != 0) k &= 0x00FF;
    return k;
}

/* 0x680E getkey_kbd_joy_level (mode 2, unused) */
static u16 getkey_kbd_joy_level(u16 *dx)
{
    DSB(DS_kbd_shift_btn) = host_kbd_shift_flags() & 3;
    if (host_kbd_peek(NULL)) return getkey_kbd_ctrl(dx);
    u16 j = joy_read_dx(dx);
    if (j == 0) return 0;
    u8 hi = (u8)(j >> 4);
    DSB(DS_kbd_shift_btn) |= hi;
    if (hi) return 0x000D;
    return DSW((u16)(DS_joy_menu_scan + (j & 0x0F) * 2));
}

/* 0x68F4 getkey_kbd_joy_edge (mode 4, the one main selects) */
static u16 getkey_kbd_joy_edge(u16 *dx)
{
    DSB(DS_kbd_shift_btn) = host_kbd_shift_flags() & 3;
    if (host_kbd_peek(NULL)) return getkey_kbd_ctrl(dx);
    u16 j = joy_read_dx(dx);
    u8 hi = (u8)(j >> 4);
    DSB(DS_kbd_shift_btn) |= hi;
    u16 r = hi ? 0x000D : DSW((u16)(DS_joy_menu_scan + (j & 0x0F) * 2));
    if (r == DSW(DS_joy_menu_last)) return 0;
    DSW(DS_joy_menu_last) = r;
    return r;
}

int mouse_menu_mode(void) { return menu_mode; }

static u16 mouse_menu(void)
{
    if (!host_mouse_enabled() || mouse_ui_capture) return 0;
    s16 x, y;
    while (host_mouse_click(&x, &y)) {
        menu_scroll.offset = 0;
        host_mouse_motion_y();
        if (menu_mode == MOUSE_CONFIRM) {
            int answer = mouse_exit_key(x, y);
            if (answer) return (u16)answer;
            continue;
        }
        if (menu_mode == MOUSE_NO_MENU || DSB(DS_modal_pause)) return 0x0D;
        if (showing_scores) { x += SCORE_BUTTON_DX; y += SCORE_BUTTON_DY; }
        switch (menu_cell_at(x, y)) {
        case MENU_CELL_SOUND: mouse_sound_toggle(); break;
        case MENU_CELL_BACK:  return 0x1B;
        default:
            if (mouse_selecting && x >= 32 && x < 288 && y >= 90 && y < 110)
                clicked_row = y >= 100;
            return 0x0D;
        }
    }
    s16 dy = host_mouse_motion_y();
    if (!mouse_selecting || !dy || DSB(DS_modal_pause)) return 0;
    if (host_mouse_pos(&x, &y) && menu_cell_at(x, y) != MENU_CELL_NONE) {
        menu_scroll.offset = 0;
        return 0;
    }
    int step = mouse_scroll_step(&menu_scroll, dy, host_time_ns());
    return step < 0 ? 0x4800 : step > 0 ? 0x5000 : 0;
}

/* 0x67E8 getkey dispatch through CS:67F2[input_mode], with the mouse consulted when it yields nothing. */
static u16 getkey_dx(u16 *dx)
{
    switch (DSW(DS_input_mode)) {
    case 0: return getkey_kbd();
    case 2: { u16 k = getkey_kbd_joy_level(dx); if (k != 0) return k; break; }
    case 4: { u16 k = getkey_kbd_joy_edge(dx);   if (k != 0) return k; break; }
    default:
        /* PORT: other modes jump through code bytes in the original; treat as "no key". */
        break;
    }
    return mouse_menu();
}

u16 getkey(void)
{
    u16 dx = 0;
    return getkey_dx(&dx);
}

/* 0x67DD */
static u16 getkey_wait_dx(u16 *dx)
{
    u16 k;
    while ((k = getkey_dx(dx)) == 0) host_pump();
    return k;
}

u16 getkey_wait(void)
{
    u16 dx = 0;
    return getkey_wait_dx(&dx);
}

/* 0x6939 */
void kbd_flush(void)
{
    host_kbd_flush();
    input_reset_mouse();
}

/* 0x8AFD */
void input_set_mode(u16 mode)
{
    DSW(DS_input_mode) = mode;
}

/* PORT: held-key driving controls. Direction codes as in the original (1 up, 2 up-right, 3 right,
 * 4 down-right, 5 down, 6 down-left, 7 left, 8 up-left); A/Z held = fire + up/down (clutch + shift). */
static bool is_held_key(u16 key)
{
    u8 al = (u8)key, scan = (u8)(key >> 8);
    if (al == 'a' || al == 'A' || al == 'z' || al == 'Z') return true;
    return al == 0 && scan >= 0x47 && scan <= 0x51;
}

/* Keys buffered since the last poll count as held for this tick, so a tap shorter than one 80 ms tick
 * still registers, as a buffered keystroke did in the original. */
enum { TAP_UP = 1, TAP_DOWN = 2, TAP_LEFT = 4, TAP_RIGHT = 8, TAP_A = 16, TAP_Z = 32 };

static u8 tap_bits(u16 key)
{
    u8 al = (u8)key;
    if (al == 'a' || al == 'A') return TAP_A;
    if (al == 'z' || al == 'Z') return TAP_Z;
    switch ((u8)(key >> 8)) {
    case 0x47: return TAP_UP | TAP_LEFT;
    case 0x48: return TAP_UP;
    case 0x49: return TAP_UP | TAP_RIGHT;
    case 0x4B: return TAP_LEFT;
    case 0x4D: return TAP_RIGHT;
    case 0x4F: return TAP_DOWN | TAP_LEFT;
    case 0x50: return TAP_DOWN;
    case 0x51: return TAP_DOWN | TAP_RIGHT;
    default:   return 0;
    }
}

static u16 held_controls(u8 taps)
{
    if (host_xt_key_down(0x1E) || (taps & TAP_A)) return 0x11;
    if (host_xt_key_down(0x2C) || (taps & TAP_Z)) return 0x15;
    bool up    = host_xt_key_down(0x48) || host_xt_key_down(0x47) || host_xt_key_down(0x49) || (taps & TAP_UP);
    bool down  = host_xt_key_down(0x50) || host_xt_key_down(0x4F) || host_xt_key_down(0x51) || (taps & TAP_DOWN);
    bool left  = host_xt_key_down(0x4B) || host_xt_key_down(0x47) || host_xt_key_down(0x4F) || (taps & TAP_LEFT);
    bool right = host_xt_key_down(0x4D) || host_xt_key_down(0x49) || host_xt_key_down(0x51) || (taps & TAP_RIGHT);
    if (up && down) up = down = false;
    if (left && right) left = right = false;
    if (up)   return left ? 8 : right ? 2 : 1;
    if (down) return left ? 6 : right ? 4 : 5;
    if (left) return 7;
    if (right) return 3;
    return 0;
}

static u16 input_poll_drive_bios(void);
static u16 drive_key(u16 dx);

static u16 keyboard_or_gamepad(void)
{
    if (host_held_keys()) {
        /* Drain the buffer; buffered repeats of the held keys are skipped so they cannot displace a
         * real keystroke ("last key wins" applies to the remaining keys). */
        u16 key, last = 0;
        u8 taps = 0;
        bool other = false;
        while (host_kbd_read(&key)) {
            if (is_held_key(key)) taps |= tap_bits(key);
            else { last = key; other = true; }
        }
        if (other) {
            u16 r = drive_key(last);
            if (r != 0) return r;
        }
        u16 held = held_controls(taps);
        if (held) return held;
    }
    return input_poll_drive_bios();
}

/* 0x5C24 input_poll_drive. Consume clicks every tick, even with a key held,
 * so a pause or switch can't be deferred until the player stops accelerating. */
u16 input_poll_drive(void)
{
    u16 word = keyboard_or_gamepad();
    if (!host_mouse_enabled() || word == 0xFFFF) return word;
    u16 mouse = mouse_drive();
    if (!word || mouse == 0xFFFF || mouse == (0xFF00u | 'd')) return mouse;
    gear_polls = fire_polls = 0;
    return word;
}

static u16 input_poll_drive_bios(void)
{
    if (!host_kbd_peek(NULL)) {
        u16 dx = 0;
        u16 j = joy_read_dx(&dx);
        u16 r = DSB((u16)(DS_joy_dir_map + (j & 0x0F)));
        if (j & 0x30) r |= 0x10;
        return r;
    }
    return drive_key(kbd_drain_last());
}

/* 0x5C24 continued: decode the last buffered key (DX) */
static u16 drive_key(u16 dx)
{
    u8 al = (u8)dx;
    if (al == 'p' || al == 'P') goto pause;
    if (al == 'a' || al == 'A') return 0x11;                /* up + fire */
    if (al == 'z' || al == 'Z') return 0x15;                /* down + fire */
    if ((s8)al >= 0x20) {
        if (al >= '0' && al <= '9') return DSB((u16)(DS_digit_dir_map + (al - '0')));
        return (u16)(0xFF00 | al);
    }
    if (al == 0) {                                          /* extended key */
        s16 bx = (s16)((dx >> 8) - 0x46);
        if (bx <= 0 || bx >= 12) return 0;
        return DSB((u16)(DS_ext_scan_dir_map + bx));
    }
    /* PORT: AL >= 0x80 indexes past the CS:5CC5 jump table in the original (crash); ignore the key. */
    if (al >= 0x80) return 0;
    switch (al) {                                           /* CS:5CC5 */
    case 0x0A: {                                            /* Ctrl-J */
        DSB(DS_joy_enabled) = 1;
        if (DSB(DS_joy_calibrated) == 0) {
            DSB(DS_modal_pause) = 1;
            joy_calibrate_screen();                         /* push dx / pop dx around the call */
            DSB(DS_modal_pause) = 0;
        }
        break;
    }
    case 0x0B:                                              /* Ctrl-K */
        DSB(DS_joy_enabled) = 0;
        break;
    case 0x10:                                              /* Ctrl-P */
    pause:
        DSB(DS_modal_pause) = 1;
        getkey_wait_dx(&dx);                                /* clobbers DX like the original */
        DSB(DS_modal_pause) = 0;
        break;
    case 0x11:                                              /* Ctrl-Q: sound off */
        DSB(DS_snd_flags) &= 3;
        break;
    case 0x13:                                              /* Ctrl-S: sound on */
        DSB(DS_snd_flags) |= 4;
        if (DSB(DS_snd_flags) & 2) DSB(DS_snd_playing) |= 2;
        break;
    case 0x1B:                                              /* Esc */
        return 0xFFFF;
    default:
        break;
    }
    return (u16)(0xFF00 | (dx >> 8));                       /* AH = FF, AL = DH */
}

/* 0x95F4 joy_calibrate_screen (reduced) */
static void joy_calibrate_screen(void)
{
    if (input_poll_drive() & 0x10) {                        /* fire held on entry -> cancel (0x97C2) */
        DSB(DS_joy_enabled) = 0;
        return;
    }
    DSB(DS_joy_calibrated) = 1;
    /* PORT: the 3x3 grid screen (screen save, grid, "move the joystick" loop until fire, restore,
     * delay_ticks(100)) is dropped: the emulated joystick needs no calibration. */
}

/* 0x7864 */
u16 getkey_until_deadline(void)
{
    for (;;) {
        u16 k = getkey();
        if (k != 0) return k;
        if (ticks_elapsed(DSW(DS_deadline_start)) >= DSW(DS_deadline_len)) return 0;
        host_pump();
    }
}

/* 0x95B0 */
int menu_key(void)
{
    if (host_mouse_enabled() && !mouse_ui_capture) menu_mode = showing_scores ? MOUSE_SCORES : MOUSE_MENU;
    s16 k = (s16)getkey_until_deadline();
    menu_mode = MOUSE_NO_MENU;
    if (k == 0) return -1;
    if (k == 0x1B) return 1;
    return k;
}

/* Restrict motion to lists. Moving toward a button on a title or a results
 * screen must never dismiss that screen. */
int selection_key(void)
{
    mouse_selecting = true;
    int k = menu_key();
    mouse_selecting = false;
    return k;
}

int scores_key(void)
{
    showing_scores = true;
    int k = menu_key();
    showing_scores = false;
    return k;
}

int replay_key(int *selection)
{
    clicked_row = -1;
    int k = selection_key();
    if (k == 0x0D && clicked_row >= 0) *selection = clicked_row;
    return k;
}

bool confirm_exit(void)
{
    if (host_mouse_enabled()) menu_mode = MOUSE_CONFIRM;
    int answer = toupper_c(getkey_wait());
    menu_mode = MOUSE_NO_MENU;
    return answer == 'Y';
}

/* 0x95D9 (signed char compare, result sign-extended) */
int toupper_c(int c)
{
    s8 ch = (s8)c;
    if (ch >= 'a' && ch <= 'z') ch = (s8)(ch - 0x20);
    return ch;
}

/* Optional high-score keyboard. Clicks become the same keys the DOS editor
 * already accepts so cursor movement, insert and timeout have one implementation. */
enum { OSK_COLS = 7, OSK_ROWS = 5, OSK_CELLS = 32,
       OSK_X0 = 16, OSK_Y0 = 60, OSK_CW = 40, OSK_CH = 24 };

static const char *osk_label(int i)
{
    static const char *labels[OSK_CELLS] = {
        "A","B","C","D","E","F","G",   "H","I","J","K","L","M","N",
        "O","P","Q","R","S","T","U",   "V","W","X","Y","Z","SPC","<",
        ">","DEL","OK","CANCEL"
    };
    return i >= 0 && i < OSK_CELLS ? labels[i] : "";
}

static int osk_hit(s16 ex, s16 ey)
{
    if (ex < OSK_X0 || ey < OSK_Y0) return -1;
    int col = (ex - OSK_X0) / OSK_CW;
    int row = (ey - OSK_Y0) / OSK_CH;
    if (col < 0 || col >= OSK_COLS || row < 0 || row >= OSK_ROWS) return -1;
    if (row == 4 && col == 4) return 31;  /* double-width CANCEL */
    int i = row * OSK_COLS + col;
    return i < OSK_CELLS ? i : -1;
}

static void osk_draw(const char *name, int hover)
{
    gfx_set_text_colours(0x0F, 0);
    draw_text_centered("ENTER YOUR NAME", 8);
    draw_rect_outline(0x50, 0x1C, 0xF0, 0x2C, 0x0F);
    gfx_draw_text(name, 0x58, 0x1E);
    for (int i = 0; i < OSK_CELLS; i++) {
        s16 cx = (s16)(OSK_X0 + (i % OSK_COLS) * OSK_CW);
        s16 cy = (s16)(OSK_Y0 + (i / OSK_COLS) * OSK_CH);
        s16 w = (i == 31 ? 2 : 1) * OSK_CW;
        gfx_fill_rect(cx, cy, w, OSK_CH, i == hover ? 8 : 0);
        draw_rect_outline(cx, cy, (s16)(cx + w - 2), (s16)(cy + OSK_CH - 2), i == hover ? 15 : 7);
        /* The DOS font has no left chevron. Draw both directions as a matching pair. */
        if (i == 27 || i == 28) {
            int dir = i == 27 ? -1 : 1;
            for (int j = -4; j <= 4; j++) {
                int dx = 2 - (j < 0 ? -j : j);
                gfx_fill_rect((s16)(cx + 18 + dir * dx), (s16)(cy + 11 + j), 3, 1, 15);
            }
            continue;
        }
        const char *label = osk_label(i);
        int px = cx + (w - (int)strlen(label) * 8) / 2;
        gfx_draw_text(label, (s16)(px & ~7), (s16)(cy + 8));
    }
}

static int osk_key(const char *buf, s16 pos, s16 cursor, u16 timeout)
{
    int last = -2;
    for (;;) {
        int key = getkey();
        if (key) return key;
        s16 x, y;
        while (host_mouse_click(&x, &y)) {
            int cell = osk_hit(x, y);
            if (cell < 0) continue;
            if (cell < 26) return 'A' + cell;
            static const int keys[] = { ' ', 0x4B00, 0x4D00, 0x08, 0x0D, -2 };
            return keys[cell - 26];
        }
        int hover = host_mouse_pos(&x, &y) ? osk_hit(x, y) : -1;
        if (hover != last) {
            if (last != -2) set_deadline(timeout);
            last = hover;
            osk_draw(buf, hover);
            draw_glyph((s16)(0x58 + 8 * pos), 0x1E, cursor);
        }
        if (ticks_elapsed(DSW(DS_deadline_start)) >= DSW(DS_deadline_len)) return -1;
        host_pump();
    }
}

/* 0x92A8 text_input_line — high-score name editor */
int text_input_line(char *buf, int maxlen, s16 x, s16 y, u16 timeout)
{
    mouse_ui_capture = host_mouse_enabled();
    if (mouse_ui_capture) {
        x = 0x58; y = 0x1E;
        gfx_clear_screen(0);
    }
    s16 len = (s16)maxlen;
    s16 i;
    for (i = 0; i < len; i++) buf[i] = ' ';
    buf[len] = 0;
    gfx_draw_text(buf, x, y);

    s16 pos = 0;
    s16 cur_h = 2;                              /* cursor glyph index: 2 overwrite, 8 insert */
    s16 insert = 0;
    draw_glyph(x, y, 2);
    set_deadline(timeout);

    for (;;) {
        int key = mouse_ui_capture ? osk_key(buf, pos, cur_h, timeout) : menu_key();
        if (key == -2 || key == -1) {           /* CANCEL or timeout */
            buf[0] = 0;
            break;
        }
        if (key == 0x0D) break;                 /* Enter */
        set_deadline(timeout);                  /* idle timeout restarts after every other key */

        if (key == 0x4D00) {                    /* Right */
            draw_glyph((s16)(x + (pos << 3)), y, cur_h);
            if (len - 1 > pos) pos++;
        } else if (key == 0x4B00) {             /* Left */
            draw_glyph((s16)(x + (pos << 3)), y, cur_h);
            if (pos != 0) pos--;
        } else if (key == 0x5200) {             /* Ins */
            draw_glyph((s16)(x + (pos << 3)), y, cur_h);
            if (insert == 0) { insert = 1; cur_h = 8; }
            else             { insert = 0; cur_h = 2; }
        } else if (key == 0x5300) {             /* Del */
            for (i = pos; len - 1 > i; i++) buf[i] = buf[i + 1];
            buf[len - 1] = ' ';
            gfx_draw_text(buf, x, y);
        } else if (key == 0x08) {               /* Backspace */
            if (pos == 0) continue;             /* no redraw */
            pos--;
            buf[pos] = ' ';
            gfx_draw_text(buf, x, y);
        } else if (key >= 0x20 && key <= 0x7A) {
            if (insert) {
                /* Faithful quirk: the loop stops at i > pos, so buf[pos+1] keeps its old value and the
                 * old buf[pos] is overwritten instead of shifted. */
                for (i = (s16)(len - 2); i > pos; i--) buf[i + 1] = buf[i];
            }
            buf[pos] = (char)key;
            if (len - 1 > pos) pos++;
            gfx_draw_text(buf, x, y);
        } else {
            continue;                           /* other keys (incl. Esc = 1): no redraw */
        }
        draw_glyph((s16)(x + (pos << 3)), y, cur_h);
    }
    draw_glyph((s16)(x + (pos << 3)), y, cur_h);  /* remove the cursor */
    if (mouse_ui_capture) {
        mouse_ui_capture = false;
        input_reset_mouse();
    }
    /* TODO(verify): the original returns whatever AX draw_glyph left; the only caller (0x1482) ignores it. */
    return 0;
}

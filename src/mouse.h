#pragma once
#include "types.h"

/* Accumulate small movements until the pointer travels one menu step. A change
 * of direction or a quarter-second pause starts a new gesture. */
typedef struct { int offset; u64 last_ns; } MouseScroll;

static inline int mouse_scroll_step(MouseScroll *scroll, int dy, u64 now)
{
    if (!dy) return 0;
    if (now - scroll->last_ns > 250000000u || (dy < 0) != (scroll->offset < 0)) scroll->offset = 0;
    scroll->last_ns = now;
    scroll->offset += dy;
    if (scroll->offset > -30 && scroll->offset < 30) return 0;
    scroll->offset = 0;
    return dy > 0 ? 1 : -1;
}

/* Shared by the DOS and Amiga menus. Hit boxes use the 320x200 game grid. */
enum { MENU_CELL_NONE, MENU_CELL_SOUND, MENU_CELL_BACK };

static inline int menu_cell_at(s16 x, s16 y)
{
    if (y < 176 || y >= 192) return MENU_CELL_NONE;
    if (x >= 290 && x < 312) return MENU_CELL_SOUND;
    if (x >= 232 && x < 284) return MENU_CELL_BACK;
    return MENU_CELL_NONE;
}

/* The DOS quit prompt requires a literal Y. Clicks outside the two buttons
 * have no effect. */
static inline int mouse_exit_key(s16 x, s16 y)
{
    if (y < 118 || y >= 138) return 0;
    if (x >= 104 && x < 152) return 'Y';
    if (x >= 168 && x < 216) return 'N';
    return 0;
}

void mouse_draw_menu(u32 *px, int scale_x, int scale_y, bool back);

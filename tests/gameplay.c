/* Run the game's own option parser, station lookup and score writer without
 * loading a disk, creating a window or touching a player's score files. */
#ifdef NDEBUG
#error "The gameplay tests require active assertions"
#endif
#include <assert.h>
#include <stdio.h>
#include <string.h>

#include "amiga/abridge.h"
#include "amiga_opts.h"
#include "game/flow.h"
#include "host.h"
#include "mouse.h"

u8 mem[MEM_SIZE];

static const char *disk_cars[] = {"cars/Comet", "cars/ExampleLong"};
int amiga_car_count(void) { return 2; }
const char *amiga_car_file(int idx) { return disk_cars[idx]; }

static const char *expected_file;
static bool writable;
static int saves;

bool host_save_game_file(const char *name, const void *data, size_t size)
{
    const char *bytes = data;
    assert(strcmp(name, expected_file) == 0);
    assert(size > 40 && size <= 8 * 64);
    assert(memcmp(bytes, "Player", 6) == 0);
    assert(memcmp(bytes + 20, "Comet", 5) == 0);
    int lines = 0;
    for (size_t i = 0; i < size; i++) {
        if (bytes[i] == '\n') {
            assert(i && bytes[i - 1] == '\r');
            lines++;
        }
    }
    assert(lines == 16);  /* Eight entries, each with its own checksum. */
    saves++;
    return writable;
}

static void check_options(void)
{
    assert(!amiga_any() && !amiga_rules());
    assert(amiga_parse("menu,sky,wide-roads"));
    assert(amiga.menu && amiga.sky && amiga.wide_roads && !amiga.music);
    assert(amiga_rules());
    assert(amiga_parse("all"));
    assert(amiga.intro && amiga.menu && amiga.dashboards && amiga.music &&
           amiga.projection && amiga.sky && amiga.cliffs && amiga.traffic &&
           amiga.cops && amiga.wide_roads && amiga.signs);
    assert(!amiga_parse("menu,unknown"));
    assert(!amiga_parse("menu,"));
    assert(!amiga_parse(",sky"));
    assert(!amiga_parse("sky,,music"));
}

static void check_stations_and_scores(void)
{
    const char *cars[] = {"exampl", "COMET", "local"};
    DSS(DS_g_numCars) = 3;
    for (int i = 0; i < 3; i++) {
        DSW(DS_g_carNames + 2 * i) = (u16)(0x8000 + 32 * i);
        strcpy(flow_car_name(i), cars[i]);
    }

    char names[8 * 20] = "Player", models[8 * 20] = "Comet";
    s32 scores[8] = {1234};
    for (int rules = 0; rules < 2; rules++) {
        assert(amiga_parse_rules(rules ? "amiga" : "dos"));
        assert(!amiga_parse_rules("other"));
        expected_file = rules ? "SCORES.AMG" : "SCORES";
        for (int menu = 0; menu < 2; menu++) {
            amiga.menu = menu;
            assert(amiga_rules() == rules);
            /* Reversed disk order, abbreviated name, case, no match and bad indices. */
            const int match[] = {1, 0, -1};
            for (int car = -1; car <= 3; car++) {
                DSS(DS_g_selectedCar) = car;
                int expected = menu && car >= 0 && car < 3 ? match[car] : -1;
                assert(flow_amiga_station_car() == expected);
            }
            writable = true;
            assert(scores_save(names, scores, models));
            writable = false;
            assert(!scores_save(names, scores, models));
        }
    }
    assert(saves == 8);
}

static void check_mouse(void)
{
    MouseScroll scroll = {0};
    assert(mouse_scroll_step(&scroll, 29, 1) == 0);
    assert(mouse_scroll_step(&scroll, 1, 2) == 1);
    assert(mouse_scroll_step(&scroll, 20, 3) == 0);
    assert(mouse_scroll_step(&scroll, -29, 4) == 0);
    assert(mouse_scroll_step(&scroll, -1, 5) == -1);
    assert(mouse_scroll_step(&scroll, 29, 6) == 0);
    assert(mouse_scroll_step(&scroll, 1, 250000007) == 0);
    assert(menu_cell_at(290, 176) == MENU_CELL_SOUND);
    assert(menu_cell_at(283, 191) == MENU_CELL_BACK);
    assert(menu_cell_at(284, 191) == MENU_CELL_NONE);
    assert(menu_cell_at(290, 192) == MENU_CELL_NONE);
    assert(mouse_exit_key(104, 118) == 'Y');
    assert(mouse_exit_key(152, 118) == 0);
    assert(mouse_exit_key(215, 137) == 'N');
    assert(mouse_exit_key(215, 138) == 0);
}

int main(void)
{
    check_options();
    check_stations_and_scores();
    check_mouse();
    puts("Passed options, station routing, score saves and mouse gestures");
    return 0;
}

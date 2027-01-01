/* Test Drive Enhanced — entry point.
 *
 * usage: testdrive-enhanced [--game-dir DIR] [--scale N] [--fullscreen] [--res-scale N] [--frame-rate FPS]
 *                           [--crt off|low-clean|low-dirty|high-clean|high-dirty]
 *                           [--sprite-detail max|auto] [--bios-keys] [--mouse] [--keys NAME=CODE,...]
 *                           [--amiga LIST] [--amiga-disk PATH] [--check]
 *                           [--rules dos|amiga]
 *   --res-scale  output resolution as a multiple of 320x200 (default 4, 1..8)
 *   --crt        Retro Crisis DOS display preset (default off)
 *   --frame-rate drawing rate while driving (default 60; 0 = as fast as possible)
 *   --sprite-detail max (default): the most detailed sprite of every car and object at every distance;
 *                auto: the sprite scale chosen by distance
 *   --mouse     enable left-button controls and the on-screen keyboard (off by default)
 *   --bios-keys driving keys act only through key repeat, exactly like the original (default: held keys)
 *   --keys      key bindings while driving, "name=code,..." for the actions not on their default keys (the
 *               launcher's Game settings > Key bindings; keybind.c)
 *   --amiga     Amiga features, "all" or a list (amiga_opts.h)
 *   --rules     choose scoring, qualification and score table together (default follows --amiga)
 *   --amiga-disk the Amiga disk image (.adf), a folder holding it, or a folder with its files (default
 *               "Game Amiga"); needed by --amiga or --rules amiga
 *   --game-dir  folder with the original game files (default: "Game" next to the working directory)
 *   --scale     initial window scale (default 3)
 *   --fullscreen start in full screen (Alt+Enter switches)
 *   --check     load and verify TDEGA.EXE, print a summary and exit (no window)
 */
/* On Windows SDL converts the native wide command line to UTF-8. */
#ifndef _WIN32
#define SDL_MAIN_HANDLED
#endif
#include <SDL3/SDL.h>
#include <SDL3/SDL_main.h>
#include <limits.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "amiga_opts.h"
#include "crt.h"
#include "host.h"
#include "keybind.h"
#include "mem.h"
#include "enhanced/enhanced.h"
#include "platform/gfx.h"

int game_main(void);   /* game/flow.c: port of main() at image 0x0010 */

static int usage(const char *prog)
{
    fprintf(stderr,
            "usage: %s [--game-dir DIR] [--scale N] [--fullscreen] [--res-scale N] [--frame-rate FPS]\n"
            "          [--crt off|low-clean|low-dirty|high-clean|high-dirty]\n"
            "          [--sprite-detail max|auto] [--bios-keys] [--mouse] [--keys NAME=CODE,...]\n"
            "          [--amiga all|intro,menu,dashboards,music,projection,sky,cliffs,traffic,cops,wide-roads,signs]\n"
            "          [--amiga-disk PATH] [--rules dos|amiga] [--check]\n", prog);
    return 2;
}

static bool read_number(const char *text, int min_value, int max_value, int *out)
{
    if (*text < '0' || *text > '9') return false;
    char *end;
    long n = strtol(text, &end, 10);
    if (*end || n < min_value || n > max_value) return false;
    *out = (int)n;
    return true;
}

int main(int argc, char **argv)
{
    const char *dir = "Game";
    int scale = 3, res_scale = 4;
    enum CrtMode crt_mode = CRT_OFF;
    bool check = false, rate_set = false, fullscreen = false;
    kb_init(KB_DOS);
    for (int i = 1; i < argc; i++) {
        const char *a = argv[i], *v = i + 1 < argc ? argv[i + 1] : NULL;
        /* Missing paths must not consume another option, particularly --check. */
        if (v && (!*v || !strncmp(v, "--", 2))) v = NULL;
        if (!strcmp(a, "--game-dir") && v) { dir = v; i++; }
        else if (!strcmp(a, "--scale") && v) {
            if (!read_number(v, 1, INT_MAX / 320, &scale)) return usage(argv[0]);
            i++;
        }
        else if (!strcmp(a, "--res-scale") && v) {
            if (!read_number(v, 1, 8, &res_scale)) return usage(argv[0]);
            i++;
        }
        else if (!strcmp(a, "--crt") && v) {
            if (!strcmp(v, "off")) crt_mode = CRT_OFF;
            else if (!strcmp(v, "low-clean")) crt_mode = CRT_LOW_CLEAN;
            else if (!strcmp(v, "low-dirty")) crt_mode = CRT_LOW_DIRTY;
            else if (!strcmp(v, "high-clean")) crt_mode = CRT_HIGH_CLEAN;
            else if (!strcmp(v, "high-dirty")) crt_mode = CRT_HIGH_DIRTY;
            else return usage(argv[0]);
            i++;
        }
        else if (!strcmp(a, "--fullscreen")) fullscreen = true;
        else if (!strcmp(a, "--mouse")) host_enable_mouse();
        else if (!strcmp(a, "--check")) check = true;
        else if (!strcmp(a, "--bios-keys")) host_set_held_keys(false);
        else if (!strcmp(a, "--frame-rate") && v) {
            int fps;
            if (!read_number(v, 0, SDL_NS_PER_SECOND, &fps)) return usage(argv[0]);
            host_set_frame_rate(fps);
            rate_set = true;
            i++;
        }
        else if (!strcmp(a, "--sprite-detail") && v && !strcmp(v, "max")) { enh_sprite_detail_max = true; i++; }
        else if (!strcmp(a, "--sprite-detail") && v && !strcmp(v, "auto")) { enh_sprite_detail_max = false; i++; }
        else if (!strcmp(a, "--keys") && v) {
            if (!kb_parse(v)) { fprintf(stderr, "bad --keys list: %s\n", v); return usage(argv[0]); }
            i++;
        }
        else if (!strcmp(a, "--amiga") && v) {
            if (!amiga_parse(v)) { fprintf(stderr, "bad --amiga list: %s\n", v); return usage(argv[0]); }
            i++;
        }
        else if (!strcmp(a, "--amiga-disk") && v) { amiga_disk = v; i++; }
        else if (!strcmp(a, "--rules") && v) {
            if (!amiga_parse_rules(v)) return usage(argv[0]);
            i++;
        }
        else return usage(argv[0]);
    }

    char *exe_path = NULL;
    if (SDL_asprintf(&exe_path, "%s/TDEGA.EXE", dir) < 0) {
        fprintf(stderr, "Cannot build the game path\n");
        return 1;
    }
    char err[256];
    bool loaded = mem_load_exe(exe_path, err, sizeof err);
    SDL_free(exe_path);
    if (!loaded) {
        fprintf(stderr, "%s\n", err);
        /* --check promises no window, and a modal box would wait for a click
           that a script cannot give. stderr already carries the reason. */
        if (!check) SDL_ShowSimpleMessageBox(SDL_MESSAGEBOX_ERROR, "Test Drive", err, NULL);
        return 1;
    }
    if (check) {
        printf("TDEGA.EXE ok: image %u bytes at %04X:0000, DGROUP %04X\n", mem_image_size, LOAD_SEG, DGROUP);
        return 0;
    }

    crt_set_mode(crt_mode);
    if (!host_init(dir, scale)) return 1;
    if (fullscreen) host_set_fullscreen(true);
    gfx_set_output_scale(res_scale);
    enh_init();
    if (!rate_set) host_set_frame_rate(60);
    int rc = game_main();
    host_shutdown();
    return rc;
}

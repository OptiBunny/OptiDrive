/* game_flow: high-score table (SCORES) — port/spec/game_flow.md §4, FORMATS.md "SCORES". */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "flow.h"
#include "../host.h"
#include "../amiga_opts.h"
#include "../platform/gfx.h"
#include "../platform/input.h"
#include "../platform/res.h"
#include "../platform/timer.h"

/* Earlier versions always scored by DOS rules. Keep their table in place. */
static const char *score_file(void)
{
    return amiga_rules() ? "SCORES.AMG" : "SCORES";
}

/* 0x12DB high_scores — game_flow.md §4 (verified) */
int high_scores(s32 new_score)
{
    /* original: char names[160], cars[160]; long scores[8] (uninitialised stack). One spare row here. */
    char names[9 * 20], cars[9 * 20];
    s32 scores[9];
    memset(names, 0, sizeof names);
    memset(cars, 0, sizeof cars);
    memset(scores, 0, sizeof scores);

    const char *notice = NULL;
    if (!scores_load(names, scores, cars)) {
        notice = "TABLE UNAVAILABLE";
    } else if (new_score > 0 && new_score > scores[7] &&
               scores_enter_name(new_score, DSS(DS_g_selectedCar), names, scores, cars)) {
        if (!scores_save(names, scores, cars)) notice = "SCORE NOT SAVED";
    }
    int r = scores_show(names, scores, cars, notice);
    if (r == -1) r = credits_show();
    return r;
}

static bool score_number(const char *text, int base, s32 *value)
{
    char *end;
    long long n = strtoll(text, &end, base);
    if (end == text || n < INT32_MIN || n > INT32_MAX) return false;
    if (end[strspn(end, " \t\r\n")] != 0) return false;
    *value = (s32)n;
    return true;
}

/* Read exactly one physical line, including the LF used by the checksum.
 * A malformed line still occupies its place. Never parse its tail as a new record. */
static bool score_line(FlowText *f, char *line, size_t capacity)
{
    if (f->pos >= f->len) return false;
    const unsigned char *start = f->data + f->pos;
    size_t remaining = f->len - f->pos;
    const unsigned char *lf = memchr(start, '\n', remaining);
    size_t size = lf ? (size_t)(lf - start) + 1 : remaining;
    f->pos += size;
    if (size >= capacity || memchr(start, 0, size)) size = 0;
    memcpy(line, start, size);
    line[size] = 0;
    return true;
}

/* 0x1369 scores_load — game_flow.md §4 (verified against disassembly 0x1369-0x1481) */
bool scores_load(char *names, s32 *scores, char *cars)
{
    char line1[80], line2[80];
    int n = 0;
    FlowText f;
    bool can_save = true;

    if (!flow_text_open(&f, score_file())) {
        /* A first run starts with an empty table. Never replace a file we failed to read. */
        char *path = host_game_path(score_file(), false);
        if (path) {
            host_free(path);
            can_save = false;
            fprintf(stderr, "Cannot read %s. High scores will not be saved.\n", score_file());
        }
    } else {
        if (f.text_after_eof) can_save = false;
        size_t next_slot = 0;
        bool missing_checksum = false;
        while (n < 8 && score_line(&f, line1, sizeof line1)) {
            size_t len = strlen(line1);
            size_t checksum_pos = f.pos;
            if (!score_line(&f, line2, sizeof line2)) break;
            s32 crc, score;
            if (len <= 40 || line1[len - 1] != '\n') {
                /* A short row with its checksum uses a slot. A stray fragment
                 * before a full row belongs to the preceding split checksum. */
                if (strlen(line2) > 40) f.pos = checksum_pos;
                else if (score_number(line2, 16, &crc)) next_slot++;
                missing_checksum = false;
                continue;
            }
            size_t slot = next_slot++;
            if (strlen(line2) > 40 && score_number(line2 + 40, 10, &score)) {
                /* Another apparent score row. Three in a row could also be
                 * a damaged checksum that looks like data. Keep the file intact. */
                if (missing_checksum) {
                    can_save = false;
                    break;
                }
                missing_checksum = true;
                f.pos = checksum_pos;
                continue;
            }
            missing_checksum = false;
            if (strlen(line2) > 40 || !score_number(line2, 16, &crc) ||
                !score_number(line1 + 40, 10, &score)) continue;
            /* DOS counts accepted rows. After a damaged record, intact later rows
             * can still carry the seed of their original slot in the saved table. */
            if (crc != crc8_b8((const u8 *)line1, (int)len, (u8)n) &&
                (slot == (size_t)n || slot >= 8 ||
                 crc != crc8_b8((const u8 *)line1, (int)len, (u8)slot))) {
                /* If another slot validates this record, alignment is uncertain.
                 * Do not discard a potentially intact score on the next save. */
                for (u8 seed = 0; seed < 8; seed++)
                    if (crc == crc8_b8((const u8 *)line1, (int)len, seed)) can_save = false;
                continue;
            }
            memcpy(names + n * 20, line1, 20);
            memcpy(cars + n * 20, line1 + 20, 20);
            scores[n++] = score;
        }
        flow_text_close(&f);
    }
    for (; n < 8; n++) {
        names[n * 20] = ' '; names[n * 20 + 1] = 0;
        cars[n * 20]  = ' '; cars[n * 20 + 1]  = 0;
        scores[n] = 0;
    }
    return can_save;
}

/* Imported tables can name a car without a logo in this installation.
 * The DOS archives use lowercase stems. Leave the saved field unchanged. */
static bool score_logo(FarPtr archive, const char *car, FarPtr *logo)
{
    char key[4] = { ' ', ' ', ' ', ' ' };
    if (!*car || *car == ' ') return false;
    for (int i = 0; i < 4 && car[i]; i++) {
        char c = car[i];
        key[i] = c >= 'A' && c <= 'Z' ? (char)(c + 'a' - 'A') : c;
    }
    return res_find_optional(archive, key, logo);
}

/* 0x1482 scores_enter_name — game_flow.md §4 (verified against disassembly 0x1482-0x162D) */
bool scores_enter_name(s32 score, int car, char *names, s32 *scores, char *cars)
{
    char name[20];
    memset(name, 0, sizeof name);
    gfx_clear_screen(0);
    flow_song_play(DS_g_songHiScore);                     /* AMIGA: or the Amiga song */
    gfx_select_target(gfx_screen_desc());
    FarPtr ll = load_archive(DSTR(0x2EA), 2000);          /* "llogo.pes" */
    FarPtr logo;
    if (score_logo(ll, flow_car_name(car), &logo)) blit_copy_own(logo);
    gfx_set_text_colours(3, 0);
    draw_text_centered(DSTR(0x2F4), 0x96);                /* "You have qualified as one" */
    draw_text_centered(DSTR(0x30E), 0xA0);                /* "of Test Drive's best drivers." */
    gfx_draw_text(DSTR(0x32C), 0x14, 0xB4);               /* "Enter your name:" */
    draw_rect_outline(0xAC, 0xAF, 0x13C, 0xBE, 0xFF);     /* colour 0xFFFF */
    text_input_line(name, 15, 0xB8, 0xB4, 3000);
    /* The editor starts with fifteen spaces. Blank input must not evict a driver. */
    const bool submitted = name[strspn(name, " ")] != 0;
    if (submitted) {
        int i, j;
        for (i = 0; i < 8; i++)
            if (scores[i] < score) break;                 /* hi signed, lo unsigned = signed long < */
        for (j = 6; j >= i; j--) {
            strncpy(names + (j + 1) * 20, names + j * 20, 20);
            strncpy(cars + (j + 1) * 20, cars + j * 20, 20);
            scores[j + 1] = scores[j];
        }
        strncpy(names + i * 20, name, 20);
        strncpy(cars + i * 20, flow_car_name(car), 20);
        scores[i] = score;
    }
    flow_song_stop();
    return submitted;
}

/* 0x162E scores_save — game_flow.md §4 (verified) */
bool scores_save(char *names, s32 *scores, char *cars)
{
    /* Two fixed fields, a signed 32-bit score, the checksum and two CRLFs fit in 64 bytes. */
    char data[8 * 64];
    size_t used = 0;
    for (int i = 0; i < 8; i++) {
        char *line = data + used;
        int len = snprintf(line, sizeof data - used, "%-20.20s%-20.20s%ld\n",
                           names + i * 20, cars + i * 20, (long)scores[i]);
        if (len <= 0 || (size_t)len >= sizeof data - used) return false;
        u8 c = crc8_b8((const u8 *)line, len, (u8)i);     /* CRC over the line with '\n' only */
        used += (size_t)len - 1;
        len = snprintf(data + used, sizeof data - used, "\r\n%x\r\n", (unsigned)c);
        if (len <= 0 || (size_t)len >= sizeof data - used) return false;
        used += (size_t)len;
    }
    return host_save_game_file(score_file(), data, used);
}

/* 0x16D7 scores_show — game_flow.md §4 (verified against disassembly 0x16D7-0x186D) */
int scores_show(char *names, s32 *scores, char *cars, const char *notice)
{
    char buf[80];
    gfx_clear_screen(0);
    gfx_set_text_colours(0x0C, 0);
    snprintf(buf, sizeof buf, "%.18s - %s", notice ? notice : DSTR(0x378), amiga_rules() ? "AMIGA" : "DOS");
    draw_text_centered(buf, 0);
    gfx_set_text_colours(0x0F, 0);
    FarPtr sl = load_archive(DSTR(0x38A), 2000);          /* "slogo.pes" */
    int i;
    for (i = 0; i < 4; i++) {
        FarPtr logo;
        if (score_logo(sl, cars + i * 20, &logo))
            blit_copy_hot(logo, 0x22, (s16)(i * 0x23 + 0x14));
        snprintf(buf, sizeof buf, "%7ld  %-20.20s", (long)scores[i], names + i * 20);
        gfx_draw_text(buf, 0x5A, (s16)(i * 0x23 + 0x0F));
    }
    for (; i < 8; i++) {
        snprintf(buf, sizeof buf, "%7ld  %-20.20s", (long)scores[i], names + i * 20);
        gfx_draw_text(buf, 0x5A, (s16)(i * 10 + 0x69));
    }
    if (DSW(DS_demo_mode) != 0) {
        draw_text_centered(DSTR(0x3B2), 0xBE);            /* CTRL - (J)OYSTICK OR CTRL - (K)EYBOARD */
    } else if ((s32)DSL(DS_g_totalScore) > 0) {
        snprintf(buf, sizeof buf, "Your Score : %ld", (long)(s32)DSL(DS_g_totalScore));
        draw_text_centered(buf, 0xBE);
    }
    kbd_flush();
    set_deadline(2000);
    return scores_key();
}

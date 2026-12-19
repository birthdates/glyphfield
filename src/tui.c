#ifndef _POSIX_C_SOURCE
#define _POSIX_C_SOURCE 200809L
#endif
#include "tui.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <math.h>
#include <time.h>

#ifndef _WIN32
#include <unistd.h>
#include <termios.h>
#include <sys/select.h>
#include <sys/ioctl.h>
#endif

static const char *SPARK_BARS[8] = {" ", ".", ":", "-", "=", "+", "#", "@"};

void gf_app_init(gf_app_t *app, const char *specimen, gf_font_style_t style, const char *ttf_path) {
    memset(app, 0, sizeof(*app));
    gf_font_init(&app->font, style);
    gf_world_init(&app->world, &app->font, (specimen && specimen[0]) ? specimen : "AVATAR Type");
    gf_undo_init(&app->undo);
    app->theme_id = GF_THEME_OBSIDIAN;
    app->tab = GF_TAB_PLAYGROUND;
    app->inspect_char = 'A';
    app->kern_cursor = 0;
    app->show_help = false;
    app->running = true;

    if (ttf_path && ttf_path[0]) {
        if (gf_sfnt_inspect_file(ttf_path, &app->sfnt)) {
            snprintf(app->status_msg, sizeof(app->status_msg),
                     "Loaded SFNT: %s (%u tables)", ttf_path, app->sfnt.num_tables);
        } else {
            snprintf(app->status_msg, sizeof(app->status_msg),
                     "SFNT error: %s", app->sfnt.error);
        }
    } else {
        snprintf(app->status_msg, sizeof(app->status_msg),
                 "Ready. Press '?' for shortcuts, Space for physics wave.");
    }
}

static void render_sparkline(const gf_world_t *w, char *buf, size_t cap) {
    float max_e = 0.5f;
    for (size_t i = 0; i < GF_ENERGY_HISTORY; i++) {
        if (w->energy_history[i] > max_e) max_e = w->energy_history[i];
    }
    size_t pos = 0;
    for (size_t i = 0; i < 24 && pos + 2 < cap; i++) {
        size_t idx = (w->energy_idx + GF_ENERGY_HISTORY - 24 + i) % GF_ENERGY_HISTORY;
        float v = w->energy_history[idx] / max_e;
        int lvl = (int)(v * 7.0f);
        if (lvl < 0) lvl = 0;
        if (lvl > 7) lvl = 7;
        buf[pos++] = SPARK_BARS[lvl][0];
    }
    buf[pos] = '\0';
}

static void draw_header(const gf_app_t *app, const gf_theme_t *th) {
    const char *tabs[GF_TAB_COUNT] = {"1:Playground", "2:Inspector", "3:Kerning", "4:Font/Bench"};
    printf("%s\033[1m GLYPHFIELD \033[0m%s v%s  | ", th->accent, th->muted, GLYPHFIELD_VERSION);
    for (int i = 0; i < GF_TAB_COUNT; i++) {
        if ((int)app->tab == i) {
            printf("%s\033[1m[%s]\033[0m ", th->selected_fg, tabs[i]);
        } else {
            printf("%s %s  ", th->muted, tabs[i]);
        }
    }
    printf("%s| %s %s\033[0m\n", th->border, th->accent2, gf_theme_get(app->theme_id)->name);
    printf("%s========================================================================================\033[0m\n", th->border);
}

static void draw_playground(const gf_app_t *app, const gf_theme_t *th) {
    enum { CW = 86, CH = 16 };
    char canvas[CH][CW + 1];
    unsigned char owner[CH][CW];
    memset(owner, 0, sizeof(owner));
    for (int r = 0; r < CH; r++) {
        memset(canvas[r], ' ', CW);
        canvas[r][CW] = '\0';
    }

    int base_row = 11;
    for (int c = 0; c < CW; c++) {
        canvas[base_row][c] = '-';
    }

    for (size_t i = 0; i < app->world.count; i++) {
        const gf_body_t *b = &app->world.bodies[i];
        const gf_glyph_t *g = gf_font_get_glyph(&app->font, b->ch);
        int gx = (int)roundf(b->x);
        int gy = (int)roundf(b->y) + (base_row - 7);
        for (int ry = 0; ry < GF_GLYPH_H; ry++) {
            int py = gy + ry;
            if (py < 0 || py >= CH) continue;
            uint8_t row = g->bitmap[ry];
            for (int rx = 0; rx < GF_GLYPH_W; rx++) {
                if (row & (uint8_t)(1U << (7 - rx))) {
                    int px = gx + rx;
                    if (px >= 0 && px < CW) {
                        canvas[py][px] = '#';
                        owner[py][px] = (i == (size_t)app->world.selected_idx) ? 2 : 1;
                    }
                }
            }
        }
    }

    for (int r = 0; r < CH; r++) {
        printf("%s|", th->border);
        for (int c = 0; c < CW; c++) {
            if (owner[r][c] == 2) {
                printf("%s\033[1m%c\033[0m", th->selected_fg, canvas[r][c]);
            } else if (owner[r][c] == 1) {
                printf("%s%c", th->glyph_fg, canvas[r][c]);
            } else if (r == base_row) {
                printf("%s%c", th->baseline_fg, canvas[r][c]);
            } else {
                putchar(' ');
            }
        }
        printf("%s|\033[0m\n", th->border);
    }

    char spark[32];
    render_sparkline(&app->world, spark, sizeof(spark));
    int sel = app->world.selected_idx;
    char cur_ch = (sel >= 0 && (size_t)sel < app->world.count) ? app->world.bodies[sel].ch : '?';
    float kern = 0.0f;
    float gap = 0.0f;
    if (sel > 0 && (size_t)sel < app->world.count) {
        kern = gf_font_get_kern(&app->font, app->world.bodies[sel - 1].ch, cur_ch);
        gap = gf_font_optical_gap(&app->font, app->world.bodies[sel - 1].ch, cur_ch);
    }

    printf("%sFont:%s %-16s %sGravity:%s %-3s %sOptical:%s %-3s %sEnergy:%s [%s] %.2f\033[0m\n",
           th->muted, th->fg, app->font.name,
           th->muted, app->world.params.gravity_on ? th->accent2 : th->muted, app->world.params.gravity_on ? "ON" : "OFF",
           th->muted, app->world.params.optical_on ? th->accent2 : th->muted, app->world.params.optical_on ? "ON" : "OFF",
           th->muted, th->accent, spark, app->world.total_energy);
    printf("%sSelected:%s '%c' (#%d)  %sMass:%s %.2f  %sPair Kern:%s %+.2f  %sOptical Gap:%s %.2f  %sTicks:%s %llu\033[0m\n",
           th->muted, th->selected_fg, cur_ch, sel,
           th->muted, th->fg, (sel >= 0 && (size_t)sel < app->world.count) ? app->world.bodies[sel].mass : 0.0f,
           th->muted, th->fg, kern,
           th->muted, th->fg, gap,
           th->muted, th->fg, (unsigned long long)app->world.ticks);
}

static void draw_inspector(const gf_app_t *app, const gf_theme_t *th) {
    const gf_glyph_t *g = gf_font_get_glyph(&app->font, app->inspect_char);
    int com_cx = (int)roundf(g->com_x);
    int com_cy = (int)roundf(g->com_y);

    printf("%s  GLYPH INSPECTOR: '%c' (U+%04X) — %s\033[0m\n\n",
           th->accent, g->codepoint, (unsigned char)g->codepoint, app->font.name);

    for (int y = 0; y < GF_GLYPH_H; y++) {
        printf("    %s%2d |%s", th->muted, y, th->glyph_fg);
        uint8_t row = g->bitmap[y];
        for (int x = 0; x < GF_GLYPH_W; x++) {
            bool ink = (row & (uint8_t)(1U << (7 - x))) != 0;
            if (x == com_cx && y == com_cy) {
                printf("%s++%s", th->selected_fg, th->glyph_fg);
            } else if (ink) {
                printf("##");
            } else {
                printf("%s..%s", th->border, th->glyph_fg);
            }
        }
        printf("%s| L:%.0f R:%.0f", th->muted, g->left_profile[y], g->right_profile[y]);
        if (y == 1) printf("   %sAdvance Width:%s %.2f", th->muted, th->fg, g->advance_width);
        if (y == 2) printf("   %sLSB / RSB:    %s %.1f / %.1f", th->muted, th->fg, g->lsb, g->rsb);
        if (y == 3) printf("   %sInk Area:     %s %.0f px", th->muted, th->fg, g->ink_area);
        if (y == 4) printf("   %sPhysics Mass: %s %.2f", th->muted, th->fg, g->mass);
        if (y == 5) printf("   %sCenter Mass:  %s (%.2f, %.2f)", th->muted, th->fg, g->com_x, g->com_y);
        if (y == 7) printf("   %sBaseline Row: %s %.0f", th->muted, th->baseline_fg, app->font.baseline_row);
        printf("\033[0m\n");
    }
    printf("\n  %sUse Left/Right arrows or type any character to inspect. '+' = center of mass.\033[0m\n", th->muted);
}

static void draw_kerning(const gf_app_t *app, const gf_theme_t *th) {
    printf("%s  KERNING MATRIX (%zu pairs) — Use Up/Down to select, '['/']' to tune, 'k' auto-solve\033[0m\n\n",
           th->accent, app->font.kern_count);
    int start = app->kern_cursor - 5;
    if (start < 0) start = 0;
    for (int i = 0; i < 14 && (size_t)(start + i) < app->font.kern_count; i++) {
        size_t idx = (size_t)(start + i);
        const gf_kern_pair_t *p = &app->font.kerning[idx];
        float gap = gf_font_optical_gap(&app->font, p->left, p->right);
        bool sel = ((int)idx == app->kern_cursor);
        printf("  %s%s %c%c   kern: %+6.2f   optical_gap: %5.2f  [",
               sel ? th->selected_fg : th->fg,
               sel ? ">" : " ",
               p->left, p->right, p->value, gap);
        int bar = (int)roundf((p->value + 2.0f) * 6.0f);
        if (bar < 0) bar = 0;
        if (bar > 24) bar = 24;
        for (int b = 0; b < 24; b++) {
            putchar(b < bar ? '=' : ' ');
        }
        printf("]\033[0m\n");
    }
}

static void draw_info(const gf_app_t *app, const gf_theme_t *th) {
    printf("%s  FONT & SYSTEM INFO\033[0m\n\n", th->accent);
    printf("  %sSpecimen Font:%s %s (%s)\n", th->muted, th->fg, app->font.name, gf_font_style_name(app->font.style));
    printf("  %sUPM / Metrics:%s %.0f UPM | Asc %.0f | Desc %.0f | Cap %.0f | x-height %.0f\n",
           th->muted, th->fg, app->font.units_per_em, app->font.ascender,
           app->font.descender, app->font.cap_height, app->font.x_height);
    printf("  %sActive Pairs: %s %zu kerning pairs\n", th->muted, th->fg, app->font.kern_count);
    printf("  %sPhysics:      %s k=%.1f  c=%.1f  g=%.1f  drag=%.2f\n\n",
           th->muted, th->fg, app->world.params.stiffness, app->world.params.damping,
           app->world.params.gravity, app->world.params.drag);

    if (app->sfnt.valid) {
        printf("  %sSFNT Binary:  %s %s (0x%08X, %u tables)\n",
               th->muted, th->accent2, app->sfnt.path, app->sfnt.sfnt_version, app->sfnt.num_tables);
        for (uint16_t i = 0; i < app->sfnt.num_tables && i < 8; i++) {
            const gf_sfnt_table_t *t = &app->sfnt.tables[i];
            printf("    %s%-4s%s  offset=%u  len=%u  checksum=0x%08X\n",
                   th->accent, t->tag, th->muted, t->offset, t->length, t->checksum);
        }
    } else {
        printf("  %sSFNT Binary:  %s Pass --font <file.ttf> to inspect real TrueType/OpenType tables.\n",
               th->muted, th->fg);
    }
    printf("\n  %sPress 'f' to switch font style, 't' to switch theme, 's' to save session JSON.\033[0m\n", th->muted);
}

static void draw_help(const gf_theme_t *th) {
    printf("\n%s  KEYBOARD SHORTCUTS\033[0m\n", th->accent);
    printf("  1-4          Switch views (Playground / Inspector / Kerning / Info)\n");
    printf("  Space        Trigger physics wave impulse across glyphs\n");
    printf("  g / o        Toggle gravity drop / optical spacing forces\n");
    printf("  k            Auto-kern current text using physics relaxation\n");
    printf("  r            Reset glyph positions to rest equilibrium\n");
    printf("  [ / ]        Adjust selected kerning pair (-0.1 / +0.1)\n");
    printf("  u / y        Undo / Redo kerning edit\n");
    printf("  f / t        Cycle font style (Sans/Mono/Serif) / theme\n");
    printf("  s            Save session JSON to .glyphfield/session.json\n");
    printf("  ? / q        Toggle this help / Quit\n");
}

void gf_tui_render_snapshot(const gf_app_t *app) {
    const gf_theme_t *th = gf_theme_get(app->theme_id);
    draw_header(app, th);
    if (app->show_help) {
        draw_help(th);
    } else {
        switch (app->tab) {
            case GF_TAB_PLAYGROUND: draw_playground(app, th); break;
            case GF_TAB_INSPECTOR:  draw_inspector(app, th); break;
            case GF_TAB_KERNING:    draw_kerning(app, th); break;
            case GF_TAB_INFO:       draw_info(app, th); break;
            default: break;
        }
    }
    printf("%s----------------------------------------------------------------------------------------\033[0m\n", th->border);
    printf("%s %s\033[0m\n", th->accent2, app->status_msg);
}

#ifndef _WIN32
static struct termios g_orig_termios;
static bool g_raw_enabled = false;

static void disable_raw_mode(void) {
    if (g_raw_enabled) {
        tcsetattr(STDIN_FILENO, TCSAFLUSH, &g_orig_termios);
        printf("\033[?25h\033[?1049l");
        fflush(stdout);
        g_raw_enabled = false;
    }
}

static void enable_raw_mode(void) {
    if (!isatty(STDIN_FILENO)) return;
    if (tcgetattr(STDIN_FILENO, &g_orig_termios) == -1) return;
    struct termios raw = g_orig_termios;
    raw.c_lflag &= (tcflag_t)~(ECHO | ICANON);
    raw.c_cc[VMIN] = 0;
    raw.c_cc[VTIME] = 0;
    if (tcsetattr(STDIN_FILENO, TCSAFLUSH, &raw) == -1) return;
    g_raw_enabled = true;
    printf("\033[?1049h\033[?25l");
    fflush(stdout);
    atexit(disable_raw_mode);
}

static int read_key_nonblock(void) {
    fd_set fds;
    FD_ZERO(&fds);
    FD_SET(STDIN_FILENO, &fds);
    struct timeval tv = {0, 0};
    if (select(STDIN_FILENO + 1, &fds, NULL, NULL, &tv) <= 0) return -1;
    unsigned char ch = 0;
    if (read(STDIN_FILENO, &ch, 1) != 1) return -1;
    if (ch == '\033') {
        unsigned char seq[2] = {0, 0};
        if (read(STDIN_FILENO, &seq[0], 1) == 1 && seq[0] == '[') {
            if (read(STDIN_FILENO, &seq[1], 1) == 1) {
                if (seq[1] == 'A') return 1001; /* Up */
                if (seq[1] == 'B') return 1002; /* Down */
                if (seq[1] == 'C') return 1003; /* Right */
                if (seq[1] == 'D') return 1004; /* Left */
            }
        }
        return 27;
    }
    return (int)ch;
}

static void sleep_ms(int ms) {
    struct timespec ts;
    ts.tv_sec = ms / 1000;
    ts.tv_nsec = (long)(ms % 1000) * 1000000L;
    nanosleep(&ts, NULL);
}

int gf_tui_run(gf_app_t *app) {
    if (!isatty(STDIN_FILENO)) {
        for (int i = 0; i < 40; i++) gf_world_step(&app->world, 0.016f);
        gf_tui_render_snapshot(app);
        return 0;
    }

    enable_raw_mode();
    while (app->running) {
        gf_world_step(&app->world, 0.032f);
        printf("\033[H\033[2J");
        gf_tui_render_snapshot(app);
        fflush(stdout);

        int key = read_key_nonblock();
        if (key == 'q' || key == 'Q') {
            app->running = false;
        } else if (key == '?') {
            app->show_help = !app->show_help;
        } else if (key >= '1' && key <= '4') {
            app->show_help = false;
            app->tab = (gf_tab_t)(key - '1');
        } else if (key == ' ') {
            gf_world_wave(&app->world, 18.0f);
            snprintf(app->status_msg, sizeof(app->status_msg), "Impulse wave applied!");
        } else if (key == 'g' || key == 'G') {
            app->world.params.gravity_on = !app->world.params.gravity_on;
            snprintf(app->status_msg, sizeof(app->status_msg),
                     "Gravity %s", app->world.params.gravity_on ? "enabled" : "disabled");
        } else if (key == 'o' || key == 'O') {
            app->world.params.optical_on = !app->world.params.optical_on;
            gf_world_reset_positions(&app->world, &app->font);
            snprintf(app->status_msg, sizeof(app->status_msg),
                     "Optical spacing forces %s", app->world.params.optical_on ? "enabled" : "disabled");
        } else if (key == 'r' || key == 'R') {
            gf_world_reset_positions(&app->world, &app->font);
            snprintf(app->status_msg, sizeof(app->status_msg), "Positions reset to equilibrium.");
        } else if (key == 'k' || key == 'K') {
            size_t n = gf_world_solve_optical_kern(&app->world, &app->font, 80);
            snprintf(app->status_msg, sizeof(app->status_msg),
                     "Auto-kern solver updated %zu pair(s) via optical physics.", n);
        } else if (key == 'f' || key == 'F') {
            gf_font_style_t next = (gf_font_style_t)((app->font.style + 1) % GF_FONT_COUNT);
            gf_font_init(&app->font, next);
            gf_world_reset_positions(&app->world, &app->font);
            snprintf(app->status_msg, sizeof(app->status_msg), "Switched font to %s", app->font.name);
        } else if (key == 't' || key == 'T') {
            app->theme_id = (gf_theme_id_t)((app->theme_id + 1) % GF_THEME_COUNT);
            snprintf(app->status_msg, sizeof(app->status_msg), "Theme: %s", gf_theme_get(app->theme_id)->name);
        } else if (key == 's' || key == 'S') {
            bool ok = gf_store_save_json("glyphfield_session.json", &app->font, &app->world, app->theme_id);
            snprintf(app->status_msg, sizeof(app->status_msg),
                     ok ? "Saved glyphfield_session.json" : "Failed to save session JSON");
        } else if (key == 1004) { /* Left */
            if (app->tab == GF_TAB_INSPECTOR) {
                app->inspect_char = (app->inspect_char > GF_FIRST_CHAR) ? (char)(app->inspect_char - 1) : (char)GF_LAST_CHAR;
            } else if (app->world.selected_idx > 0) {
                app->world.selected_idx--;
            }
        } else if (key == 1003) { /* Right */
            if (app->tab == GF_TAB_INSPECTOR) {
                app->inspect_char = (app->inspect_char < GF_LAST_CHAR) ? (char)(app->inspect_char + 1) : (char)GF_FIRST_CHAR;
            } else if (app->world.selected_idx + 1 < (int)app->world.count) {
                app->world.selected_idx++;
            }
        } else if (key == 1001) { /* Up */
            if (app->tab == GF_TAB_KERNING && app->kern_cursor > 0) app->kern_cursor--;
        } else if (key == 1002) { /* Down */
            if (app->tab == GF_TAB_KERNING && (size_t)(app->kern_cursor + 1) < app->font.kern_count) app->kern_cursor++;
        } else if (key == '[' || key == ']') {
            float delta = (key == '[') ? -0.1f : 0.1f;
            if (app->tab == GF_TAB_KERNING && (size_t)app->kern_cursor < app->font.kern_count) {
                gf_kern_pair_t *p = &app->font.kerning[app->kern_cursor];
                float oldv = p->value;
                float newv = oldv + delta;
                gf_undo_push(&app->undo, p->left, p->right, oldv, newv);
                p->value = newv;
                gf_world_reset_positions(&app->world, &app->font);
                snprintf(app->status_msg, sizeof(app->status_msg), "Pair %c%c kern -> %+.2f", p->left, p->right, newv);
            } else if (app->world.selected_idx > 0) {
                char l = app->world.bodies[app->world.selected_idx - 1].ch;
                char r = app->world.bodies[app->world.selected_idx].ch;
                float oldv = gf_font_get_kern(&app->font, l, r);
                float newv = oldv + delta;
                gf_undo_push(&app->undo, l, r, oldv, newv);
                gf_font_set_kern(&app->font, l, r, newv);
                gf_world_reset_positions(&app->world, &app->font);
                snprintf(app->status_msg, sizeof(app->status_msg), "Pair %c%c kern -> %+.2f", l, r, newv);
            }
        } else if (key == 'u') {
            gf_kern_edit_t e;
            if (gf_undo_pop(&app->undo, &app->font, &e)) {
                gf_world_reset_positions(&app->world, &app->font);
                snprintf(app->status_msg, sizeof(app->status_msg), "Undid %c%c -> %+.2f", e.left, e.right, e.old_val);
            }
        } else if (key == 'y') {
            gf_kern_edit_t e;
            if (gf_undo_redo(&app->undo, &app->font, &e)) {
                gf_world_reset_positions(&app->world, &app->font);
                snprintf(app->status_msg, sizeof(app->status_msg), "Redid %c%c -> %+.2f", e.left, e.right, e.new_val);
            }
        } else if (app->tab == GF_TAB_INSPECTOR && key >= GF_FIRST_CHAR && key <= GF_LAST_CHAR) {
            app->inspect_char = (char)key;
        }
        sleep_ms(33);
    }

    disable_raw_mode();
    return 0;
}
#else
int gf_tui_run(gf_app_t *app) {
    for (int i = 0; i < 40; i++) gf_world_step(&app->world, 0.016f);
    gf_tui_render_snapshot(app);
    return 0;
}
#endif

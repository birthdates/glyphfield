#include "tui.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

static void print_usage(void) {
    printf("glyphfield v%s — Physics-driven typography specimen viewer, glyph inspector & kerning playground\n\n",
           GLYPHFIELD_VERSION);
    printf("Usage:\n");
    printf("  glyphfield [options]\n\n");
    printf("Options:\n");
    printf("  --text <string>       Specimen text to load (default: \"AVATAR Type\")\n");
    printf("  --style <sans|mono|serif>  Built-in font style (default: sans)\n");
    printf("  --font <path.ttf>     Inspect a real TrueType/OpenType SFNT binary file\n");
    printf("  --tab <1-4>           Start on tab (1=Playground, 2=Inspector, 3=Kerning, 4=Info)\n");
    printf("  --inspect <char>      Initial character for Glyph Inspector\n");
    printf("  --snapshot            Render a single frame to stdout and exit\n");
    printf("  --kern-solve          Run optical physics auto-kerning solver and print pairs\n");
    printf("  --export-kern <file>  Export kerning table as JSON\n");
    printf("  --bench               Run reproducible physics simulation benchmark\n");
    printf("  --version             Print version and exit\n");
    printf("  --help                Print this help and exit\n");
}

static double now_sec(void) {
    struct timespec ts;
    timespec_get(&ts, TIME_UTC);
    return (double)ts.tv_sec + (double)ts.tv_nsec * 1e-9;
}

static int run_bench(void) {
    gf_font_t font;
    gf_world_t world;
    gf_font_init(&font, GF_FONT_SANS);
    gf_world_init(&world, &font, "AVATAR WAVEFORM TYPOGRAPHY PHYSICS 2026");

    const int steps = 100000;
    gf_world_wave(&world, 14.0f);
    double t0 = now_sec();
    for (int i = 0; i < steps; i++) {
        gf_world_step(&world, 0.016f);
    }
    double elapsed = now_sec() - t0;
    double steps_per_sec = (elapsed > 0.0) ? ((double)steps / elapsed) : 0.0;
    double body_updates = steps_per_sec * (double)world.count;

    printf("glyphfield v%s physics benchmark\n", GLYPHFIELD_VERSION);
    printf("  bodies:          %zu glyphs\n", world.count);
    printf("  steps:           %d\n", steps);
    printf("  elapsed:         %.4f s\n", elapsed);
    printf("  throughput:      %.0f steps/s (%.2f M body-updates/s)\n",
           steps_per_sec, body_updates / 1e6);
    printf("  final energy:    %.6f\n", world.total_energy);
    printf("  struct size:     %zu bytes (gf_world_t), %zu bytes (gf_font_t)\n",
           sizeof(gf_world_t), sizeof(gf_font_t));
    return 0;
}

int main(int argc, char **argv) {
    const char *text = "AVATAR Type";
    const char *ttf_path = NULL;
    const char *export_kern = NULL;
    gf_font_style_t style = GF_FONT_SANS;
    int start_tab = 0;
    char inspect_ch = 'A';
    bool snapshot = false;
    bool kern_solve = false;

    for (int i = 1; i < argc; i++) {
        if (strcmp(argv[i], "--help") == 0 || strcmp(argv[i], "-h") == 0) {
            print_usage();
            return 0;
        } else if (strcmp(argv[i], "--version") == 0 || strcmp(argv[i], "-v") == 0) {
            printf("glyphfield %s\n", GLYPHFIELD_VERSION);
            return 0;
        } else if (strcmp(argv[i], "--bench") == 0) {
            return run_bench();
        } else if (strcmp(argv[i], "--snapshot") == 0) {
            snapshot = true;
        } else if (strcmp(argv[i], "--kern-solve") == 0) {
            kern_solve = true;
        } else if (strcmp(argv[i], "--text") == 0 && i + 1 < argc) {
            text = argv[++i];
        } else if (strcmp(argv[i], "--font") == 0 && i + 1 < argc) {
            ttf_path = argv[++i];
        } else if (strcmp(argv[i], "--export-kern") == 0 && i + 1 < argc) {
            export_kern = argv[++i];
        } else if (strcmp(argv[i], "--style") == 0 && i + 1 < argc) {
            const char *s = argv[++i];
            if (strcmp(s, "mono") == 0) style = GF_FONT_MONO;
            else if (strcmp(s, "serif") == 0) style = GF_FONT_SERIF;
            else style = GF_FONT_SANS;
        } else if (strcmp(argv[i], "--tab") == 0 && i + 1 < argc) {
            int t = atoi(argv[++i]);
            if (t >= 1 && t <= GF_TAB_COUNT) start_tab = t - 1;
        } else if (strcmp(argv[i], "--inspect") == 0 && i + 1 < argc) {
            inspect_ch = argv[++i][0];
        } else {
            fprintf(stderr, "Unknown option: %s (try --help)\n", argv[i]);
            return 1;
        }
    }

    gf_app_t app;
    gf_app_init(&app, text, style, ttf_path);
    app.tab = (gf_tab_t)start_tab;
    app.inspect_char = inspect_ch;

    if (kern_solve) {
        size_t updated = gf_world_solve_optical_kern(&app.world, &app.font, 120);
        printf("Optical physics solver updated %zu pair(s) for \"%s\":\n", updated, app.world.text);
        for (size_t i = 1; i < app.world.count; i++) {
            char l = app.world.bodies[i - 1].ch;
            char r = app.world.bodies[i].ch;
            if (l == ' ' || r == ' ') continue;
            printf("  %c%c : kern=%+.3f  optical_gap=%.3f  delta=%+.3f\n",
                   l, r, gf_font_get_kern(&app.font, l, r),
                   gf_font_optical_gap(&app.font, l, r),
                   app.world.bodies[i].optical_delta);
        }
        return 0;
    }

    if (export_kern) {
        if (!gf_store_export_kern_json(export_kern, &app.font)) {
            fprintf(stderr, "Error: could not write kerning JSON to %s\n", export_kern);
            return 1;
        }
        printf("Exported %zu kerning pairs to %s\n", app.font.kern_count, export_kern);
        return 0;
    }

    if (snapshot) {
        gf_world_wave(&app.world, 6.0f);
        for (int i = 0; i < 12; i++) gf_world_step(&app.world, 0.016f);
        gf_tui_render_snapshot(&app);
        return 0;
    }

    return gf_tui_run(&app);
}

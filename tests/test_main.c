#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <math.h>
#include "../src/font.h"
#include "../src/physics.h"
#include "../src/store.h"
#include "../src/theme.h"

static int g_passed = 0;
static int g_failed = 0;

#define CHECK(cond, msg) do { \
    if (cond) { g_passed++; } \
    else { g_failed++; fprintf(stderr, "FAIL: %s (line %d)\n", msg, __LINE__); } \
} while (0)

static void test_font_metrics(void) {
    gf_font_t sans, mono, serif;
    gf_font_init(&sans, GF_FONT_SANS);
    gf_font_init(&mono, GF_FONT_MONO);
    gf_font_init(&serif, GF_FONT_SERIF);

    const gf_glyph_t *gA = gf_font_get_glyph(&sans, 'A');
    const gf_glyph_t *gSp = gf_font_get_glyph(&sans, ' ');
    CHECK(gA->has_ink && gA->ink_area > 10.0f, "glyph 'A' has ink");
    CHECK(!gSp->has_ink && gSp->ink_area == 0.0f, "space glyph has no ink");
    CHECK(gA->mass > gSp->mass, "inked glyph is heavier than space");
    CHECK(fabsf(gf_font_get_glyph(&mono, 'i')->advance_width - gf_font_get_glyph(&mono, 'W')->advance_width) < 0.01f,
          "mono font has equal advance width");
    CHECK(sans.kern_count > 10, "sans font has default kerning pairs");
    CHECK(mono.kern_count == 0, "mono font has zero kerning pairs");
    CHECK(strcmp(gf_font_style_name(serif.style), "Serif") == 0, "serif style name");

    float gap_av = gf_font_optical_gap(&sans, 'A', 'V');
    float gap_hh = gf_font_optical_gap(&sans, 'H', 'H');
    CHECK(gap_av > gap_hh, "AV has larger raw optical gap than HH");
}

static void test_kerning_and_undo(void) {
    gf_font_t font;
    gf_undo_stack_t undo;
    gf_font_init(&font, GF_FONT_SANS);
    gf_undo_init(&undo);

    float old_val = gf_font_get_kern(&font, 'A', 'V');
    float new_val = old_val - 0.25f;
    gf_undo_push(&undo, 'A', 'V', old_val, new_val);
    CHECK(gf_font_set_kern(&font, 'A', 'V', new_val), "set kern succeeds");
    CHECK(fabsf(gf_font_get_kern(&font, 'A', 'V') - new_val) < 0.001f, "kern updated");

    gf_kern_edit_t e;
    CHECK(gf_undo_pop(&undo, &font, &e), "undo succeeds");
    CHECK(fabsf(gf_font_get_kern(&font, 'A', 'V') - old_val) < 0.001f, "kern reverted on undo");
    CHECK(gf_undo_redo(&undo, &font, &e), "redo succeeds");
    CHECK(fabsf(gf_font_get_kern(&font, 'A', 'V') - new_val) < 0.001f, "kern reapplied on redo");
}

static void test_physics_engine(void) {
    gf_font_t font;
    gf_world_t world;
    gf_font_init(&font, GF_FONT_SANS);
    gf_world_init(&world, &font, "AVATAR");

    CHECK(world.count == 6, "world has 6 glyph bodies");
    gf_world_wave(&world, 15.0f);
    gf_world_step(&world, 0.016f);
    float e1 = world.total_energy;
    CHECK(e1 > 0.1f, "wave impulse adds energy");

    for (int i = 0; i < 200; i++) {
        gf_world_step(&world, 0.016f);
    }
    CHECK(world.total_energy < e1, "damping dissipates energy over time");

    /* Gravity drop test */
    world.params.gravity_on = true;
    for (int i = 0; i < 120; i++) {
        gf_world_step(&world, 0.016f);
    }
    CHECK(world.bodies[0].y > 0.0f && world.bodies[0].y <= world.floor_y + 0.01f,
          "gravity drops glyphs onto floor");

    /* Optical auto-kern solver */
    gf_world_init(&world, &font, "AVATAR");
    size_t updated = gf_world_solve_optical_kern(&world, &font, 60);
    CHECK(updated > 0, "optical kern solver updates pairs");
}

static void test_sfnt_parser(void) {
    gf_sfnt_info_t info;
    CHECK(!gf_sfnt_inspect_file("does_not_exist_glyphfield.ttf", &info), "missing file fails cleanly");
    CHECK(strlen(info.error) > 0, "missing file sets human-readable error");

    /* Write a minimal valid TrueType SFNT header to a temp file */
    const char *tmp = "test_tmp_font.ttf";
    FILE *fp = fopen(tmp, "wb");
    if (fp) {
        uint8_t data[28] = {
            0x00, 0x01, 0x00, 0x00, /* sfntVersion 1.0 */
            0x00, 0x01,             /* numTables = 1 */
            0x00, 0x10, 0x00, 0x00, 0x00, 0x00,
            'h', 'e', 'a', 'd',     /* tag */
            0x12, 0x34, 0x56, 0x78, /* checksum */
            0x00, 0x00, 0x00, 0x1C, /* offset */
            0x00, 0x00, 0x00, 0x36  /* length */
        };
        fwrite(data, 1, sizeof(data), fp);
        fclose(fp);

        CHECK(gf_sfnt_inspect_file(tmp, &info), "valid SFNT parses");
        CHECK(info.valid && info.num_tables == 1, "SFNT reports 1 table");
        CHECK(strcmp(info.tables[0].tag, "head") == 0, "SFNT reads 'head' tag");
        remove(tmp);
    }
}

static void test_themes(void) {
    for (int i = 0; i < GF_THEME_COUNT; i++) {
        const gf_theme_t *t = gf_theme_get((gf_theme_id_t)i);
        CHECK(t && t->name && strlen(t->name) > 0, "theme has valid name");
    }
}

int main(void) {
    test_font_metrics();
    test_kerning_and_undo();
    test_physics_engine();
    test_sfnt_parser();
    test_themes();

    printf("Tests complete: %d passed, %d failed\n", g_passed, g_failed);
    return g_failed == 0 ? 0 : 1;
}

#ifndef GLYPHFIELD_FONT_H
#define GLYPHFIELD_FONT_H

#include <stddef.h>
#include <stdint.h>
#include <stdbool.h>

#define GF_GLYPH_W 8
#define GF_GLYPH_H 10
#define GF_MAX_KERNING_PAIRS 256
#define GF_MAX_SFNT_TABLES 64
#define GF_FIRST_CHAR 32
#define GF_LAST_CHAR 126
#define GF_NUM_CHARS (GF_LAST_CHAR - GF_FIRST_CHAR + 1)

typedef struct {
    char left;
    char right;
    float value; /* in glyph cell units, negative pulls closer */
} gf_kern_pair_t;

typedef struct {
    char codepoint;
    uint8_t bitmap[GF_GLYPH_H]; /* 8 bits per row, MSB is left */
    float advance_width;
    float lsb;
    float rsb;
    float ink_area;
    float mass;
    float com_x; /* center of mass x relative to left edge */
    float com_y; /* center of mass y relative to top */
    float left_profile[GF_GLYPH_H];  /* distance to first ink pixel from left */
    float right_profile[GF_GLYPH_H]; /* distance to first ink pixel from right */
    bool has_ink;
} gf_glyph_t;

typedef struct {
    char tag[5];
    uint32_t checksum;
    uint32_t offset;
    uint32_t length;
} gf_sfnt_table_t;

typedef struct {
    char path[512];
    uint32_t sfnt_version;
    uint16_t num_tables;
    uint16_t search_range;
    uint16_t entry_selector;
    uint16_t range_shift;
    gf_sfnt_table_t tables[GF_MAX_SFNT_TABLES];
    bool valid;
    char error[256];
} gf_sfnt_info_t;

typedef enum {
    GF_FONT_SANS = 0,
    GF_FONT_MONO,
    GF_FONT_SERIF,
    GF_FONT_COUNT
} gf_font_style_t;

typedef struct {
    char name[64];
    char family[64];
    char designer[64];
    gf_font_style_t style;
    float units_per_em;
    float ascender;
    float descender;
    float cap_height;
    float x_height;
    float baseline_row;
    float tracking;
    gf_glyph_t glyphs[GF_NUM_CHARS];
    gf_kern_pair_t kerning[GF_MAX_KERNING_PAIRS];
    size_t kern_count;
} gf_font_t;

void gf_font_init(gf_font_t *font, gf_font_style_t style);
const gf_glyph_t *gf_font_get_glyph(const gf_font_t *font, char c);
float gf_font_get_kern(const gf_font_t *font, char left, char right);
bool gf_font_set_kern(gf_font_t *font, char left, char right, float value);
float gf_font_optical_gap(const gf_font_t *font, char left, char right);
const char *gf_font_style_name(gf_font_style_t style);

/* Real binary SFNT/TTF header & table directory parser */
bool gf_sfnt_inspect_file(const char *path, gf_sfnt_info_t *out_info);

#endif /* GLYPHFIELD_FONT_H */

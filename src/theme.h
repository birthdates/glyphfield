#ifndef GLYPHFIELD_THEME_H
#define GLYPHFIELD_THEME_H

typedef enum {
    GF_THEME_OBSIDIAN = 0,
    GF_THEME_BLUEPRINT,
    GF_THEME_AMBER,
    GF_THEME_PAPER,
    GF_THEME_SOLARIZED,
    GF_THEME_COUNT
} gf_theme_id_t;

typedef struct {
    const char *name;
    const char *bg;
    const char *fg;
    const char *accent;
    const char *accent2;
    const char *muted;
    const char *border;
    const char *glyph_fg;
    const char *selected_fg;
    const char *baseline_fg;
    const char *warn_fg;
} gf_theme_t;

const gf_theme_t *gf_theme_get(gf_theme_id_t id);

#endif /* GLYPHFIELD_THEME_H */

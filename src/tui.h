#ifndef GLYPHFIELD_TUI_H
#define GLYPHFIELD_TUI_H

#include "font.h"
#include "physics.h"
#include "store.h"
#include "theme.h"

typedef enum {
    GF_TAB_PLAYGROUND = 0,
    GF_TAB_INSPECTOR,
    GF_TAB_KERNING,
    GF_TAB_INFO,
    GF_TAB_COUNT
} gf_tab_t;

typedef struct {
    gf_font_t font;
    gf_world_t world;
    gf_undo_stack_t undo;
    gf_sfnt_info_t sfnt;
    gf_theme_id_t theme_id;
    gf_tab_t tab;
    char inspect_char;
    int kern_cursor;
    bool show_help;
    bool running;
    char status_msg[128];
} gf_app_t;

void gf_app_init(gf_app_t *app, const char *specimen, gf_font_style_t style, const char *ttf_path);
int gf_tui_run(gf_app_t *app);
void gf_tui_render_snapshot(const gf_app_t *app);

#endif /* GLYPHFIELD_TUI_H */

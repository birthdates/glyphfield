#include "theme.h"

static const gf_theme_t GF_THEMES[GF_THEME_COUNT] = {
    [GF_THEME_OBSIDIAN] = {
        .name        = "Obsidian",
        .bg          = "\033[48;5;234m",
        .fg          = "\033[38;5;252m",
        .accent      = "\033[38;5;75m",
        .accent2     = "\033[38;5;114m",
        .muted       = "\033[38;5;244m",
        .border      = "\033[38;5;239m",
        .glyph_fg    = "\033[38;5;255m",
        .selected_fg = "\033[38;5;221m",
        .baseline_fg = "\033[38;5;67m",
        .warn_fg     = "\033[38;5;209m"
    },
    [GF_THEME_BLUEPRINT] = {
        .name        = "Blueprint",
        .bg          = "\033[48;5;17m",
        .fg          = "\033[38;5;195m",
        .accent      = "\033[38;5;81m",
        .accent2     = "\033[38;5;159m",
        .muted       = "\033[38;5;68m",
        .border      = "\033[38;5;25m",
        .glyph_fg    = "\033[38;5;231m",
        .selected_fg = "\033[38;5;228m",
        .baseline_fg = "\033[38;5;45m",
        .warn_fg     = "\033[38;5;215m"
    },
    [GF_THEME_AMBER] = {
        .name        = "Amber CRT",
        .bg          = "\033[48;5;232m",
        .fg          = "\033[38;5;214m",
        .accent      = "\033[38;5;220m",
        .accent2     = "\033[38;5;208m",
        .muted       = "\033[38;5;136m",
        .border      = "\033[38;5;94m",
        .glyph_fg    = "\033[38;5;222m",
        .selected_fg = "\033[38;5;231m",
        .baseline_fg = "\033[38;5;130m",
        .warn_fg     = "\033[38;5;203m"
    },
    [GF_THEME_PAPER] = {
        .name        = "Paper",
        .bg          = "\033[48;5;255m",
        .fg          = "\033[38;5;235m",
        .accent      = "\033[38;5;25m",
        .accent2     = "\033[38;5;160m",
        .muted       = "\033[38;5;244m",
        .border      = "\033[38;5;250m",
        .glyph_fg    = "\033[38;5;232m",
        .selected_fg = "\033[38;5;124m",
        .baseline_fg = "\033[38;5;31m",
        .warn_fg     = "\033[38;5;166m"
    },
    [GF_THEME_SOLARIZED] = {
        .name        = "Solarized",
        .bg          = "\033[48;5;235m",
        .fg          = "\033[38;5;246m",
        .accent      = "\033[38;5;37m",
        .accent2     = "\033[38;5;136m",
        .muted       = "\033[38;5;240m",
        .border      = "\033[38;5;238m",
        .glyph_fg    = "\033[38;5;254m",
        .selected_fg = "\033[38;5;166m",
        .baseline_fg = "\033[38;5;33m",
        .warn_fg     = "\033[38;5;160m"
    }
};

const gf_theme_t *gf_theme_get(gf_theme_id_t id) {
    if ((int)id < 0 || id >= GF_THEME_COUNT) id = GF_THEME_OBSIDIAN;
    return &GF_THEMES[id];
}

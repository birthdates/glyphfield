#ifndef GLYPHFIELD_STORE_H
#define GLYPHFIELD_STORE_H

#include "font.h"
#include "physics.h"
#include "theme.h"

#define GF_UNDO_MAX 64

typedef struct {
    char left;
    char right;
    float old_val;
    float new_val;
} gf_kern_edit_t;

typedef struct {
    gf_kern_edit_t items[GF_UNDO_MAX];
    int count;
    int pos; /* index of next push; undo reads pos-1 */
} gf_undo_stack_t;

void gf_undo_init(gf_undo_stack_t *s);
void gf_undo_push(gf_undo_stack_t *s, char left, char right, float old_val, float new_val);
bool gf_undo_pop(gf_undo_stack_t *s, gf_font_t *font, gf_kern_edit_t *out);
bool gf_undo_redo(gf_undo_stack_t *s, gf_font_t *font, gf_kern_edit_t *out);

bool gf_store_save_json(const char *path, const gf_font_t *font, const gf_world_t *world, gf_theme_id_t theme);
bool gf_store_export_kern_json(const char *path, const gf_font_t *font);

#endif /* GLYPHFIELD_STORE_H */

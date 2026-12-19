#include "store.h"
#include <stdio.h>
#include <string.h>

void gf_undo_init(gf_undo_stack_t *s) {
    memset(s, 0, sizeof(*s));
}

void gf_undo_push(gf_undo_stack_t *s, char left, char right, float old_val, float new_val) {
    if (s->pos >= GF_UNDO_MAX) {
        memmove(&s->items[0], &s->items[1], sizeof(gf_kern_edit_t) * (GF_UNDO_MAX - 1));
        s->pos = GF_UNDO_MAX - 1;
    }
    s->items[s->pos].left = left;
    s->items[s->pos].right = right;
    s->items[s->pos].old_val = old_val;
    s->items[s->pos].new_val = new_val;
    s->pos++;
    s->count = s->pos;
}

bool gf_undo_pop(gf_undo_stack_t *s, gf_font_t *font, gf_kern_edit_t *out) {
    if (s->pos <= 0) return false;
    s->pos--;
    gf_kern_edit_t e = s->items[s->pos];
    gf_font_set_kern(font, e.left, e.right, e.old_val);
    if (out) *out = e;
    return true;
}

bool gf_undo_redo(gf_undo_stack_t *s, gf_font_t *font, gf_kern_edit_t *out) {
    if (s->pos >= s->count) return false;
    gf_kern_edit_t e = s->items[s->pos];
    gf_font_set_kern(font, e.left, e.right, e.new_val);
    s->pos++;
    if (out) *out = e;
    return true;
}

bool gf_store_export_kern_json(const char *path, const gf_font_t *font) {
    FILE *fp = fopen(path, "w");
    if (!fp) return false;
    fprintf(fp, "{\n");
    fprintf(fp, "  \"font\": \"%s\",\n", font->name);
    fprintf(fp, "  \"style\": \"%s\",\n", gf_font_style_name(font->style));
    fprintf(fp, "  \"kerning_pairs\": [\n");
    for (size_t i = 0; i < font->kern_count; i++) {
        const gf_kern_pair_t *p = &font->kerning[i];
        fprintf(fp, "    {\"left\": \"%c\", \"right\": \"%c\", \"value\": %.3f}%s\n",
                p->left, p->right, p->value, (i + 1 < font->kern_count) ? "," : "");
    }
    fprintf(fp, "  ]\n}\n");
    fclose(fp);
    return true;
}

bool gf_store_save_json(const char *path, const gf_font_t *font, const gf_world_t *world, gf_theme_id_t theme) {
    FILE *fp = fopen(path, "w");
    if (!fp) return false;
    fprintf(fp, "{\n");
    fprintf(fp, "  \"version\": \"0.1.0\",\n");
    fprintf(fp, "  \"font\": \"%s\",\n", font->name);
    fprintf(fp, "  \"style\": %d,\n", (int)font->style);
    fprintf(fp, "  \"theme\": \"%s\",\n", gf_theme_get(theme)->name);
    fprintf(fp, "  \"specimen\": \"%s\",\n", world->text);
    fprintf(fp, "  \"physics\": {\n");
    fprintf(fp, "    \"stiffness\": %.2f,\n", world->params.stiffness);
    fprintf(fp, "    \"damping\": %.2f,\n", world->params.damping);
    fprintf(fp, "    \"gravity\": %.2f,\n", world->params.gravity);
    fprintf(fp, "    \"gravity_on\": %s,\n", world->params.gravity_on ? "true" : "false");
    fprintf(fp, "    \"optical_on\": %s\n", world->params.optical_on ? "true" : "false");
    fprintf(fp, "  },\n");
    fprintf(fp, "  \"kerning_count\": %zu\n", font->kern_count);
    fprintf(fp, "}\n");
    fclose(fp);
    return true;
}

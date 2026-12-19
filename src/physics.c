#include "physics.h"
#include <math.h>
#include <string.h>

static void compute_rest_gaps(gf_world_t *world, const gf_font_t *font) {
    for (size_t i = 0; i < world->count; i++) {
        gf_body_t *b = &world->bodies[i];
        const gf_glyph_t *g = gf_font_get_glyph(font, b->ch);
        b->mass = g->mass;
        b->advance = g->advance_width;
        if (i == 0) {
            b->rest_gap_left = 0.0f;
            b->optical_delta = 0.0f;
        } else {
            char prev = world->bodies[i - 1].ch;
            const gf_glyph_t *gp = gf_font_get_glyph(font, prev);
            float kern = gf_font_get_kern(font, prev, b->ch);
            float opt_bias = 0.0f;
            if (world->params.optical_on && prev != ' ' && b->ch != ' ') {
                float gap = gf_font_optical_gap(font, prev, b->ch);
                /* Target optical gap ~ 3.2 cell units; excess pulls slightly closer */
                opt_bias = (3.2f - gap) * 0.22f;
                if (opt_bias > 0.6f) opt_bias = 0.6f;
                if (opt_bias < -1.1f) opt_bias = -1.1f;
            }
            b->optical_delta = opt_bias;
            b->rest_gap_left = gp->advance_width + font->tracking + kern + (world->params.optical_on ? opt_bias : 0.0f);
            if (b->rest_gap_left < 2.2f) b->rest_gap_left = 2.2f;
        }
    }
}

void gf_world_reset_positions(gf_world_t *world, const gf_font_t *font) {
    compute_rest_gaps(world, font);
    float x = world->left_wall + 2.0f;
    for (size_t i = 0; i < world->count; i++) {
        gf_body_t *b = &world->bodies[i];
        if (i > 0) x += b->rest_gap_left;
        b->x = x;
        b->y = 0.0f;
        b->vx = 0.0f;
        b->vy = 0.0f;
        b->fx = 0.0f;
        b->fy = 0.0f;
        b->pinned = false;
    }
}

void gf_world_set_text(gf_world_t *world, const gf_font_t *font, const char *text) {
    if (!text || text[0] == '\0') text = "AVATAR";
    size_t len = strlen(text);
    if (len >= GF_MAX_BODIES) len = GF_MAX_BODIES - 1;
    memcpy(world->text, text, len);
    world->text[len] = '\0';
    world->count = len;

    for (size_t i = 0; i < len; i++) {
        memset(&world->bodies[i], 0, sizeof(gf_body_t));
        world->bodies[i].ch = world->text[i];
    }
    if (world->selected_idx >= (int)world->count) {
        world->selected_idx = (world->count > 0) ? (int)world->count - 1 : 0;
    }
    gf_world_reset_positions(world, font);
}

void gf_world_init(gf_world_t *world, const gf_font_t *font, const char *text) {
    memset(world, 0, sizeof(*world));
    world->params.stiffness = 48.0f;
    world->params.damping = 7.5f;
    world->params.gravity = 38.0f;
    world->params.restitution = 0.45f;
    world->params.drag = 0.96f;
    world->params.anchor_k = 12.0f;
    world->params.gravity_on = false;
    world->params.optical_on = true;

    world->floor_y = 6.0f;
    world->left_wall = 0.0f;
    world->right_wall = 120.0f;
    world->selected_idx = 0;

    gf_world_set_text(world, font, text);
}

void gf_world_step(gf_world_t *world, float dt) {
    if (world->count == 0) return;
    if (dt <= 0.0f) return;
    if (dt > 0.05f) dt = 0.05f;

    /* Reset forces */
    for (size_t i = 0; i < world->count; i++) {
        world->bodies[i].fx = 0.0f;
        world->bodies[i].fy = 0.0f;
    }

    /* Neighbor kerning springs */
    float k = world->params.stiffness;
    float c = world->params.damping;
    for (size_t i = 1; i < world->count; i++) {
        gf_body_t *a = &world->bodies[i - 1];
        gf_body_t *b = &world->bodies[i];
        float dx = b->x - a->x;
        float dy = b->y - a->y;
        float err_x = dx - b->rest_gap_left;
        float rvx = b->vx - a->vx;
        float rvy = b->vy - a->vy;

        float fx = k * err_x + c * rvx;
        float fy = (world->params.gravity_on ? (k * 0.12f) : (k * 0.45f)) * dy + c * 0.5f * rvy;

        a->fx += fx;
        a->fy += fy;
        b->fx -= fx;
        b->fy -= fy;
    }

    /* Gentle anchor for the first glyph so the line stays framed */
    if (world->count > 0) {
        gf_body_t *first = &world->bodies[0];
        float anchor_x = world->left_wall + 2.0f;
        first->fx += world->params.anchor_k * (anchor_x - first->x) - c * 0.6f * first->vx;
    }

    /* Gravity or baseline spring + semi-implicit Euler integration */
    float total_ke = 0.0f;
    float total_pe = 0.0f;
    for (size_t i = 0; i < world->count; i++) {
        gf_body_t *b = &world->bodies[i];
        if (b->pinned) {
            b->vx = 0.0f;
            b->vy = 0.0f;
            continue;
        }

        if (world->params.gravity_on) {
            b->fy += b->mass * world->params.gravity;
        } else {
            b->fy += world->params.anchor_k * (0.0f - b->y) - c * 0.7f * b->vy;
        }

        float inv_m = 1.0f / (b->mass > 0.1f ? b->mass : 0.1f);
        b->vx = (b->vx + b->fx * inv_m * dt) * world->params.drag;
        b->vy = (b->vy + b->fy * inv_m * dt) * world->params.drag;

        b->x += b->vx * dt;
        b->y += b->vy * dt;

        /* Wall bounds */
        if (b->x < world->left_wall) {
            b->x = world->left_wall;
            if (b->vx < 0.0f) b->vx = -b->vx * world->params.restitution;
        } else if (b->x > world->right_wall) {
            b->x = world->right_wall;
            if (b->vx > 0.0f) b->vx = -b->vx * world->params.restitution;
        }

        /* Floor collision */
        if (b->y > world->floor_y) {
            b->y = world->floor_y;
            if (b->vy > 0.0f) b->vy = -b->vy * world->params.restitution;
            b->vx *= 0.88f;
        }
        if (b->y < -world->floor_y) {
            b->y = -world->floor_y;
            if (b->vy < 0.0f) b->vy = -b->vy * world->params.restitution;
        }

        total_ke += 0.5f * b->mass * (b->vx * b->vx + b->vy * b->vy);
        total_pe += 0.5f * world->params.anchor_k * (b->y * b->y);
    }

    world->total_energy = total_ke + total_pe;
    world->energy_history[world->energy_idx] = world->total_energy;
    world->energy_idx = (world->energy_idx + 1) % GF_ENERGY_HISTORY;
    world->ticks++;
}

void gf_world_impulse(gf_world_t *world, float fx, float fy) {
    for (size_t i = 0; i < world->count; i++) {
        gf_body_t *b = &world->bodies[i];
        if (!b->pinned) {
            float inv_m = 1.0f / (b->mass > 0.1f ? b->mass : 0.1f);
            b->vx += fx * inv_m;
            b->vy += fy * inv_m;
        }
    }
}

void gf_world_wave(gf_world_t *world, float strength) {
    for (size_t i = 0; i < world->count; i++) {
        gf_body_t *b = &world->bodies[i];
        if (!b->pinned) {
            float phase = (float)i * 0.75f;
            b->vx += cosf(phase) * strength * 0.6f;
            b->vy += sinf(phase) * strength;
        }
    }
}

void gf_world_nudge_body(gf_world_t *world, size_t idx, float dx, float dy) {
    if (idx >= world->count) return;
    world->bodies[idx].x += dx;
    world->bodies[idx].y += dy;
    world->bodies[idx].vx += dx * 6.0f;
    world->bodies[idx].vy += dy * 6.0f;
}

size_t gf_world_solve_optical_kern(gf_world_t *world, gf_font_t *font, int iterations) {
    if (world->count < 2) return 0;
    world->params.optical_on = true;
    compute_rest_gaps(world, font);

    for (int i = 0; i < iterations; i++) {
        gf_world_step(world, 0.016f);
    }

    size_t updated = 0;
    for (size_t i = 1; i < world->count; i++) {
        char left = world->bodies[i - 1].ch;
        char right = world->bodies[i].ch;
        if (left == ' ' || right == ' ') continue;
        float delta = world->bodies[i].optical_delta;
        float cur = gf_font_get_kern(font, left, right);
        float target = cur + delta * 0.5f;
        if (target > 1.0f) target = 1.0f;
        if (target < -1.8f) target = -1.8f;
        if (fabsf(target - cur) > 0.01f) {
            gf_font_set_kern(font, left, right, target);
            updated++;
        }
    }
    compute_rest_gaps(world, font);
    return updated;
}

#ifndef GLYPHFIELD_PHYSICS_H
#define GLYPHFIELD_PHYSICS_H

#include "font.h"

#define GF_MAX_BODIES 64
#define GF_ENERGY_HISTORY 48

typedef struct {
    char ch;
    float x, y;
    float vx, vy;
    float fx, fy;
    float mass;
    float advance;
    float rest_gap_left; /* desired gap from previous body's x */
    float optical_delta; /* physics-suggested kern delta vs raw advance */
    bool pinned;
} gf_body_t;

typedef struct {
    float stiffness;   /* kerning spring k */
    float damping;     /* velocity damping c */
    float gravity;     /* downward acceleration */
    float restitution; /* baseline bounce */
    float drag;        /* air drag */
    float anchor_k;    /* gentle pull toward baseline/center */
    bool gravity_on;
    bool optical_on;   /* use ink-profile optical forces */
} gf_phys_params_t;

typedef struct {
    char text[GF_MAX_BODIES];
    gf_body_t bodies[GF_MAX_BODIES];
    size_t count;
    gf_phys_params_t params;
    float floor_y;
    float left_wall;
    float right_wall;
    float total_energy;
    float energy_history[GF_ENERGY_HISTORY];
    size_t energy_idx;
    uint64_t ticks;
    int selected_idx;
} gf_world_t;

void gf_world_init(gf_world_t *world, const gf_font_t *font, const char *text);
void gf_world_set_text(gf_world_t *world, const gf_font_t *font, const char *text);
void gf_world_reset_positions(gf_world_t *world, const gf_font_t *font);
void gf_world_step(gf_world_t *world, float dt);
void gf_world_impulse(gf_world_t *world, float fx, float fy);
void gf_world_wave(gf_world_t *world, float strength);
void gf_world_nudge_body(gf_world_t *world, size_t idx, float dx, float dy);

/* Runs damped optical-spring relaxation and updates font kerning pairs for the current text */
size_t gf_world_solve_optical_kern(gf_world_t *world, gf_font_t *font, int iterations);

#endif /* GLYPHFIELD_PHYSICS_H */

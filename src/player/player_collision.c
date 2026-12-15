#include "player/player_hits.h"
#include "player/player_movement.h"
#include "collision/model.h"
#define STRIP_WINDING 0x40000000U
enum { HULL_MASK = 0x100, HULL_TAG = 62 };

/* update_grind's tables, by PlayerHit and by PlayerContact. no hit has a
 * handler. every contact takes interrupt_grind but three: CONTACT_AIR,
 * CONTACT_GROUND and CONTACT_GRIND */
HitHandler player_grind_hits[PLAYER_HIT_COUNT] = {0};
ActionHandler player_grind_actions[] = {
    leave_grind,       interrupt_grind, interrupt_grind, interrupt_grind,
    interrupt_grind,   interrupt_grind, interrupt_grind, interrupt_grind,
    resume_from_grind, interrupt_grind, interrupt_grind, interrupt_grind,
    interrupt_grind,   interrupt_grind, interrupt_grind, interrupt_grind,
    interrupt_grind,   interrupt_grind, interrupt_grind, continue_grind};
int player_contact_reserved = 0;

/* the skater's hull during knockdown and recovery, one unit tall. sides is a
 * triangle strip around its four sides, and cap is a strip across its top.
 * the bottom has no face */
static Vec3 vertices[] = {{5, 0, 6},      {-5, 0, 6},   {-4, 0, -6},
                          {4, 0, -6},     {3.5F, 1, 4}, {-3.5F, 1, 4},
                          {-3.5F, 1, -4}, {3.5F, 1, -4}};

static short sides[] = {0, 4, 1, 5, 2, 6, 3, 7, 0, 4};
static short cap[] = {7, 6, 4, 5};

static Face faces[] = {
    {{{0}, {0}}, sides, STRIP_WINDING | 8, HULL_MASK, HULL_TAG},
    {{{0}, {0}}, cap, STRIP_WINDING | 2, HULL_MASK, HULL_TAG}};

static Geometry geometry = {vertices, faces, 8, 2};

CollisionModel player_collision_model = {
    COLLISION_MESH, HULL_MASK, &geometry,     0, {0, 0, 0},
    {0, 0, 0},      {1, 1, 1}, {0, 0, -0.0F}, 0, 0};

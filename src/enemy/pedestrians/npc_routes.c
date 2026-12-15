#include "enemy/pedestrians/npc_routes.h"
#include "enemy/rates.h"
#include "draw/material.h"

TaskCallback npc_route_states[] = {
    npc_init_state,  npc_wait_spawn,   npc_walk_route,
    npc_idle_loop,   npc_idle_once,    npc_start_dodge,
    npc_dodge_slide, npc_recover_rise, npc_fallen_loop,
};
TaskCallback npc_alt_route_states[] = {
    npc_init_state,
    npc_wait_spawn,
    0,
    npc_idle_loop,
    0,
    npc_start_flee,
    npc_flee_fly,
    0,
    0,
};

RouteSettings npc_route_settings = {KMH(30), 10.0F, 170.0F,
                                    300.0F,  20.0F, 1.0F};

#define ACTION_SOUND(id) {0, id, 0}

RouteModel npc_route_models[] = {
    ACTION_SOUND(0),  ACTION_SOUND(1),   ACTION_SOUND(2),   ACTION_SOUND(3),
    ACTION_SOUND(4),  ACTION_SOUND(5),   ACTION_SOUND(0),   ACTION_SOUND(6),
    ACTION_SOUND(7),  ACTION_SOUND(8),   ACTION_SOUND(9),   ACTION_SOUND(10),
    ACTION_SOUND(11), ACTION_SOUND(6),   ACTION_SOUND(12),  ACTION_SOUND(13),
    ACTION_SOUND(2),  ACTION_SOUND(6),   ACTION_SOUND(7),   ACTION_SOUND(8),
    ACTION_SOUND(9),  ACTION_SOUND(14),  ACTION_SOUND(10),  ACTION_SOUND(11),
    ACTION_SOUND(0),  ACTION_SOUND(8),   ACTION_SOUND(23),  ACTION_SOUND(24),
    ACTION_SOUND(22), ACTION_SOUND(21),  ACTION_SOUND(25),  ACTION_SOUND(1),
    ACTION_SOUND(26), ACTION_SOUND(26),  ACTION_SOUND(4),   ACTION_SOUND(9),
    ACTION_SOUND(10), ACTION_SOUND(15),  ACTION_SOUND(12),  ACTION_SOUND(13),
    ACTION_SOUND(9),  ACTION_SOUND(6),   ACTION_SOUND(3),   ACTION_SOUND(-5),
    ACTION_SOUND(-5), ACTION_SOUND(-10), ACTION_SOUND(-11), ACTION_SOUND(1),
    ACTION_SOUND(3),  ACTION_SOUND(6),   ACTION_SOUND(10),  ACTION_SOUND(7),
    ACTION_SOUND(2),  ACTION_SOUND(21),  ACTION_SOUND(14),  ACTION_SOUND(16),
    ACTION_SOUND(13), ACTION_SOUND(26),  ACTION_SOUND(7),   ACTION_SOUND(9),
    ACTION_SOUND(12), ACTION_SOUND(6),   ACTION_SOUND(14),  ACTION_SOUND(0),
    ACTION_SOUND(12), ACTION_SOUND(2),   ACTION_SOUND(8),   ACTION_SOUND(3),
    ACTION_SOUND(10), ACTION_SOUND(4),   ACTION_SOUND(11),  ACTION_SOUND(6),
    ACTION_SOUND(13), ACTION_SOUND(5),   ACTION_SOUND(7),   ACTION_SOUND(1),
};

RouteMotion npc_route_motions[] = {
    {KMH(3)},
    {KMH(3)},
    {KMH(2)},
    {KMH(3)},
    {KMH(5)},
    {KMH(4)},
    {0},
    {0},
    {0},
    {0},
    {0, 18, FRAMES(300)},
    {0},
    {0, 20, FRAMES(300)},
    {0, 17, FRAMES(300)},
    {0},
    {0},
    {0},
    {0},
    {0},
    {0},
    {0},
    {0},
    {KMH(30)},
    {KMH(30)},
    {0},
    {0},
};

NinjaMaterial npc_route_shadow = {0};
NinjaMaterial npc_route_fade = {0};
NinjaMaterial npc_alt_route_fade = {0};

RouteOffset npc_visibility_offset = {{0, 8.5F, 0}, 0};

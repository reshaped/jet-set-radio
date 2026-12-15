#include "enemy/enemy_groups.h"

#include "enemy/sedan/states.h"

SedanState sedan_states[] = {
    sedan_start,         sedan_wait_for_activation,
    sedan_impact,        sedan_lift,
    sedan_brake,         sedan_detail_a,
    sedan_detail_b,      sedan_turned_a,
    sedan_turned_b,      sedan_finish_turn_a,
    sedan_finish_turn_b, sedan_blend_turn_a,
    sedan_blend_turn_b,  sedan_idle,
    sedan_begin_turn_a,  sedan_begin_turn_b,
    sedan_complete,      0,
};

BoundingSphere sedan_bounds = {{0, 5.6096F, -13.9448F}, 33};
EnemyDrive sedan_drive = DRIVE_SETTINGS;
Vec3 sedan_rear_offsets[] = {{-7.7F, 0, -25}, {7.7F, 0, -25}};

SedanState sedan_actions[] = {
    sedan_noop,        sedan_select_turn,  sedan_select_turn,
    sedan_select_turn, sedan_select_turn,  sedan_select_turn,
    sedan_select_turn, sedan_select_turn,  sedan_select_turn,
    sedan_steer_turn,  sedan_steer_turn,   sedan_leave_turn,
    sedan_phase_brake, sedan_enter_impact, sedan_enter_selected,
    sedan_stop,
};

Angles sedan_initial_point = {0};
Angles sedan_initial_offset = {0};
Vec3 sedan_initial_direction = {0};
Vec3 sedan_initial_contact = {0};

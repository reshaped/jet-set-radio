#include "stages/group.h"

TaskCallback stage_group_init[GROUP_COUNT] = {
    init_shibuya_stage, init_kogane_stage, init_benten_stage,
    init_final_stage,   init_bantam_stage, init_grind_square_stage,
    init_extra_stage};

TaskCallback stage_group_destroy[GROUP_COUNT] = {
    destroy_shibuya_stage, destroy_kogane_stage, destroy_benten_stage,
    destroy_final_stage,   destroy_bantam_stage, destroy_grind_square_stage,
    destroy_extra_stage};

TaskCallback stage_group_start[GROUP_COUNT] = {
    start_shibuya_stage, start_kogane_stage, start_benten_stage,
    start_final_stage,   start_bantam_stage, start_grind_square_stage,
    start_extra_stage};

TaskCallback stage_group_finish[GROUP_COUNT] = {
    finish_shibuya_stage, finish_kogane_stage, finish_benten_stage,
    finish_final_stage,   finish_bantam_stage, finish_grind_square_stage,
    finish_extra_stage};

StageUpdate stage_group_update[GROUP_COUNT] = {
    update_shibuya_stage, update_kogane_stage, update_benten_stage,
    update_final_stage,   update_bantam_stage, update_grind_square_stage,
    update_extra_stage};

TaskCallback stage_group_draw[GROUP_COUNT] = {
    draw_shibuya_stage, draw_kogane_stage, draw_benten_stage,
    draw_final_stage,   draw_bantam_stage, draw_grind_square_stage,
    draw_extra_stage};

CommandCallback stage_group_init_child[GROUP_COUNT] = {0};

CommandCallback stage_group_destroy_child[GROUP_COUNT] = {0};

CommandCallback stage_group_draw_child[GROUP_COUNT] = {
    draw_child_shibuya_stage, draw_child_kogane_stage,
    draw_child_benten_stage,  draw_child_final_stage,
    draw_child_bantam_stage,  draw_child_grind_square_stage,
    draw_child_extra_stage};

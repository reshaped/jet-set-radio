#pragma opt_common_subs off
#include "enemy/denki/denki.h"
#include "motion/angles.h"
#include "player/player_contact_motion.h"
#include "draw/ninja_state.h"
#include "motion/math.h"
#include "enemy/denki/child.h"
#include "draw/matrix.h"
#include "collision/contact.h"

void spawn_denki_wave(Vec3 *position, int yaw)
{
    Task *parent = find_task(TASK_HUD_ROOT);
    if (parent) {
        DenkiWave *wave = (DenkiWave *)create_task(
            parent, update_denki_wave, draw_denki_wave, init_denki_wave,
            destroy_denki_wave, sizeof(DenkiWave), allocate_effect_id(), 0);
        wave->position = *position;
        wave->rotation.z = 0;
        wave->rotation.x = 0;
        wave->rotation.y = yaw;
    }
}

void init_denki_wave(Task *task)
{
    DenkiWave *wave = (DenkiWave *)task;
    wave->state = DENKI_WAVE_START;
    wave->flags = 0;
    wave->motion = denki_extra_motions[0];
    wave->frame = 0;
    wave->body = create_body(16, 1, 0, &denki_wave_model);
    wave->segment = create_segment(task->id);
    wave->parts.textures = wave->names;
    wave->parts.count = DENKI_PART_TEXTURES;
    njMemCopy(wave->names, denki_part_texture->textures, sizeof(wave->names));
}

void destroy_denki_wave(Task *task)
{
    DenkiWave *wave = (DenkiWave *)task;
    free_segment(wave->segment);
    free_body(wave->body);
    free_effect_id(task->id);
}

void update_denki_wave(Task *task)
{
    DenkiWave *wave = (DenkiWave *)task;
    TextureName first;
    denki_wave_states[wave->state](task);
    if (wave->sound) {
        if (wave->sound->finished) {
            delete_task(&wave->sound->task);
            wave->sound = 0;
        } else {
            position_effect(wave->sound, &wave->position);
        }
    }
    first = wave->names[0];
    wave->names[0] = wave->names[1];
    wave->names[1] = wave->names[2];
    wave->names[2] = wave->names[3];
    wave->names[3] = wave->names[4];
    wave->names[4] = wave->names[5];
    wave->names[5] = wave->names[6];
    wave->names[6] = wave->names[7];
    wave->names[7] = wave->names[8];
    wave->names[8] = first;
    njPushMatrixEx();
    njTranslateEx(&wave->position);
    rotate_y(wave->rotation.y);
    rotate_x(-wave->rotation.x);
    rotate_z(-wave->rotation.z);
    task->flags |= TASK_MATRIX;
    njGetMatrix(MATRIX_ARG(task->matrix));
    if (wave->state <= DENKI_WAVE_FOLLOW_GROUND) {
        register_denki_wave_contacts(wave);
    }
    njPopMatrixEx();
}

#define DENKI_WAVE(task) ((DenkiWave *)(task))

void draw_denki_wave(Task *task)
{
    njControl3D(0);
    njSetTexture(&DENKI_WAVE(task)->parts);
    draw_motion(denki_extra_model, DENKI_WAVE(task)->motion,
                DENKI_WAVE(task)->frame, MESH_EASY);
    if (DENKI_WAVE(task)->flags & WAVE_HIT_PLAYER) {
        njPopMatrixEx();
        njPushMatrixEx();
        njTranslateEx(&DENKI_WAVE(task)->player_position_at_hit);
        njCnkEasyDrawObject(denki_part_models[0]);
        njCnkEasyDrawObject(denki_part_models[1]);
        njCnkEasyDrawObject(denki_part_models[2]);
        njPopMatrixEx();
        njPushMatrixEx();
    }
}

void denki_wave_start(Task *task)
{
    DenkiWave *wave = (DenkiWave *)task;
    wave->state = DENKI_WAVE_FOLLOW_GROUND;
}

void denki_wave_follow_ground(Task *task)
{
    DenkiWave *wave = (DenkiWave *)task;
    Player *player = (Player *)find_task(TASK_PLAYER);
    advance_motion(wave->motion, &wave->frame, 1, MOTION_LOOP);
    read_denki_wave_contacts(wave);
    offer_enemy_sound(&wave->position, ENEMY_SOUND_36_WAVE);
    if (wave->flags & WAVE_HIT_PLAYER) {
        wave->state = DENKI_WAVE_FINISH;
        wave->player_position_at_hit = player->position;
        wave->motion = denki_extra_motion_1;
        wave->frame = 0;
        player->speed = 0;
        player->grind_stance = !player->grind_stance;
        if (wave->sound) {
            delete_task(&wave->sound->task);
        }
        wave->sound =
            play_enemy_sound(task, &wave->position, DENKI_SFX_CONTACT);
    } else if (wave->flags & WAVE_LOST_GROUND) {
        wave->state = DENKI_WAVE_REMOVE;
    }
}

static inline void finish_denki_wave(DenkiWave *wave)
{
    if (advance_motion(wave->motion, &wave->frame, 1, MOTION_CLAMP)) {
        wave->state = DENKI_WAVE_REMOVE;
    }
}

void denki_wave_finish(Task *task)
{
    finish_denki_wave((DenkiWave *)task);
}

void denki_wave_remove(Task *task)
{
    delete_task(task);
}

void read_denki_wave_contacts(DenkiWave *wave)
{
    if (wave->ground) {
        SegmentHit *hit = wave->ground->data;
        Vec3 normal;
        wave->rotation.y = align_to_hit_edge(wave->ground->tag,
                                             wave->rotation.y + ANGLE_HALF_TURN,
                                             hit, &wave->position) -
                           ANGLE_HALF_TURN;
        njPushMatrixEx();
        njUnitMatrix(0);
        rotate_y(-wave->rotation.y);
        transform_vector(&hit->plane.normal, &normal);
        njPopMatrixEx();
        wave->rotation.x = -game_angle(normal.z, normal.y);
    } else {
        wave->flags |= WAVE_LOST_GROUND;
    }
    if (wave->hits) {
        wave->flags |= WAVE_HIT_PLAYER;
    }
}

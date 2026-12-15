#include "motion/vector.h"
#include "event/attract.h"
#include "task/factories.h"
#include "task/draw.h"
#include "sound/playback.h"
#include "enemy/enemy_sound.h"
#include "enemy/enemy_sound_slots.h"

enum GroupSound { GROUP_SOLO, GROUP_SMALL, GROUP_LARGE };

typedef struct {
    Task task;
    int mode;
    SoundEffect *group;
    SoundEffect *slots[ENEMY_SOUND_SLOTS];
} EnemySoundTask;

void update_enemy_sound_task(Task *);
void init_enemy_sound_task(Task *);
void destroy_enemy_sound_task(Task *);

void update_group_sound(EnemySoundTask *);
void update_enemy_sound_slots(EnemySoundTask *);

static float group_distance;
static Vec3 group_position;
static short near_count, far_count;
static float slot_distances[ENEMY_SOUND_SLOTS];
static Vec3 slot_points[ENEMY_SOUND_SLOTS];
static signed char slot_requests[ENEMY_SOUND_SLOTS];

Task *create_enemy_sound_task(Task *parent)
{
    return create_task(parent, update_enemy_sound_task, 0,
                       init_enemy_sound_task, destroy_enemy_sound_task,
                       sizeof(EnemySoundTask), TASK_ENEMY_SOUND, 0);
}

void offer_enemy_group_sound(Vec3 *position, int count)
{
    float distance = njDistanceP2P(&current_camera.position, position);
    if (distance < ENEMY_GROUP_NEAR_DISTANCE) {
        if (distance < group_distance) {
            group_distance = distance;
            group_position = *position;
        }
        near_count += count;
    } else if (!near_count && distance < group_distance) {
        group_distance = distance;
        group_position = *position;
        far_count = count;
    }
}

void offer_enemy_sound(Vec3 *position, int slot)
{
    float distance = njDistanceP2P(&current_camera.position, position);
    if (distance < slot_distances[slot]) {
        int component;

        slot_distances[slot] = distance;
        /* the store to slot_points[slot], spelled as an offset of 3 * slot
         * floats */
        component = slot * 2;
        component += slot;
        *(Vec3 *)((char *)slot_points + component * sizeof(float)) = *position;
        ++slot_requests[slot];
    }
}

void init_enemy_sound_task(Task *task)
{
    EnemySoundTask *sounds = (EnemySoundTask *)task;
    int i;

    sounds->group = 0;
    near_count = 0;
    far_count = 0;
    for (i = 0; i < ENEMY_SOUND_SLOTS; ++i) {
        sounds->slots[i] = 0;
        slot_requests[i] = 0;
    }
}

void destroy_enemy_sound_task(Task *task)
{
}

void update_enemy_sound_task(Task *task)
{
    update_group_sound((EnemySoundTask *)task);
    update_enemy_sound_slots((EnemySoundTask *)task);
}

static inline void play_group_sound(EnemySoundTask *sounds, int count)
{
    int mode;

    if (count == 1) {
        mode = GROUP_SOLO;
    } else if (count <= 3) {
        mode = GROUP_SMALL;
    } else {
        mode = GROUP_LARGE;
    }

    if (!sounds->group || mode != sounds->mode) {
        sounds->mode = mode;
        if (sounds->group) {
            delete_task(&sounds->group->task);
        }
        sounds->group = play_enemy_sound(&sounds->task, &group_position,
                                         ENEMY_SFX_MOVE_SOLO + mode);
    } else if (sounds->group->finished) {
        delete_task(&sounds->group->task);
        sounds->group = 0;
    } else {
        position_effect(sounds->group, &group_position);
    }
}

void update_group_sound(EnemySoundTask *sounds)
{
    if (sounds->group && sounds->group->finished) {
        delete_task(&sounds->group->task);
        sounds->group = 0;
    }
    if (near_count > 0) {
        play_group_sound(sounds, near_count);
    } else if (far_count > 0) {
        play_group_sound(sounds, far_count);
    } else if (sounds->group) {
        delete_task(&sounds->group->task);
        sounds->group = 0;
        sounds->mode = -1;
    }
    near_count = 0;
    far_count = 0;
    group_distance = ENEMY_AUDIBLE_DISTANCE;
}

/* offset steps through sounds->slots, enemy_sound_codes and slot_distances
 * together, as each element is 4 bytes. off the SH-4, where a pointer may be
 * wider, SLOT_EFFECT indexes sounds->slots by i instead */
#define SLOT_AT(type, array, offset) (*(type *)((char *)(array) + (offset)))
#if defined(__SH4__)
#define SLOT_EFFECT SLOT_AT(SoundEffect *, sounds->slots, offset)
#else
#define SLOT_EFFECT sounds->slots[i]
#endif
#define SLOT_CODE SLOT_AT(int, enemy_sound_codes, offset)

#pragma opt_common_subs off
#pragma opt_strength_reduction off
#pragma opt_propagation off
void update_enemy_sound_slots(EnemySoundTask *sounds)
{
    int i = 0;
    int offset, component;
    Vec3 *position;

    component = i * 2;
    component += i;
    position = (Vec3 *)((char *)slot_points + (component << 2));
    offset = 0;
    do {
        if (slot_requests[i] > 0) {
            if (!SLOT_EFFECT) {
                if (i == ENEMY_SOUND_TRIO) {
                    /* the trio's slot plays from bank 5, BANK_RIVAL */
                    SLOT_EFFECT = attract_playback
                                      ? 0
                                      : play_effect(0, &sounds->task, position,
                                                    5, SLOT_CODE, -1);
                } else {
                    SLOT_EFFECT =
                        play_enemy_sound(&sounds->task, position, SLOT_CODE);
                }
            } else if (SLOT_EFFECT->finished) {
                delete_task(&SLOT_EFFECT->task);
                SLOT_EFFECT = 0;
            } else {
                position_effect(SLOT_EFFECT, position);
            }
            slot_requests[i] = 0;
        } else if (SLOT_EFFECT) {
            delete_task(&SLOT_EFFECT->task);
            SLOT_EFFECT = 0;
        }
        SLOT_AT(float, slot_distances, offset) = ENEMY_AUDIBLE_DISTANCE;
        ++i;
        offset += sizeof(enemy_sound_codes[0]);
        ++position;
    } while (i < ENEMY_SOUND_SLOTS);
}

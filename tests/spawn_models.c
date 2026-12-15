#include <assert.h>
#include "stages/spawn_tables.h"

static Model near_model, far_model;
static CollisionModel group, body;
static TextureList textures;
static KeyMotion animation;
static FollowShape volume;
static FollowShape other_volume;

/* the model slot and the motion slot differ in each stage's tables. a spawn
 * that swaps the two IDs fails the create_stage_spawn stub's checks */
#define MODEL_TABLES(prefix, model_count, motion_count, model_slot,            \
                     motion_slot)                                              \
    Model *prefix##_models[model_count] = {[model_slot] = &near_model};        \
    Model *prefix##_alt_models[model_count] = {[model_slot] = &far_model};     \
    TextureList *prefix##_textures[model_count] = {[model_slot] = &textures};  \
    CollisionModel *prefix##_collision[model_count] = {[model_slot] = &group}; \
    CollisionModel *prefix##_alt_collision[model_count] = {[model_slot] =      \
                                                               &body};         \
    KeyMotion *prefix##_motions[motion_count] = {[motion_slot] = &animation}

MODEL_TABLES(stage1_group6, 9, 8, 8, 7);
FollowShape *stage1_group6_volumes[9] = {[8] = &other_volume};
int stage1_group6_sounds[9] = {[8] = 257};

Model *stage2_group5_models[2] = {[1] = &near_model};
TextureList *stage2_group5_textures[2] = {[1] = &textures};
CollisionModel *stage2_group5_collision[2] = {[1] = &body};
KeyMotion *stage2_group5_motions[15] = {[14] = &animation};

MODEL_TABLES(stage3_group6, 12, 4, 11, 3);
FollowShape *stage3_group6_volumes[12] = {[11] = &volume};
signed char stage3_group6_sounds[12] = {[11] = -3};

MODEL_TABLES(stage5_group5, 16, 2, 15, 1);
FollowShape *stage5_group5_volumes[16] = {[15] = &volume};
signed char stage5_group5_sounds[16] = {[15] = -5};

MODEL_TABLES(stage6_group4, 16, 16, 13, 15);
FollowShape *stage6_group4_volumes[16] = {[13] = &other_volume};
signed char stage6_group4_sounds[16] = {[13] = -6};

static StageSpawn spawn;
static int calls, stage;

Task *create_stage_spawn(Model *model, Model *far, KeyMotion *motion,
                         TextureList *list, CollisionModel *collision,
                         CollisionModel *alt, const FollowShape *data,
                         int sound, int angle, int pulse, StageSpawn *event,
                         float range)
{
    assert(event == &spawn && angle == 0x1b05 && range == 102);
    assert(model == &near_model && motion == &animation && list == &textures);
    assert(alt == &body && pulse == (stage >= 3));
    if (stage == 2) {
        assert(far == model && !collision && !data && sound == 1);
    } else {
        assert(far == &far_model && collision == &group);
        assert(sound == (stage == 1 ? 257 : -stage));
        if (stage == 1 || stage == 6) {
            assert(data == &other_volume);
        } else {
            assert(data == &volume);
        }
    }
    ++calls;
    return 0;
}

static void check(int number, StageSpawnCallback callback, int model,
                  int motion)
{
    stage = number;
    spawn.model = model;
    spawn.motion = motion;
    calls = 0;
    callback(&spawn);
    assert(calls == 1);
}

int main(void)
{
    check(1, spawn_stage1_model, 8, 7);
    spawn.model = 9;
    spawn_stage1_model(&spawn);
    spawn.model = -1;
    spawn_stage1_model(&spawn);
    assert(calls == 1);
    check(2, spawn_stage2_model, 1, 14);
    check(3, spawn_stage3_model, 11, 3);
    check(5, spawn_stage5_model, 15, 1);
    check(6, spawn_stage6_model, 13, 15);
    return 0;
}

#include <assert.h>
#include <math.h>
#include "enemy/turban/turban.h"
#include "enemy/enemy_sound_slots.h"

static JointPoints joints;
JointPoints *turban_joints = &joints;
static Turban enemy;
static Model model;
static Motion pose;
static Vec3 root, tip, sound_position;
static int sounds, normalizations, depth;
static float translation;

int motion_points(Model *object, Motion *motion, float frame,
                  JointPoints **targets)
{
    assert(object == &model && motion == &pose && frame == 0);
    assert(*targets == &joints && joints.dst == enemy.joint_points);
    joints.dst[0] = root;
    joints.dst[1] = tip;
    return 0;
}

void aim_toward_vector(Angles *angles, Vec3 *dir, int limit)
{
    assert(limit == 0x8000 && dir->y == tip.y - root.y);
    *angles = (Angles){0};
}

void njAddVector(Vec3 *a, Vec3 *b)
{
    a->x += b->x;
    a->y += b->y;
    a->z += b->z;
}
void njSubVector(Vec3 *a, Vec3 *b)
{
    a->x -= b->x;
    a->y -= b->y;
    a->z -= b->z;
}
float game_sqrt(float x)
{
    return sqrtf(x);
}

float njUnitVector(Vec3 *p)
{
    float len = sqrtf(p->x * p->x + p->y * p->y + p->z * p->z);
    assert(len > 0);
    ++normalizations;
    p->x /= len;
    p->y /= len;
    p->z /= len;
    return len;
}

int njPushMatrixEx(void)
{
    ++depth;
    return 1;
}
int njPopMatrixEx(void)
{
    --depth;
    return 1;
}
void njSetMatrix(float dest[4][4], float src[4][4])
{
    assert(!dest && src == enemy.task.matrix && depth == 1);
    translation = src[3][0];
}

void transform_point(Vec3 *point, Vec3 *world)
{
    assert(depth == 1);
    *world = *point;
    world->x += translation;
}

void offer_enemy_sound(Vec3 *position, int slot)
{
    assert(slot == 10 && !depth);
    ++sounds;
    sound_position = *position;
}

int main(void)
{
    int i;

    /* with trail_length 0, every sample stacks on the root joint.
     * trail_velocity has 22 entries to trail's 20, and all 22 still shift up
     * one */
    enemy = (Turban){.model = &model, .pose = &pose};
    root = tip = (Vec3){3, 2, 1};
    enemy.trail[0].x = 1;
    for (i = 0; i < 21; ++i) {
        enemy.trail_velocity[i].z = i + 1;
    }
    update_turban_trail(&enemy);
    assert(enemy.previous_trail[0].x == 1 && enemy.trail_velocity[0].x == 2);
    for (i = 1; i < 22; ++i) {
        assert(enemy.trail_velocity[i].z == i);
    }
    for (i = 1; i < 20; ++i) {
        assert(enemy.trail[i].x == 3 && enemy.previous_trail[i].z == 1);
    }
    assert(!sounds && !normalizations);

    /* update_turban_trail tests the step's x three times and never its y or
     * z. it normalizes the step between two samples only where x is nonzero.
     * with a tip straight below the root, no step is normalized. each sample
     * stays where its bounce off y = 0 left it */
    enemy = (Turban){.model = &model, .pose = &pose};
    root = (Vec3){0};
    tip = (Vec3){0, -4, 0};
    enemy.trail_length = 2;
    update_turban_trail(&enemy);
    assert(!sounds && !normalizations);
    assert(enemy.trail[1].y == 1.5F && enemy.trail_velocity[1].y == 1.5F);
    assert(fabsf(enemy.trail_intensity[1] - 0.3F) < 0.00001F);

    /* the sound comes from the sample with the highest intensity among those
     * whose index is below trail_length. each intensity competes before it is
     * clamped to 1. sample 2 reaches 3.6 against sample 1's 1.8. sample 3 would
     * reach 5.4, but its index is not below trail_length */
    enemy = (Turban){.model = &model, .pose = &pose};
    tip = root;
    enemy.trail_length = 3;
    enemy.task.matrix[3][0] = 5.0F;
    for (i = 1; i < 20; ++i) {
        enemy.trail[i].x = i * 12.0F;
    }
    update_turban_trail(&enemy);
    assert(normalizations == 19 && sounds == 1 && sound_position.x == 11.0F);
    assert(enemy.trail[2].x == 6.0F && enemy.previous_trail[2].x == 24.0F);
    assert(enemy.trail_velocity[2].x == -18.0F);
    assert(enemy.trail_intensity[1] == 1 && enemy.trail_intensity[2] == 1);
    assert(enemy.trail_intensity[3] == 0 && !depth);
    return 0;
}

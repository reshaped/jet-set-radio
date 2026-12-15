/* each sample i past trail[0] steps by a mix of the last update's steps.
 * it takes 0.7 of the previous sample's step, 0.2 of its own and 0.1 of the
 * next sample's. half the span from joint_points[0] to joint_points[1] adds
 * to that step. BOUNCE turns back a step that would end below y 0. sample i
 * then moves to SAMPLE_SPACING from sample i - 1, toward where the step took
 * it. a sample whose stepped x is sample i - 1's stays where the step took
 * it */
#pragma opt_propagation off
#pragma opt_common_subs off
#include "motion/aim.h"
#include "motion/angles.h"
#include "motion/math.h"
#include "motion/vector.h"
#include "enemy/turban/turban.h"
#include "draw/matrix.h"
#include "system/member_offset.h"
#include "enemy/enemy_sound_slots.h"

/* the distance between neighboring samples */
#define SAMPLE_SPACING 3.0F

/* where a step would end below y 0, the sample's y becomes -BOUNCE times
 * the step's y */
#define BOUNCE 0.75F

/* the byte offset of trail[index] from trail[0], index * sizeof(Vec3) */
#define VECTOR_OFFSET(index)                                                   \
    ((((index) << 1) + (unsigned)(index)) * sizeof(float))
#ifdef __MWERKS__
#define AT(type, field, bytes) (*(type *)((char *)&enemy->field + (bytes)))
#define TRAIL(bytes) AT(Vec3, trail[0], bytes)
#define HISTORY(bytes) AT(Vec3, previous_trail[0], bytes)
#define SPEED(bytes) AT(Vec3, trail_velocity[0], bytes)
#define INTENSITY AT(float, trail_intensity[0], intensity_offset)
#define COMPONENT(k, axis) AT(float, trail_velocity[k].axis, stride)
#define LAST_SPEED AT(Vec3, previous_trail[TURBAN_TRAIL_POINTS - 1], offset)
#define LAST_X AT(float, joint_points[1].y, stride)
#define LAST_Y AT(float, joint_points[1].z, stride)
#define CURRENT_POINT (((Turban *)cursor)->trail)
#define LAST_POINT (((Turban *)((char *)enemy + VECTOR_OFFSET(i - 1)))->trail)
#else
#define TRAIL(bytes) enemy->trail[(bytes) / sizeof(Vec3)]
#define HISTORY(bytes) enemy->previous_trail[(bytes) / sizeof(Vec3)]
#define SPEED(bytes) enemy->trail_velocity[(bytes) / sizeof(Vec3)]
#define INTENSITY enemy->trail_intensity[intensity_offset / sizeof(float)]
#define COMPONENT(k, axis) enemy->trail_velocity[i + (k)].axis
#define LAST_SPEED enemy->trail_velocity[i - 1]
#define LAST_X enemy->trail[i - 1].x
#define LAST_Y enemy->trail[i - 1].y
#define CURRENT_POINT ((Vec3 *)(cursor + MEMBER_OFFSET(Turban, trail)))
#define LAST_POINT (&enemy->trail[i - 1])
#endif

#define LAST_Z (*(float *)((char *)enemy + previous_z + stride))
#define FILTER(axis)                                                           \
    (COMPONENT(0, axis) * 0.7F + COMPONENT(1, axis) * 0.2F +                   \
     COMPONENT(2, axis) * 0.1F)

void update_turban_trail(Turban *enemy)
{
    Angles angles;
    Vec3 loudest, direction, velocity, position, world;
    float best = 1.0F;
    float dx, dy, dz;
    unsigned offset, i, previous_z_base, stride;
    char *cursor;
    unsigned intensity_offset;
    Vec3 *point;

    offset = MEMBER_OFFSET(Turban, joint_points);
    turban_joints->dst = (Vec3 *)((char *)enemy + offset);
    motion_points(enemy->model, enemy->pose, 0, &turban_joints);
    direction = enemy->joint_points[1];
    njSubVector(&direction, &enemy->joint_points[0]);
    dx = direction.x * 0.5F;
    dy = direction.y * 0.5F;
    dz = direction.z * 0.5F;
    aim_toward_vector(&angles, &direction, ANGLE_HALF_TURN);

    offset = (TURBAN_TRAIL_POINTS + 1) * sizeof(Vec3);
    i = TURBAN_TRAIL_POINTS + 1;
    do {
        SPEED(offset) = LAST_SPEED;
        --i;
        offset -= sizeof(Vec3);
    } while (i);
    enemy->previous_trail[0] = enemy->trail[0];
    enemy->trail_velocity[0] = enemy->joint_points[0];
    njSubVector(&enemy->trail_velocity[0], &enemy->trail[0]);
    enemy->trail[0] = enemy->joint_points[0];

    if (!enemy->trail_length) {
        offset = (TURBAN_TRAIL_POINTS - 1) * sizeof(Vec3);
        i = TURBAN_TRAIL_POINTS - 1;
        do {
            TRAIL(offset) = enemy->trail[0];
            HISTORY(offset) = TRAIL(offset);
            --i;
            offset -= sizeof(Vec3);
        } while (i);
        return;
    }

    previous_z_base = MEMBER_OFFSET(Turban, trail[0].z) - sizeof(Vec3);
    i = 1;
    cursor = (char *)enemy + VECTOR_OFFSET(i);
    stride = sizeof(Vec3);
    intensity_offset = sizeof(float);
    do {
        unsigned previous_z;
        point = CURRENT_POINT;
        HISTORY(stride) = TRAIL(stride);
        velocity.x = FILTER(x) + dx;
        velocity.y = FILTER(y) + dy;
        velocity.z = FILTER(z) + dz;
        position = velocity;
        njAddVector(&position, point);
        if (position.y < 0.0F) {
            position.y = -velocity.y * BOUNCE;
        }

        velocity = position;
        njSubVector(&velocity, LAST_POINT);
        /* @bug the test reads velocity.x three times, so a step with x
         * exactly 0 skips the spacing whatever its y and z */
        if (velocity.x != 0.0F && velocity.x != 0.0F && velocity.x != 0.0F) {
            njUnitVector(&velocity);
            previous_z = previous_z_base;
            position.x = LAST_X + velocity.x * SAMPLE_SPACING;
            position.y = LAST_Y + velocity.y * SAMPLE_SPACING;
            position.z = LAST_Z + velocity.z * SAMPLE_SPACING;
        } else {
            TRAIL(stride) = enemy->trail[0];
        }

        velocity = position;
        njSubVector(&velocity, point);
        SPEED(stride) = velocity;
        TRAIL(stride) = position;
        if (i < (unsigned)enemy->trail_length) {
            velocity.x *= velocity.x;
            velocity.y *= velocity.y;
            velocity.z *= velocity.z;
            INTENSITY = game_sqrt(velocity.x + velocity.y + velocity.z) /
                        TURBAN_TRAIL_FULL_STEP;
            if (INTENSITY > best) {
                best = INTENSITY;
                loudest = position;
            }
            if (INTENSITY > 1.0F) {
                INTENSITY = 1.0F;
            }
        }
        ++i;
        stride += sizeof(Vec3);
        cursor += sizeof(Vec3);
        intensity_offset += sizeof(float);
    } while (i < TURBAN_TRAIL_POINTS);
    /* the sound comes from the sample below trail_length that stepped
     * farthest, once that step passes TURBAN_TRAIL_FULL_STEP */
    if (best > 1.0F) {
        njPushMatrixEx();
        /* task.matrix is still the last update's: update_turban stores this
         * update's once the trail has moved */
        njSetMatrix(0, MATRIX_ARG(enemy->task.matrix));
        transform_point(&loudest, &world);
        njPopMatrixEx();
        offer_enemy_sound(&world, ENEMY_SOUND_34_TRAIL);
    }
}

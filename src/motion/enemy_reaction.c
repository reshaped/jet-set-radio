#include "motion/enemy_reaction.h"
#include "effect/player_effect_assets.h"
#include "draw/ninja_state.h"
#include "motion/aim.h"
#include "motion/angles.h"
#include "motion/enemy_view.h"
#include "motion/math.h"
#include "motion/vector.h"
#include "draw/matrix.h"
#include "motion/motion.h"
#include "player/player.h"
#include "stages/stage_targets.h"
#ifdef NONMATCHING
#include "midpoint.h"
#endif

#define HIT_RESPONSE_SCALE 0.7F

Vec3 enemy_hit_response(PairHit *hit, float own_weight)
{
    Vec3 position = hit->position;
    Vec3 other = hit->other_position;
    Vec3 direction, movement, response;
    float speed =
        hit->speed * own_weight + hit->other_speed * (1.0F - own_weight);

    direction.x = position.x - other.x;
    direction.y = 0.0F;
    direction.z = position.z - other.z;
    /* parts that share x and z leave no direction to push along */
    if (direction.x == 0.0F && direction.z == 0.0F) {
        movement.x = hit->previous.x - position.x;
        movement.y = hit->previous.y - position.y;
        movement.z = hit->previous.z - position.z;
        return movement;
    }

    njUnitVector(&direction);
    movement.x = position.x - hit->previous.x;
    movement.z = position.z - hit->previous.z;
    direction.x *= speed;
    direction.z *= speed;
    response.x = (movement.x + direction.x) * HIT_RESPONSE_SCALE;
    response.y = 0.0F;
    response.z = (movement.z + direction.z) * HIT_RESPONSE_SCALE;
    return response;
}

void turn_perpendicular(Vec3 *normal, Angles *angles, int toward_facing)
{
    Vec3 direction;
    int vertical = 0;
    int facing, yaw;
    int turn = toward_facing ? ANGLE_QUARTER_TURN : -ANGLE_QUARTER_TURN;

    angles_to_vector(angles, &direction);
    if (direction.z == 0.0F && direction.x == 0.0F) {
        vertical = 1;
    } else {
        facing = game_angle(direction.x, direction.z);
    }
    if (normal->z == 0.0F && normal->x == 0.0F) {
        vertical = 1;
    } else {
        yaw = game_angle(normal->x, normal->z);
    }

    if (vertical) {
        angles->y += turn;
    } else {
        if (signed_angle_difference(yaw, facing) >= 0) {
            yaw += turn;
        } else {
            yaw -= turn;
        }
        angles->y = yaw;
    }
}

int effect_target_started(TargetState *target)
{
    if (!target) {
        return 0;
    }
    if (!target->progress && !target->completed) {
        return 0;
    }
    return 1;
}

int draw_target_effect(TargetState *target, float *frame)
{
    if (!target) {
        return 0;
    }
    if (target->completed) {
        return 1;
    }
    njPushMatrixEx();
    njTranslateEx(&target->object->marker);
    njUnitRotPortion(0);
    scale_matrix(1.0F, -1.0F, -1.0F);
    njScaleEx(&target->object->scale);
    draw_motion(player_effect_models[2], player_effect_motions[2], *frame,
                MESH_SIMPLE);
#ifdef NONMATCHING
    /* the port can draw at a tick's midpoint too. only the tick's own draw
     * steps *frame */
    if (!port_is_midpoint()) {
        advance_motion(player_effect_motions[2], frame, 1.0F, MOTION_LOOP);
    }
#else
    advance_motion(player_effect_motions[2], frame, 1.0F, MOTION_LOOP);
#endif
    njPopMatrixEx();
    return target->progress != 0;
}

void face_effect_target(TargetState *target, int *yaw, Vec3 *position)
{
    Vec3 delta;
    /* @bug angles starts unset in the original. aim_toward_vector writes
     * nothing for a delta under 0.1 on both x and z. *yaw then gets whatever
     * angles.y held. the port starts angles at zero */
#ifdef NONMATCHING
    Angles angles = {0, 0, 0};
#else
    Angles angles;
#endif
    if (!target) {
        return;
    }
    delta = target->center;
    njSubVector(&delta, position);
    aim_toward_vector(&angles, &delta, ANGLE_HALF_TURN);
    *yaw = angles.y;
}

/* common subexpression elimination is off for draw_directed_motion alone.
 * the one expression the function repeats is ANGLE_HALF_TURN */
#pragma opt_common_subs off
void draw_directed_motion(Model *model, Motion *motion, Vec3 *points,
                          float frame)
{
    Vec3 delta;
    /* @bug angles starts unset in the original, as in face_effect_target.
     * points under 0.1 apart on both x and z draw at whatever angles held */
#ifdef NONMATCHING
    Angles angles = {0, 0, 0};
#else
    Angles angles;
#endif
    if (!motion) {
        return;
    }
    delta = points[0];
    njSubVector(&delta, &points[1]);
    aim_toward_vector(&angles, &delta, ANGLE_HALF_TURN);
    njPushMatrixEx();
    njUnitMatrix(0);
    njTranslateEx(points);
    rotate_y(angles.y);
    rotate_x(-angles.x);
    rotate_z(ANGLE_HALF_TURN);
    njControl3D(0);
    draw_motion(model, motion, frame, MESH_EASY);
    njPopMatrixEx();
}

#pragma opt_common_subs on
int enemy_can_target_player(void)
{
    Player *player = (Player *)find_task(TASK_PLAYER);
    if (!player) {
        return 0;
    }
    switch (player->state) {
    case PLAYER_STATE_AIR:
        if (!player->air_trick_active) {
            return 1;
        }
        /* fall through */
    case PLAYER_STATE_GRIND:
    case PLAYER_STATE_WALL_RIDE:
    case PLAYER_STATE_HIT:
    case PLAYER_STATE_KNOCKDOWN:
    case PLAYER_STATE_STAGE_CLEAR:
    case PLAYER_STATE_FINISH:
        return 0;
    default:
        return 1;
    }
}

int enemy_ignores_hit_tag(int tag)
{
    switch (tag) {
    case 1:
    case 4:
    case 18:
    case 29:
        return 1;
    default:
        return 0;
    }
}

#include <assert.h>
#include "player/player.h"
#include "collision/body_model.h"
#include "stages/stage_targets.h"
#include "motion/angles.h"

void update_player_points(Player *);

int player_probe_indices[3] = {PLAYER_POINT_PROBE_A, PLAYER_POINT_PROBE_B,
                               PLAYER_POINT_PROBE_C};

static Player skater;
static Model model;
static Motion pose;
static CollisionBody body;
static TargetState target;
static Hit contact;
static int with_target;

static enum {
    START,
    TRANSLATE,
    ROTATE_X,
    ROTATE_Z,
    ROTATE_Y,
    UPPER_POINT,
    BODY,
    TARGET_TRANSFORM,
    TARGET_UPDATE,
    JOINT_PUSH,
    IDENTITY,
    JOINTS,
    JOINT_POP,
    PLAYER_POP,
    GROUND,
    DONE
} step;

static void check_point(Vec3 v, float x, float y, float z)
{
    assert(v.x == x && v.y == y && v.z == z);
}

int njPushMatrixEx(void)
{
    assert(step == START || step == JOINT_PUSH);
    step = step == START ? TRANSLATE : IDENTITY;
    return 1;
}

void njTranslateEx(Vec3 *position)
{
    assert(step == TRANSLATE && position == &skater.position);
    check_point(*position, 7, -3, 12);
    step = ROTATE_X;
}

void rotate_x(int angle)
{
    assert(step == ROTATE_X && angle == 0x1234);
    step = ROTATE_Z;
}

void rotate_z(int angle)
{
    assert(step == ROTATE_Z && angle == -0x303);
    step = ROTATE_Y;
}

void rotate_y(int angle)
{
    assert(step == ROTATE_Y && angle == skater.body_angles.y + ANGLE_HALF_TURN);
    step = UPPER_POINT;
}

void transform_point(Vec3 *offset, Vec3 *out)
{
    assert(step == UPPER_POINT && out == &skater.upper_position);
    check_point(*offset, 0, 10, 0);
    *out = (Vec3){11, 5, 8};
    step = BODY;
}

void register_body_motion(CollisionBody *b, Motion *motion, float frame,
                          Hit **hits, int id, Vec3 *points)
{
    int i;
    assert(step == BODY && b == &body && motion == &pose && frame == 0);
    assert(hits == &skater.body_hits && id == TASK_PLAYER + with_target &&
           points == skater.points);
    check_point(skater.upper_position, 11, 5, 8);
    *hits = &contact;
    for (i = 0; i < PLAYER_POINT_COUNT; ++i) {
        float x = 100 * with_target + i;
        points[i] = (Vec3){x, x + 0.25F, -x - 0.5F};
    }
    step = with_target ? TARGET_TRANSFORM : JOINT_PUSH;
}

void transform_target(TargetState *state)
{
    assert(step == TARGET_TRANSFORM && state == &target &&
           skater.body_hits == &contact);
    step = TARGET_UPDATE;
}

void update_target_instance(TargetState *state, int *hit)
{
    assert(step == TARGET_UPDATE && state == &target && !hit);
    step = JOINT_PUSH;
}

void njUnitMatrix(float matrix[4][4])
{
    assert(step == IDENTITY && !matrix);
    step = JOINTS;
}

int motion_matrices(Model *object, Motion *motion, float frame,
                    JointMatrix *joints)
{
    int r, c;
    assert(step == JOINTS && object == &model && motion == &pose && frame == 0);
    assert(joints[0].joint == 11 && joints[0].matrix == skater.joint_matrix);
    assert(joints[1].joint == -1 && !joints[1].matrix);
    for (r = 0; r < 4; ++r) {
        for (c = 0; c < 4; ++c) {
            joints[0].matrix[r][c] = 1 + 4 * r + c + 16 * with_target;
        }
    }
    step = JOINT_POP;
    return with_target;
}

int njPopMatrixEx(void)
{
    assert(step == JOINT_POP || step == PLAYER_POP);
    step = step == JOINT_POP ? PLAYER_POP : GROUND;
    return 1;
}

void register_player_water_probe(Player *player)
{
    int i;
    assert(step == GROUND && player == &skater &&
           player->body_hits == &contact);
    for (i = 0; i < 3; ++i) {
        float x = 100 * with_target + player_probe_indices[i];
        check_point(player->probes[i], x, x + 0.25F, -x - 0.5F);
    }
    step = DONE;
}

static void run_update(int targeted)
{
    int r, c;
    with_target = targeted;
    skater.task.id = TASK_PLAYER + targeted;
    skater.stage_target = targeted ? &target : 0;
    skater.body_hits = 0;
    step = START;
    update_player_points(&skater);
    assert(step == DONE && skater.body_hits == &contact);
    for (r = 0; r < 4; ++r) {
        for (c = 0; c < 4; ++c) {
            assert(skater.joint_matrix[r][c] == 1 + 4 * r + c + 16 * targeted);
        }
    }
}

int main(void)
{
    skater.position = (Vec3){7, -3, 12};
    skater.body_angles = (Angles){0x1234, -0x222, -0x303};
    skater.body = &body;
    skater.model = &model;
    skater.current_pose = &pose;
    run_update(0);
    check_point(skater.probes[0], 23, 23.25F, -23.5F);
    check_point(skater.probes[2], 25, 25.25F, -25.5F);

    /* these probes take the last of the 30 points, then the first, then one
     * between. copying any three neighboring points instead would fail */
    player_probe_indices[0] = PLAYER_POINT_COUNT - 1;
    player_probe_indices[1] = 0;
    player_probe_indices[2] = 17;
    skater.body_angles.y = 0x9234;
    run_update(1);
    check_point(skater.probes[0], 129, 129.25F, -129.5F);
    check_point(skater.probes[1], 100, 100.25F, -100.5F);
    check_point(skater.probes[2], 117, 117.25F, -117.5F);
    return 0;
}

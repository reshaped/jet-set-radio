#include <assert.h>
#include "enemy/helicopter/helicopter.h"
#include "enemy/enemy_history_effect.h"
#include "object/route_guide.h"

void helicopter_fire(Helicopter *);

int route_guide_active, enemy_marker_requested,
    enemy_marker_animation_requested;
unsigned enemy_history_index;
Vec3 enemy_player_history[PLAYER_HISTORY];

static Helicopter helicopter;
static EnemyTask owner;
static EnemyActionTiming timing;
static Player player;
static SoundEffect sound;
static Motion detail;
static int checks, lookups, can_target, effects, mode, deleted, blocked;

void delete_task(Task *task)
{
    assert(task == &sound.task && helicopter.extra_sound == &sound);
    ++deleted;
}
int advance_motion(Motion *motion, float *frame, float speed, int clamp)
{
    assert(motion == &detail && frame == &helicopter.detail_frame &&
           speed == 1 && clamp == MOTION_CLAMP);
    *frame += speed;
    return *frame >= 2;
}
int enemy_can_target_player(void)
{
    ++checks;
    return can_target;
}
Task *find_task(int id)
{
    assert(id == TASK_PLAYER);
    ++lookups;
    return &player.task;
}
/* only the probe reports through result whether the shot is blocked */
void create_enemy_beam_effect(Vec3 *origin, Vec3 *target, int kind,
                              unsigned type, int *result)
{
    assert(origin == &helicopter.origin &&
           target == &enemy_player_history[enemy_history_index]);
    assert(type == 24 && kind >= BEAM_GROUND && kind <= BEAM_PROBE);
    if (kind == BEAM_PROBE) {
        assert(result == &helicopter.blocked);
        *result = blocked;
    } else {
        assert(!result);
    }
    ++effects;
    mode = kind;
}

static void step(void)
{
    enemy_marker_requested = enemy_marker_animation_requested = 0;
    helicopter_fire(&helicopter);
    assert(enemy_marker_requested == 1);
}

int main(void)
{
    helicopter.enemy = &owner;
    helicopter.timing = &timing;
    timing.interval = 20;
    timing.warning_ticks = 5;
    timing.repeat_ticks = 3;
    helicopter.count = 2;
    helicopter.interval = 7;
    helicopter.detail_action = HELICOPTER_DETAIL_FIRE;
    helicopter.extra_sound = &sound;
    helicopter.detail = &detail;
    enemy_history_index = PLAYER_HISTORY - 1;
    owner.type = 24;
    /* ENEMY_PLAYER_CONTACT is a flag helicopter_fire must keep */
    owner.flags = ENEMY_PLAYER_CONTACT;

    /* on the second tick the countdown reaches warning_ticks. the probe
     * there marks the aim pending and started, and the detail motion ends */
    step();
    assert(helicopter.interval == 6 && helicopter.detail_frame == 1 &&
           helicopter.detail == &detail && !effects);
    step();
    assert(helicopter.interval == 5 && helicopter.detail_frame == 2 &&
           !helicopter.detail);
    assert(effects == 1 && mode == BEAM_PROBE &&
           owner.flags ==
               (ENEMY_AIM_PENDING | ENEMY_AIM_STARTED | ENEMY_PLAYER_CONTACT));
    /* a pending aim looks up the skater each tick. a clear shot requests the
     * marker animation, and a boost while skating drops the aim */
    can_target = 1;
    step();
    assert(lookups == 1 && checks == 1 &&
           enemy_marker_animation_requested == 1);
    player.state = PLAYER_STATE_SKATE;
    player.boost_timer = 1;
    step();
    assert(lookups == 2 && checks == 2 && !enemy_marker_animation_requested &&
           owner.flags == (ENEMY_AIM_STARTED | ENEMY_PLAYER_CONTACT));
    step();
    assert(lookups == 2 && checks == 2 && effects == 1 &&
           helicopter.interval == 2);
    /* without a pending aim the shot hits the ground, and the burst waits 3
     * ticks to fire again */
    helicopter.interval = 1;
    enemy_history_index = 0;
    step();
    assert(effects == 2 && mode == BEAM_GROUND && helicopter.interval == 3 &&
           helicopter.count == 1 && !deleted);
    /* with the aim pending the last shot is a hit, and the burst ends */
    owner.flags |= ENEMY_AIM_PENDING;
    helicopter.interval = 1;
    step();
    assert(effects == 3 && mode == BEAM_HIT && !helicopter.count &&
           helicopter.detail_action == HELICOPTER_DETAIL_WAIT);
    assert(helicopter.interval == 20 && !helicopter.extra_sound &&
           deleted == 1);

    /* a blocked probe drops the aim on the next tick, before
     * enemy_can_target_player is asked */
    owner.flags = 0;
    helicopter.interval = 6;
    blocked = 1;
    step();
    assert(mode == BEAM_PROBE && helicopter.blocked && effects == 4 &&
           owner.flags == (ENEMY_AIM_PENDING | ENEMY_AIM_STARTED));
    step();
    assert(lookups == 3 && checks == 2 && owner.flags == ENEMY_AIM_STARTED &&
           !enemy_marker_animation_requested);
    /* the aim also drops when enemy_can_target_player says no */
    owner.flags |= ENEMY_AIM_PENDING;
    helicopter.blocked = 0;
    can_target = 0;
    player.state = PLAYER_STATE_IDLE;
    step();
    assert(lookups == 4 && checks == 3 && owner.flags == ENEMY_AIM_STARTED &&
           !enemy_marker_animation_requested);

    /* an active route guide ends the burst at once without firing */
    route_guide_active = 1;
    helicopter.interval = 1;
    helicopter.count = 3;
    helicopter.detail_action = HELICOPTER_DETAIL_FIRE;
    helicopter.extra_sound = &sound;
    step();
    assert(helicopter.interval == 20 && helicopter.count == 3 &&
           helicopter.detail_action == HELICOPTER_DETAIL_WAIT);
    assert(!helicopter.extra_sound && deleted == 2 && effects == 4);
    step();
    assert(deleted == 2 && effects == 4);
    return 0;
}

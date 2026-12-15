#include <assert.h>
#include "enemy/onishima/onishima.h"
#include "enemy/squad/member_history_effect.h"

void onishima_fire(Task *);

/* owner.flags once onishima_fire has run with the attack requested */
#define ATTACKING (ENEMY_ATTACK_REQUEST | ONISHIMA_ATTACK_ACTIVE)

EnemyActionTiming onishima_timing;
int enemy_marker_requested, enemy_marker_animation_requested, player_region;
unsigned enemy_history_index = 29;
Vec3 enemy_player_history[30];

static Onishima actor;
static EnemyTask owner;
static EnemyMovement movement;
static Player player;
static SoundEffect sound;
static float distance, previous_y;
static int moves, reports, contacts, targetable, effects, beam_mode, sounds,
    stops, sound_id;

void accelerate_onishima(Task *task, float speed)
{
    assert(task == &actor.task && speed == movement.max_speed);
    assert(enemy_marker_requested && (owner.flags & ONISHIMA_ATTACK_ACTIVE));
}

float move_onishima_to_target(Task *task)
{
    assert(task == &actor.task);
    ++moves;
    owner.position.y += 3.0F;
    return distance;
}

void report_enemy_distance(unsigned type, int count, float value)
{
    assert(type == owner.type && count == owner.count &&
           value == owner.distance);
    ++reports;
}

void check_onishima_hits(Task *task)
{
    assert(task == &actor.task && reports == contacts + 1);
    ++contacts;
}

Task *find_task(int id)
{
    assert(id == TASK_PLAYER);
    return (Task *)&player;
}

int enemy_can_target_player(void)
{
    return targetable;
}

void create_enemy_beam_effect(Vec3 *origin, Vec3 *target, int mode,
                              unsigned type, int *result)
{
    assert(type == owner.type &&
           target == &enemy_player_history[enemy_history_index]);
    assert(origin->x == 1.0F && origin->z == 2.0F);
    assert(origin->y == previous_y + (mode == BEAM_PROBE ? 10.0F : 7.0F));
    assert(result == (mode == BEAM_PROBE ? &actor.aim_blocked : 0));
    ++effects;
    beam_mode = mode;
}

void delete_task(Task *task)
{
    assert(task == &sound.task && sounds == stops + 1);
    ++stops;
}

SoundEffect *play_enemy_sound(Task *task, Vec3 *position, int id)
{
    assert(task == &actor.task && position == &owner.position &&
           sounds == stops);
    sound_id = id;
    ++sounds;
    return &sound;
}

static void tick(unsigned timer)
{
    owner.timer = timer;
    previous_y = owner.position.y;
    enemy_marker_requested = enemy_marker_animation_requested = 0;
    onishima_fire(&actor.task);
    assert(enemy_marker_requested && reports == contacts);
}

int main(void)
{
    actor.owner = &owner;
    actor.movement = &movement;
    owner.player = &player;
    owner.type = 13;
    owner.count = 3;
    owner.distance = 12.0F;
    owner.position.x = 1.0F;
    owner.position.z = 2.0F;
    movement.max_speed = 3.0F;
    movement.distance = 15.0F;
    onishima_timing.warning_ticks = 4;
    onishima_timing.repeat_count = 4;
    onishima_timing.repeat_ticks = 20;
    onishima_timing.interval = 8;

    tick(5);
    assert(actor.state == ONISHIMA_FINISH_EFFECT && !owner.timer && !moves);
    owner.flags = ENEMY_ATTACK_REQUEST;
    actor.state = ONISHIMA_FIRE;
    distance = 16.0F;
    tick(5);
    assert(actor.state == ONISHIMA_FINISH_EFFECT && !owner.timer &&
           moves == 1 && !reports);
    actor.state = ONISHIMA_FIRE;
    distance = 15.0F;
    player.state = PLAYER_STATE_KNOCKDOWN;
    tick(5);
    assert(actor.state == ONISHIMA_FINISH_EFFECT && !owner.timer && !reports);
    actor.state = ONISHIMA_FIRE;
    player.state = PLAYER_STATE_IDLE;
    player_region = -1;
    tick(5);
    assert(actor.state == ONISHIMA_FINISH_EFFECT && !owner.timer && !reports);

    /* within warning_ticks ticks of the shot, Onishima probes the line of
     * sight. a blocked line, a boosting skater or no target drops the aim */
    actor.state = ONISHIMA_FIRE;
    player_region = 0;
    actor.repeats = 2;
    tick(6);
    assert(owner.timer == 5 && reports == 1 && !effects);
    tick(5);
    assert(owner.timer == 4 && effects == 1 && beam_mode == BEAM_PROBE &&
           owner.flags == (ENEMY_AIM_STARTED | ENEMY_AIM_PENDING | ATTACKING));
    targetable = 1;
    tick(4);
    assert(enemy_marker_animation_requested && effects == 1);
    actor.aim_blocked = 1;
    tick(3);
    assert(!enemy_marker_animation_requested &&
           owner.flags == (ENEMY_AIM_STARTED | ATTACKING));
    actor.aim_blocked = 0;
    owner.flags |= ENEMY_AIM_PENDING;
    player.state = PLAYER_STATE_SKATE;
    player.boost_timer = 1;
    tick(2);
    assert(!enemy_marker_animation_requested &&
           owner.flags == (ENEMY_AIM_STARTED | ATTACKING));
    owner.flags |= ENEMY_AIM_PENDING;
    player.boost_timer = 0;
    targetable = 0;
    tick(1);
    assert(!enemy_marker_animation_requested &&
           owner.flags == (ENEMY_AIM_STARTED | ATTACKING));

    /* while repeats exceeds repeat_count - 2, a shot strikes the ground even
     * with the aim pending. a later shot with the aim pending hits the
     * skater. once repeats reaches 0, ONISHIMA_FIRE plays ONISHIMA_SFX_EMPTY
     * and fires nothing. the third empty shot ends the attack */
    actor.repeats = 3;
    actor.started = 1;
    owner.flags |= ENEMY_AIM_PENDING;
    tick(0);
    assert(beam_mode == BEAM_GROUND && effects == 2 &&
           actor.animation == ONISHIMA_ANIM_FIRE && !actor.started);
    assert(owner.flags == ATTACKING && actor.repeats == 2 && owner.timer == 20);
    assert(sound_id == ONISHIMA_SFX_FIRE &&
           actor.sounds[ONISHIMA_SOUND_FIRE] == &sound && !stops);
    enemy_history_index = 0;
    owner.flags |= ENEMY_AIM_PENDING;
    tick(0);
    assert(beam_mode == BEAM_HIT && effects == 3 && stops == 1 &&
           actor.repeats == 1 && owner.timer == 8);
    tick(0);
    assert(beam_mode == BEAM_GROUND && effects == 4 && !actor.repeats &&
           owner.timer == 8);
    tick(0);
    assert(effects == 4 && sound_id == ONISHIMA_SFX_EMPTY &&
           actor.repeats == -1 && owner.timer == 8);
    tick(0);
    assert(actor.repeats == -2 && actor.state == ONISHIMA_FIRE);
    tick(0);
    assert(actor.repeats == -3 && actor.state == ONISHIMA_FINISH_EFFECT &&
           !owner.timer);
    assert(effects == 4 && sounds == 6 && stops == 5);
    return 0;
}

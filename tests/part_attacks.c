#include <assert.h>
#include "enemy/tank/part.h"
#include "enemy/enemy_shared_effect.h"

void tank_part_aim(Task *task);
void tank_part_fire(Task *task);

static TankPart part;
static Player player;
static Motion idle, attack, attachment;
static SoundEffect sound;
static int turns, allowed, queries, effects, beam_mode, plays, deletes;
static int attack_done, attachment_done, attachment_steps;

EnemyActionTiming tank_part_timing = {
    .interval = 120, .repeat_count = 5, .repeat_ticks = 3, .warning_ticks = 45};
Motion *tank_part_motions[4] = {&idle, &attack};
Motion *enemy_shared_motion_b = &attachment;
Vec3 enemy_player_history[30];
unsigned enemy_history_index;
int enemy_marker_requested, enemy_marker_animation_requested;

Task *find_task(int id)
{
    assert(id == TASK_PLAYER);
    return &player.task;
}

void turn_tank_part(TankPart *object)
{
    assert(object == &part);
    ++turns;
}

void create_enemy_beam_effect(Vec3 *origin, Vec3 *target, int mode,
                              unsigned type, int *result)
{
    assert(origin == &part.joint && type == 10);
    assert(target == &enemy_player_history[enemy_history_index]);
    if (mode == BEAM_PROBE) {
        assert(result == &part.result && !(part.flags & ENEMY_AIM_STARTED));
        *result = 0;
    } else {
        assert(!result && !part.step && enemy_marker_requested == 1);
        assert(part.motion == &attack && !part.frame && part.timer == 3);
    }
    beam_mode = mode;
    ++effects;
}

int enemy_can_target_player(void)
{
    ++queries;
    return allowed;
}

void njSubVector(Vec3 *a, Vec3 *b)
{
    assert(a != &part.position && b == &player.position);
    a->x -= b->x;
    a->y -= b->y;
    a->z -= b->z;
}

float game_sqrt(float value)
{
    assert(value == 150 * 150 || value == 151 * 151);
    return value == 150 * 150 ? 150 : 151;
}

SoundEffect *play_enemy_sound(Task *owner, Vec3 *position, int id)
{
    assert(owner == &part.task && position == &part.position &&
           id == TANK_PART_SFX_FIRE);
    ++plays;
    return &sound;
}

void delete_task(Task *task)
{
    assert(task == &sound.task);
    ++deletes;
}

int advance_motion(Motion *motion, float *frame, float speed, int clamp)
{
    assert(speed == 1 && clamp == MOTION_CLAMP && enemy_marker_requested == 1);
    if (motion == &attachment) {
        assert(frame == &part.attachment_frame);
        ++attachment_steps;
        ++*frame;
        return attachment_done;
    }
    assert(motion == &attack && frame == &part.frame && part.step == 1);
    ++*frame;
    return attack_done;
}

static void targeting(void)
{
    part.state = TANK_PART_AIM;
    part.flags = ENEMY_AIM_PENDING | ENEMY_AIM_STARTED | 8;
    part.timer = 47;
    part.result = 7;
    enemy_history_index = 29;
    tank_part_aim(&part.task);
    assert(turns == 1 && part.motion == &idle && part.frame == 20 &&
           part.step == 1);
    assert(part.timer == 46 && part.flags == 8 && !effects);
    tank_part_aim(&part.task);
    assert(part.timer == 45 &&
           part.flags == (ENEMY_AIM_PENDING | ENEMY_AIM_STARTED | 8) &&
           !part.result);
    assert(effects == 1 && beam_mode == BEAM_PROBE && !queries &&
           !enemy_marker_animation_requested);

    allowed = 1;
    tank_part_aim(&part.task);
    assert(queries == 1 && enemy_marker_animation_requested == 1);
    enemy_marker_animation_requested = 0;
    player.state = PLAYER_STATE_SKATE;
    player.boost_timer = 1;
    tank_part_aim(&part.task);
    assert(queries == 2 && !enemy_marker_animation_requested &&
           part.flags == (ENEMY_AIM_STARTED | 8));
    player.state = PLAYER_STATE_IDLE;
    part.flags |= ENEMY_AIM_PENDING;
    part.result = 1;
    tank_part_aim(&part.task);
    assert(queries == 2 && !enemy_marker_animation_requested &&
           part.flags == (ENEMY_AIM_STARTED | 8));
    part.flags |= ENEMY_AIM_PENDING;
    part.result = allowed = 0;
    tank_part_aim(&part.task);
    assert(queries == 3 && !enemy_marker_animation_requested &&
           part.flags == (ENEMY_AIM_STARTED | 8));
    assert(turns == 6 && effects == 1);
}

static void range_check(void)
{
    player.position = (Vec3){10, 500, 5};
    part.position = (Vec3){10, 0, 156};
    part.ticks = 5 * GAME_TICKS_PER_SECOND;
    part.timer = 0;
    tank_part_aim(&part.task);
    assert(part.state == TANK_PART_AIM && part.timer == -1 && part.step == 1);
    part.ticks = 5 * GAME_TICKS_PER_SECOND + 1;
    tank_part_aim(&part.task);
    assert(part.state == TANK_PART_CLOSE && part.step == 0 &&
           part.flags == (ENEMY_AIM_STARTED | TANK_PART_REQUEST_EXIT | 8));

    part.state = TANK_PART_AIM;
    part.step = 1;
    part.position = (Vec3){100, 0, 125};
    tank_part_aim(&part.task);
    assert(part.state == TANK_PART_FIRE && !part.step && part.repeats == 5);
    assert(part.position.x == 100 && part.position.z == 125 && effects == 1);
}

static void attack_cycle(void)
{
    part = (TankPart){0};
    part.state = TANK_PART_FIRE;
    part.flags = ENEMY_AIM_PENDING | ENEMY_AIM_STARTED | 8;
    part.repeats = 1;
    part.attachment_frame = 15;
    turns = effects = 0;
    enemy_history_index = 0;
    tank_part_fire(&part.task);
    assert(effects == 1 && beam_mode == BEAM_HIT && part.timer == 3 &&
           part.frame == 1);
    assert(part.sound == &sound && plays == 1 && turns == 1);
    assert(part.attachment_motion == &attachment && part.attachment_frame == 1);

    attack_done = 1;
    enemy_marker_requested = 0;
    tank_part_fire(&part.task);
    tank_part_fire(&part.task);
    assert(part.timer == 1 && turns == 1 && attachment_steps == 1 &&
           effects == 1);
    attachment_done = 1;
    tank_part_fire(&part.task);
    assert(!part.timer && !part.step && !part.repeats &&
           part.state == TANK_PART_FIRE);
    assert(turns == 2 && attachment_steps == 2 && !part.attachment_motion);
    assert(!deletes && part.sound == &sound);

    part.flags &= ~ENEMY_AIM_PENDING;
    tank_part_fire(&part.task);
    assert(effects == 2 && beam_mode == BEAM_GROUND && part.step == 1 &&
           part.timer == 2);
    assert(part.attachment_motion == &attachment && !part.attachment_frame &&
           plays == 1);
    tank_part_fire(&part.task);
    tank_part_fire(&part.task);
    assert(part.state == TANK_PART_AIM && part.timer == 120 && !part.step &&
           part.flags == 8);
    assert(!part.sound && deletes == 1 && !part.attachment_motion);
    assert(turns == 3 && attachment_steps == 2 && plays == 1);
}

int main(void)
{
    targeting();
    range_check();
    attack_cycle();
    return 0;
}

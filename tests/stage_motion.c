#include <assert.h>
#include "stages/benten/motion.h"
#include "stages/bantam/motion.h"

#define LAST_FRAME 99

int attract_playback;

static StageMotion third;
static Stage5Motion fifth;
static KeyMotion track = {.frames = LAST_FRAME + 1};
static Task player;
static SoundEffect engine;
static CollisionBody body;
static CollisionGroup group;
static Hit body_hit, group_hit;

static int stage, player_present, queries, contacts, registrations;
static int updates, warnings, deleted, samples, frame;
static float distance, ahead_distance;
static Task *owner;
static Vec3 *current;

void njGetMatrix(float matrix[4][4])
{
    assert(matrix == owner->matrix && (owner->flags & TASK_MATRIX));
    matrix[0][0] = 1;
}

/* the real motion readers of both stages call these stubs. each sample
 * reports its frame as x and as the y rotation */
void njSetCnkCurrentMotion(KeyMotion *motion, float time)
{
    assert(motion == &track && time == (int)time);
    frame = (int)time;
    ++samples;
}

void njGetCnkMotionTranslate(Vec3 *position, int spline)
{
    assert(spline == (stage == 5));
    *position = (Vec3){frame, 4, 8};
}

void njGetCnkMotionRotate(Angles *rotation, int spline)
{
    assert(spline == (stage == 5));
    *rotation = (Angles){0, frame, 0};
}

float stage_reference_distance_sq(Vec3 *point)
{
    if (point == current) {
        return distance;
    }
    assert(point->x == current->x + GAME_TICKS_PER_SECOND);
    return ahead_distance;
}

void register_body_track(CollisionBody *b, KeyMotion *motion, float time,
                         Hit **hits, int id, Vec3 *points)
{
    assert(!registrations && b == &body && motion == &track && !points);
    assert(id == owner->id && time == (stage == 3 ? third.frame : fifth.frame));
    assert(hits == (stage == 3 ? &third.body_hits : &fifth.body_hits));
    *hits = &body_hit;
    ++registrations;
}

void register_collision_track(CollisionGroup *g, KeyMotion *motion, float time,
                              Hit **hits, int id, Vec3 *points)
{
    assert(registrations == 1 && g == &group && motion == &track && !points);
    assert(id == owner->id && time == (stage == 3 ? third.frame : fifth.frame));
    assert(hits == (stage == 3 ? &third.hits : &fifth.hits));
    *hits = &group_hit;
    ++registrations;
}

void add_target_contact(Vec3 *point)
{
    assert(point == current && registrations == (distance < 360000 ? 2 : 0));
    ++contacts;
}

Task *find_task(int id)
{
    assert(id == 106 && contacts == 1);
    ++queries;
    return player_present ? &player : 0;
}

void delete_task(Task *task)
{
    assert(task == owner && !contacts);
    ++deleted;
}

void position_object_sound(SoundEffect *sound, Vec3 *point)
{
    assert(stage == 3 && sound == &engine && point == current);
    ++updates;
}

void position_stage5_effect(SoundEffect *sound, Vec3 *point)
{
    assert(stage == 5 && sound == &engine && point == current);
    ++updates;
}

/* a prop sounds its warning from the point one second ahead on its track.
 * the warning is sound 43 in stage 3 and packed code 0x10002b in stage 5 */
SoundEffect *play_object_sound(Task *task, int sound, Vec3 *point)
{
    assert(stage == 3 && task == owner && sound == 43 &&
           point->x == current->x + GAME_TICKS_PER_SECOND);
    ++warnings;
    return &engine;
}

SoundEffect *play_stage5_effect(Task *task, unsigned sound, Vec3 *point)
{
    assert(stage == 5 && task == owner && sound == 0x10002b &&
           point->x == current->x + GAME_TICKS_PER_SECOND);
    ++warnings;
    return &engine;
}

static void tick(float expected, int state, int warned)
{
    queries = contacts = registrations = updates = samples = 0;
    owner->flags = TASK_WHEN_PAUSED;
    if (stage == 3) {
        update_stage_motion(&third);
        assert(third.frame == expected && third.state == state &&
               third.warned == warned);
        assert(third.rotation.y == (int)expected);
    } else {
        update_stage5_motion(&fifth);
        assert(fifth.frame == expected && fifth.state == state &&
               fifth.warned == warned);
        assert(fifth.rotation.y == (int)expected);
    }
    assert(current->x == (int)expected && current->y == 4 && current->z == 8);
    assert(owner->flags == (TASK_WHEN_PAUSED | TASK_MATRIX));
    assert(contacts == 1 && updates == !attract_playback);
    assert(queries == (expected + GAME_TICKS_PER_SECOND < LAST_FRAME));
    assert(samples == 2 + (queries && player_present));
}

static void run(int number)
{
    float speed = number == 3 ? 1.0F : 1.5F;
    stage = number;
    track.interpolation = stage == 5 ? 1 << KEY_INTERPOLATION_SHIFT : 0;
    third = (StageMotion){
        .motion = &track, .body = &body, .collision = &group, .sound = &engine};
    fifth = (Stage5Motion){.motion = &track,
                           .body = &body,
                           .collision = &group,
                           .sound = &engine,
                           .speed = speed};
    owner = stage == 3 ? &third.task : &fifth.task;
    owner->id = 287;
    current = stage == 3 ? &third.position : &fifth.position;
    deleted = warnings = attract_playback = player_present = 0;
    distance = 360000;
    ahead_distance = 89999;
    tick(0, 1, 0);
    assert(!warnings && !registrations);
    player_present = 1;
    distance = 359999;
    tick(speed, 1, 1);
    tick(2 * speed, 1, 1);
    assert(warnings == 1);
    ahead_distance = 90000;
    tick(3 * speed, 1, 0);
    attract_playback = 1;
    ahead_distance = 1;
    tick(4 * speed, 1, 1);
    assert(warnings == 2);

    /* the warning looks ahead only while the point one second on lies before
     * the last frame. once the prop reaches the last frame, the next update
     * deletes its task */
    third.frame = fifth.frame = LAST_FRAME - GAME_TICKS_PER_SECOND - speed;
    tick(LAST_FRAME - GAME_TICKS_PER_SECOND, 1, 1);
    third.frame = fifth.frame = LAST_FRAME - speed;
    tick(LAST_FRAME, 2, 1);
    assert(!deleted);
    tick(LAST_FRAME, 2, 1);
    assert(deleted == 1 && warnings == 2);
}

int main(void)
{
    run(3);
    run(5);
    return 0;
}

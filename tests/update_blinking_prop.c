#include <assert.h>
#include "stages/blinking_prop.h"
#include "event/attract.h"

#define PROP_ID 54
#define PROP_SOUND 123
/* a flag the blink must keep: it toggles only bit 0, the hidden bit */
#define OTHER_FLAG 4U
/* a blink of GAME_TICKS_PER_SECOND / 4 ticks hides the prop for 3 */
#define HIDDEN_TICKS 3

int attract_playback;
static BlinkingProp prop;
static Motion motion;
static Hit hit;
static int phase, sounds, queued, tracked, deleted;
static float distance;

SoundEffect *play_object_sound(Task *task, int sound, Vec3 *position)
{
    assert(task == &prop.task && sound == PROP_SOUND &&
           position == &prop.position);
    ++sounds;
    return 0;
}

void delete_task(Task *task)
{
    assert(task == &prop.task);
    ++deleted;
}

int njPushMatrixEx(void)
{
    assert(!phase);
    phase = 1;
    return 1;
}
void njTranslateEx(Vec3 *v)
{
    assert(phase == 1 && v == &prop.position);
    phase = 2;
}
void njRotateEx(Angles *v, int order)
{
    assert(phase == 2 && v == &prop.rotation && !order);
    phase = 3;
}
void njScaleEx(Vec3 *v)
{
    assert(phase == 3 && v == &prop.scale);
    phase = 4;
}
void njGetMatrix(float matrix[4][4])
{
    assert(phase == 4 && matrix == prop.task.matrix &&
           (prop.task.flags & TASK_MATRIX));
    phase = 5;
}
float stage_reference_distance_sq(Vec3 *p)
{
    assert(phase == 5 && p == &prop.position);
    phase = 6;
    return distance;
}
void queue_prop_draw(Task *task, TextureList *textures, Model *model, Motion *m,
                     float frame)
{
    assert(task == &prop.task && phase == 6);
    assert(textures == prop.textures && model == prop.model && m == &motion &&
           frame == prop.frame);
    ++queued;
    phase = 7;
}
void register_body_track(CollisionBody *body, KeyMotion *m, float frame,
                         Hit **hits, int id, Vec3 *points)
{
    assert(phase == 7 && body == prop.body && !m && frame == 0 && !points);
    assert(hits == &prop.hits && id == PROP_ID);
    ++tracked;
    phase = 8;
}
int njPopMatrixEx(void)
{
    assert(phase == (distance < PROP_DRAW_DISTANCE_SQ ? 8 : 6));
    phase = 0;
    return 1;
}

static void step(void)
{
    prop.task.flags &= ~TASK_MATRIX;
    update_blinking_prop(&prop.task);
    assert(!phase && (prop.task.flags & TASK_MATRIX));
    assert(queued == tracked);
}

int main(void)
{
    int i;
    prop.task.id = PROP_ID;
    prop.sound_id = PROP_SOUND;
    prop.motion = &motion;
    motion.frames = 5;
    distance = PROP_DRAW_DISTANCE_SQ;
    step();
    assert(prop.state == 1 && !sounds && !queued);
    distance = PROP_DRAW_DISTANCE_SQ - 1;
    prop.hits = &hit;
    hit.id = 105;
    step();
    assert(prop.state == 1 && !sounds && queued == 1);
    hit.id = 106;
    attract_playback = 1;
    step();
    assert(prop.state == 2 && !sounds);
    prop.state = 1;
    attract_playback = 0;
    step();
    assert(prop.state == 2 && sounds == 1 && prop.frame == 0);
    prop.frame = 2.5F;
    step();
    assert(prop.state == 2 && prop.frame == 3.5F);
    step();
    assert(prop.state == 3 && prop.frame == 4 && prop.timer == 0);
    prop.timer = 3 * GAME_TICKS_PER_SECOND - 2;
    step();
    assert(prop.state == 3 && prop.timer == 3 * GAME_TICKS_PER_SECOND - 1);
    step();
    assert(prop.state == 4 && prop.timer == 0);
    prop.flags = OTHER_FLAG;
    for (i = 1; i <= 2 * GAME_TICKS_PER_SECOND; ++i) {
        step();
        assert(prop.state == 4 && prop.timer == i);
        assert(prop.flags ==
               (OTHER_FLAG | (i % (GAME_TICKS_PER_SECOND / 4) < HIDDEN_TICKS)));
    }
    step();
    assert(prop.state == 5 && prop.flags == OTHER_FLAG && !deleted);
    step();
    assert(deleted == 1 && queued == 69 && sounds == 1);
    return 0;
}

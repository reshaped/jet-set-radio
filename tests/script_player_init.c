#include <assert.h>
#include "event/script_player.h"
#include "task/draw.h"
#include "motion/allocate.h"

static Scene scene;
static ScriptPlayer actor;
static Model model, shadow;
static TextureList texture;
static Motion motion, pose;
static int step;

Task *find_task(int id)
{
    assert(id == TASK_SCENE && step == 0);
    ++step;
    return &scene.task;
}

void current_player_models(int mode, Model **body, Model **shade,
                           TextureList **list)
{
    assert(step == 1 && mode == 0 && actor.skater == scene.selection.character);
    ++step;
    *body = &model;
    *shade = &shadow;
    *list = &texture;
}

void current_player_motion(int id, Motion **out)
{
    assert(step == 2 && id == 112 && !*out);
    ++step;
    *out = &motion;
}

void njUnitMatrix(float matrix[4][4])
{
    assert(step == 3 && matrix == actor.accessory_matrix);
    ++step;
    assert(!actor.effect_model && !actor.effect_motion &&
           !actor.effect_texture);
    assert(!actor.sound && actor.sound_ticks == 0 && actor.effect_frame == 0);
}

void set_player_accessory(ScriptPlayer *player, int index)
{
    assert(step == 4 && player == &actor);
    ++step;
    assert(index == 2 && player->accessory == index && player->reserved == -1);
}

Motion *allocate_motion(Model *body, Motion *source, unsigned frames)
{
    assert(step == 5 && body == &model && source == &motion && frames == 1);
    ++step;
    return &pose;
}

int main(void)
{
    KeyMotion path = {0};
    SoundEffect sound = {0};
    scene.selection.character = 7;
    actor.task.id = 123;
    actor.flags = 1;
    actor.state = SKATER_LOOP;
    actor.motion = actor.previous = &motion;
    actor.path = &path;
    actor.frame = actor.path_frame = actor.extra_frame = 5;
    actor.position = (Vec3){1, 2, 3};
    actor.rotation = (Angles){4, 5, 6};
    actor.effect_model = &model;
    actor.effect_motion = &motion;
    actor.effect_texture = &texture;
    actor.sound = &sound;
    actor.sound_ticks = 20;
    actor.effect_frame = 3;

    init_script_player(&actor);
    assert(step == 6 && actor.task.id == 123);
    assert(!actor.flags && actor.state == SKATER_NEW && actor.next_state == -1);
    assert(!actor.previous && !actor.path && !actor.frame && !actor.path_frame);
    assert(!actor.position.x && !actor.position.y && !actor.position.z);
    assert(!actor.rotation.x && !actor.rotation.y && !actor.rotation.z);
    assert(actor.scale.x == 1 && actor.scale.y == 1 && actor.scale.z == 1);
    assert(actor.blend_frames == GAME_TICKS_PER_SECOND / 2 &&
           actor.extra_frame == 0);
    assert(actor.shadow == &shadow && actor.texture == &texture &&
           actor.pose == &pose);
    return 0;
}

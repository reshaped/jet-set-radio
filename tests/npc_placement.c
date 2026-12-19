#include <assert.h>
#include "task/draw.h"
#include "enemy/pedestrians/npc_route.h"
#include "enemy/enemy_tracking.h"
#include "timing.h"

/* Exercise both draws and updates with a scripted view of the pedestrian. */
static int view, placements, recordings, sounds, angle;
static Vec3 origin;
unsigned npc_command_count;
float npc_near, npc_inv_fade, npc_inv_range;
NinjaMaterial npc_route_shadow, npc_route_fade, npc_alt_route_fade;
Model *enemy_shared_extra_model;
TextureList *enemy_shared_extra_texture;
int enemy_shadow_angle;

TaskCallback npc_route_states[9] = {[NPC_WAIT_SPAWN] = npc_wait_spawn,
                                    [NPC_WALK] = npc_walk_route,
                                    [NPC_IDLE_LOOP] = npc_idle_loop};
TaskCallback npc_alt_route_states[9] = {[NPC_WAIT_SPAWN] = npc_wait_spawn,
                                        [NPC_IDLE_LOOP] = npc_idle_loop};

int npc_visibility(Task *task)
{
    NPC(task)->depth = 40;
    return view;
}

int njPushMatrixEx(void)
{
    return 1;
}
int njPopMatrixEx(void)
{
    return 1;
}
void njTranslateEx(Vec3 *position)
{
    origin = *position;
}
void rotate_y(int yaw)
{
    angle = yaw;
}
void njGetMatrix(NJS_MATRIX *matrix)
{
    ++placements;
    (*matrix)[12] = origin.x;
    (*matrix)[0] = angle;
}

Command *create_command(Task *task, CommandCallback draw, CommandInit init,
                        CommandCallback destroy, unsigned size)
{
    NpcCommand saved;
    assert(draw == draw_npc_command && size == sizeof saved);
    init(task, &saved.command);
    assert(saved.frame == NPC(task)->frame);
    assert(task->matrix[3][0] == NPC(task)->position.x);
    assert(task->matrix[0][0] == NPC(task)->yaw);
    ++recordings;
    return 0;
}

SoundEffect *play_npc_sound(Task *task, Vec3 *p, int sound)
{
    assert(sound == -4);
    ++sounds;
    return 0;
}

void update_npc_repeat_sound(Task *task)
{
    ++sounds;
}
void update_npc_group(Task *task)
{
}
void loop_npc_motion(Motion *motion, unsigned *frame)
{
    ++*frame;
}
void advance_npc_waypoint(Task *task)
{
}
int try_npc_player_dodge(Task *task)
{
    return 0;
}
int try_npc_group_dodge(Task *task)
{
    return 0;
}
void delete_task(Task *task)
{
    assert(0);
}
void position_effect(SoundEffect *effect, Vec3 *p)
{
    assert(0);
}
float njDistanceP2P(Vec3 *a, Vec3 *b)
{
    return b->x - a->x;
}
float game_sqrt(float x)
{
    return x;
}
void njControl3D(unsigned flags)
{
}
void njSetConstantAttr(unsigned a, unsigned b)
{
}
void njSetConstantMaterial(NJS_ARGB *m)
{
}
int njSetTexture(TextureList *list)
{
    return 0;
}
void njCnkEasyDrawObject(Model *model)
{
}
int draw_motion_frame(Model *model, Motion *motion, int frame, int mode)
{
    return 0;
}

static void tick(Task *task)
{
    task->flags &= ~TASK_MATRIX;
    task->update(task);
    assert(task->flags & TASK_MATRIX);
}

static void check_route(int alternate)
{
    Task cells = {.id = TASK_EVENT_SLOTS};
    Task group = {.parent = &cells, .update = update_npc_group};
    Player player = {0};
    RoutePlacement route = {.count = alternate ? 1 : 2,
                            .model = alternate ? NPC_ALT_MODEL_B : 0};
    RouteNpc npc = {.placement = &route,
                    .player = &player,
                    .flags = NPC_HIDDEN,
                    .state = NPC_WAIT_SPAWN};
    Task *task = &npc.task;
    task->parent = &group;
    task->update = alternate ? update_alt_npc : update_npc;
    task->draw = alternate ? draw_alt_npc : draw_npc;
    npc.position.x = 12;
    npc.next.x = 19;
    npc.yaw = 7;
    npc.rotation.y = 83;
    placements = recordings = sounds = 0;
    tick(task);
    assert(placements == 1);
    view = NPC_VIEW_NONE;
    task->draw(task);
    tick(task);
    assert(!(npc.flags & NPC_HIDDEN));
    assert(npc.state == (alternate ? NPC_IDLE_LOOP : NPC_WALK));
    assert(placements == 2 && (task->flags & TASK_AT_REST));
    task->draw(task);
    player.position.x = 20;
    npc.timer = GAME_TICKS_PER_SECOND * 20 + 1;
    tick(task);
    assert(placements == 2 && npc.position.x == 12 && npc.distance == 8);
    assert(npc.frame == (alternate ? 1 : 0));
    assert(sounds == (alternate ? 1 : 3));
    assert(recordings == (alternate ? 0 : 3));

    /* The last picture wins in both directions. */
    task->draw(task);
    view = NPC_VIEW_FULL;
    task->draw(task);
    assert(!(task->flags & TASK_AT_REST));
    tick(task);
    assert(placements == 3);
    assert(task->matrix[3][0] == (alternate ? 12 : 19));
    assert(task->matrix[0][0] == (alternate ? 7 : 83));
    task->draw(task);
    view = NPC_VIEW_NONE;
    task->draw(task);
    tick(task);
    assert(placements == 4 && (task->flags & TASK_AT_REST));
    tick(task);
    assert(placements == 4);

    task->parent = &cells;
    tick(task);
    assert(placements == 5 && !(task->flags & TASK_AT_REST));
    task->parent = &group;
    task->flags = TASK_NEW | TASK_MATRIX;
    tick(task);
    assert(!(task->flags & TASK_AT_REST));
    task->flags = 0;
    tick(task);
    assert(task->flags & TASK_AT_REST);
    TaskWork work = {0};
    task->work = &work;
    tick(task);
    assert(placements == 8 && !(task->flags & TASK_AT_REST));
}

int main(void)
{
    check_route(0);
    check_route(1);
}

void aim_toward_vector(Angles *angles, Vec3 *delta, int limit)
{
    assert(0);
}
void angles_to_vector(Angles *angles, Vec3 *direction)
{
    assert(0);
}
int enemy_ignores_hit_tag(int tag)
{
    assert(0);
    return 0;
}
int game_angle(float y, float x)
{
    assert(0);
    return 0;
}
int signed_angle_difference(int from, int to)
{
    assert(0);
    return 0;
}

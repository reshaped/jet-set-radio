#include "timing.h"
#include "event/demo_sequence.h"

typedef struct {
    Task task;
    int state;
    float frame;
    DemoGroup **groups;
    DemoGroup *group;
} DemoPlayer;

int demo_player_id;
void init_demo_player(DemoPlayer *player);
void update_demo_player(DemoPlayer *player);
void draw_demo_player(DemoPlayer *player);
void destroy_demo_player(DemoPlayer *player);
int demo_player_done(DemoPlayer *player);

void create_demo_player(void)
{
    Task *parent = find_task(TASK_DEMO_SEQUENCE);
    int id = find_free_demo_task_id();
    create_task(parent, (TaskCallback)update_demo_player,
                (TaskCallback)draw_demo_player, (TaskCallback)init_demo_player,
                (TaskCallback)destroy_demo_player, sizeof(DemoPlayer), id, 0);
    demo_player_id = id;
}

void set_demo_groups(DemoGroup **groups)
{
    DemoPlayer *player = (DemoPlayer *)find_task(demo_player_id);
#ifdef NONMATCHING
    if (!player) {
        return;
    }
#endif
    player->groups = groups;
}

void set_demo_group(int group)
{
    DemoPlayer *player = (DemoPlayer *)find_task(demo_player_id);
#ifdef NONMATCHING
    if (!player || !player->groups || group < 0) {
        return;
    }
#endif
    player->group = player->groups[group];
    player->frame = 0;
    player->state = DEMO_PLAYER_PLAY;
}

int demo_player_state(void)
{
    DemoPlayer *player = (DemoPlayer *)find_task(demo_player_id);
#ifdef NONMATCHING
    if (!player) {
        return 0;
    }
#endif
    return player->state;
}

int demo_group_ending(int frames)
{
    DemoPlayer *player = (DemoPlayer *)find_task(demo_player_id);
    if (player
#ifdef NONMATCHING
        && player->group
#endif
    ) {
        if (!demo_camera_done(player->frame + frames, player->group->camera)) {
            return 0;
        }
        if (!demo_items_done(player->frame + frames, player->group->items)) {
            return 0;
        }
        return 1;
    }
    return 0;
}

int demo_frames_left(void)
{
    DemoPlayer *player;
    int frames = 0;
    player = (DemoPlayer *)find_task(demo_player_id);
    if (player
#ifdef NONMATCHING
        && player->group
#endif
    ) {
        for (;;) {
            int camera =
                demo_camera_done(player->frame + frames, player->group->camera);
            int items =
                demo_items_done(player->frame + frames, player->group->items);
            if (camera && items) {
                break;
            }
            ++frames;
        }
    }
    return frames;
}

void init_demo_player(DemoPlayer *player)
{
    player->state = DEMO_PLAYER_NEW;
    player->groups = 0;
    player->group = 0;
#ifdef NONMATCHING
    player->frame = 0;
#endif
}

void update_demo_player(DemoPlayer *player)
{
    switch (player->state) {
    case DEMO_PLAYER_NEW:
        player->state = DEMO_PLAYER_IDLE;
        break;
    case DEMO_PLAYER_IDLE:
        break;
    case DEMO_PLAYER_PLAY:
        player->frame += MOTION_STEP;
        if (demo_player_done(player)) {
            player->state = DEMO_PLAYER_DONE;
        }
        break;
    case DEMO_PLAYER_DONE:
        player->frame += MOTION_STEP;
        break;
    case DEMO_PLAYER_STOP:
        break;
    }
}

void draw_demo_player(DemoPlayer *player)
{
    draw_demo_group(player->group, player->frame);
}

void destroy_demo_player(DemoPlayer *player)
{
}

int demo_player_done(DemoPlayer *player)
{
    if (!demo_camera_done(player->frame, player->group->camera)) {
        return 0;
    }
    if (!demo_items_done(player->frame, player->group->items)) {
        return 0;
    }
    return 1;
}

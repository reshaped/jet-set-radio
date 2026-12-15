#include "effect/player_effects.h"
#include "player/player_assets.h"

/* each command copies the pair into a block it frees. the copy points at the
 * task's trails, so a trail must outlive the command. retire_motion_trail
 * keeps a trail three seconds, as long as the queue keeps a command */
typedef struct {
    Command command;
    TrailPair *pair;
} TrailPairCommand;

void capture_player_trails(Task *task, Command *command);
void render_player_trails(Command *command);
void release_player_trails(Command *command);

/* the endpoint pairs each of the skater's two trails keeps */
enum { PLAYER_TRAIL_PAIRS = 10 };

#define TRAILS(task) ((PlayerTrails *)(task))
#define TRAIL_CMD(cmd) ((TrailPairCommand *)(cmd))

void init_player_trails(Task *task, void *arg)
{
    TrailSettings settings = player_trail_settings;
    settings.textures = player_texture_4((int)arg);
    settings.texture = 0;
    TRAILS(task)->pair.left =
        create_motion_trail(PLAYER_TRAIL_PAIRS, &settings);
    TRAILS(task)->pair.right =
        create_motion_trail(PLAYER_TRAIL_PAIRS, &settings);
}

#define ABS(x) ((x) < 0 ? -(x) : (x))

void update_player_trails(Task *task)
{
    Player *player = (Player *)task->parent;
    /* the original reads the parent unchecked */
#ifdef NONMATCHING
    if (!player) {
        TRAILS(task)->visible = 0;
        return;
    }
#endif
    if (player->state == PLAYER_STATE_FINISH ||
        player->state == PLAYER_STATE_STAGE_CLEAR) {
        delete_task(task);
        return;
    }
    TRAILS(task)->visible = 0;
    if (player) {
        switch (player->motion) {
        case ACTION_AIR_TRICK_A:
        case ACTION_AIR_TRICK_B:
        case ACTION_SURFACE_TRICK_A:
        case ACTION_SURFACE_TRICK_B:
            TRAILS(task)->visible = 1;
            break;
        case ACTION_SURFACE_RUN:
            if (ABS(player->speed) >= player->stats->trail_speed_8) {
                TRAILS(task)->visible = 1;
            }
            break;
        default:
            if (ABS(player->speed) >= player->stats->trail_speed) {
                TRAILS(task)->visible = 1;
            }
            break;
        }
    }
    if (TRAILS(task)->visible) {
        TRAILS(task)->pair.left_points[0] =
            player->points[PLAYER_POINT_TRAIL_LEFT_A];
        TRAILS(task)->pair.left_points[1] =
            player->points[PLAYER_POINT_TRAIL_LEFT_B];
        TRAILS(task)->pair.right_points[0] =
            player->points[PLAYER_POINT_TRAIL_RIGHT_A];
        TRAILS(task)->pair.right_points[1] =
            player->points[PLAYER_POINT_TRAIL_RIGHT_B];
        TRAILS(task)->visible = 1;
        task->flags |= TASK_MATRIX;
        njGetMatrix(MATRIX_ARG(task->matrix));
        create_command(task, render_player_trails, capture_player_trails,
                       release_player_trails, sizeof(TrailPairCommand));
    }
}

void draw_player_trails(Task *task)
{
    if (TRAILS(task)->visible) {
        update_motion_trail(TRAILS(task)->pair.left,
                            TRAILS(task)->pair.left_points, 0);
        update_motion_trail(TRAILS(task)->pair.right,
                            TRAILS(task)->pair.right_points, 0);
    }
}

void destroy_player_trails(Task *task)
{
    retire_motion_trail(TRAILS(task)->pair.left);
    retire_motion_trail(TRAILS(task)->pair.right);
}

void capture_player_trails(Task *task, Command *command)
{
    TRAIL_CMD(command)->pair = allocate_block(sizeof(TrailPair));
    /* the port's allocate_block can return null, and its arm then cancels
     * the command */
#ifdef NONMATCHING
    if (!TRAIL_CMD(command)->pair) {
        cancel_command(command);
        return;
    }
#endif
    *TRAIL_CMD(command)->pair = TRAILS(task)->pair;
}

void render_player_trails(Command *command)
{
    update_motion_trail(TRAIL_CMD(command)->pair->left,
                        TRAIL_CMD(command)->pair->left_points, 0);
    update_motion_trail(TRAIL_CMD(command)->pair->right,
                        TRAIL_CMD(command)->pair->right_points, 0);
}

void release_player_trails(Command *command)
{
    free_block(TRAIL_CMD(command)->pair);
}

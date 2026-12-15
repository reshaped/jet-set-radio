/* the player view and its view commands. the view chooses the camera that
 * follows a skater, and a command records it in the draw queue */
#ifndef JGR_CAMERA_VIEW_COMMANDS_H
#define JGR_CAMERA_VIEW_COMMANDS_H

#include "draw/matrix.h"
#include "draw/ninja_state.h"
#include "motion/math.h"
#include "motion/vector.h"
#include "event/attract.h"
#include "player/player.h"
#include "task/queue.h"

typedef struct {
    Command command;
    ViewLighting *lighting;
    Camera *camera;
} ViewCommand;

/* a Camera's first four members, laid out alike. set_script_player_view
 * passes a Camera as one */
typedef struct {
    Vec3 position, direction;
    int roll, angle;
} ViewParams;

/* an inactive view takes a free task ID from VIEW_INACTIVE_FIRST to
 * VIEW_INACTIVE_LAST. VIEW_PROBE_MASK is the face mask of the view's probes */
enum {
    VIEW_INACTIVE_FIRST = 110,
    VIEW_INACTIVE_LAST = 114,
    VIEW_PROBE_MASK = 3
};
#define VIEW_TARGET_HEIGHT 14

/* these are in 1/65536 turns, and each is a whole number of degrees rounded
 * down. VIEW_CHASE_FOV is 75 degrees. VIEW_ROLL_STEP, 1 degree, is the most the
 * roll moves in a tick. VIEW_FOV_STEP, 3 degrees, is the most a follow's field
 * of view moves in one. MOTION_STEP scales neither */
enum { VIEW_CHASE_FOV = 0x3555, VIEW_ROLL_STEP = 182, VIEW_FOV_STEP = 546 };

/* the values of ViewCamera.type. for any other, apply_view_camera copies its
 * fallback */
enum { VIEW_CAMERA_FIXED = 1, VIEW_CAMERA_ANIMATED = 2 };

/* PlayerView.mode. play_player_view plays the clips of the first three modes,
 * and a stage clip ends in VIEW_MODE_RESET. track_player_view eases toward the
 * desired pose after VIEW_MODE_TRACK alone. after VIEW_MODE_ALIGNED it takes
 * that pose at once. after VIEW_MODE_EFFECT or VIEW_MODE_RESPAWN it first
 * aligns the view behind the skater. after any other mode, the eye and aim
 * only move with the skater for that tick */
enum PlayerViewMode {
    VIEW_MODE_STAGE,
    VIEW_MODE_FINISH,
    VIEW_MODE_DEFEAT,
    VIEW_MODE_TRACK,
    VIEW_MODE_EFFECT,
    VIEW_MODE_ALIGNED,
    VIEW_MODE_RESET,
    VIEW_MODE_RESPAWN
};

/* the address of the ViewCamera draw_view_command draws through, kept as the
 * int start_replay takes from a stage event */
extern int replay_camera;
/* the eye and its aim, as offsets in the skater's frame, where
 * reset_player_view and align_player_view place the view */
extern Vec3 player_camera_offset, player_camera_target_offset;

/* the color, intensity and ambient of Ninja's easy and simple chunk lights.
 * update_player_view copies them into view->lighting */
extern Vec3 player_easy_light_color, player_simple_light_color;
extern float player_easy_light_intensity, player_easy_light_ambient;
extern float player_simple_light_intensity, player_simple_light_ambient;

/* a preset for each follow_ function. each pairs an eye offset about the
 * skater with a field of view in 1/65536 turns */
extern Vec3 player_view_wall_offset, player_view_grind_offset;
extern Vec3 player_view_low_offset, player_view_high_offset;
extern int player_view_wall_fov, player_view_grind_fov;
extern int player_view_low_fov, player_view_high_fov;

/* create a view of player, as a child of its task. an active view takes
 * TASK_CAMERA and a draw callback. it records a ViewCommand each tick and
 * registers the probes. any other view takes a free ID from VIEW_INACTIVE_FIRST
 * to VIEW_INACTIVE_LAST. with none free, the port returns null, and the
 * original passes register_task an ID of -1 */
PlayerView *create_player_view(Player *player, int active);
#ifdef NONMATCHING
/* nonzero for an active player view. an inactive view has no draw callback */
int is_player_view_task(const Task *task);
#endif
/* the task's init. an active view creates its four probe segments.
 * view->task.parent must be a Player. without one, reset_player_view never
 * returns */
void init_player_view(PlayerView *view, int active);
void free_player_view(PlayerView *view);
/* move the view at TASK_CAMERA to params at once. it clears TASK_PLAYER's
 * reset_view, so the next update keeps that pose. the task must be a
 * PlayerView. without a task there, the original never returns */
void set_player_view(ViewParams *params);
void draw_player_view(PlayerView *view);
void reset_player_view(PlayerView *view);
/* the task's update. one of the shot functions below sets view->main. with
 * replay keys, view->current takes the current key's camera, or view->main
 * where the key has none. without keys, it takes the overhead view while
 * use_alternate is set, and view->main otherwise. an active view then records a
 * ViewCommand and sets camera_position to the eye */
void update_player_view(PlayerView *view);
/* set camera through njSetCamera and copy it to current_camera. the chunk
 * renderer's lights take light's colors and intensities. they and the shadows
 * take its direction, turned into view space. camera_target becomes the eye */
void apply_player_view(Camera *camera, ViewLighting *light);
/* copy source to dest. near_clip, far_clip, lx and ly then take
 * njInitCamera's values instead */
void copy_player_camera(Camera *dest, Camera *source);
/* the command's init. it copies view->current and view->lighting into blocks
 * of its own, which free_view_command frees */
void init_view_command(PlayerView *view, ViewCommand *command);
void free_view_command(ViewCommand *command);
void draw_view_command(ViewCommand *command);

/* the shot functions. each sets view->main, the pose the view chooses this
 * tick. effect_player_view takes the graffiti shot. with
 * player->custom_camera set, the eye stands at player->camera_position. the
 * aim then turns from camera_target to the skater over camera_duration
 * seconds. otherwise the shot plays effect_cameras[player->effect_camera] once
 * and holds its last frame */
void effect_player_view(PlayerView *view, Player *player);
/* follow the skater as player->view_action says */
void track_player_view(PlayerView *view, Player *player);
/* take at once the fixed camera of player->view_region, the trigger region
 * that holds the skater. collision/regions.h gives the region's rules */
void region_player_view(PlayerView *view, Player *player);
/* play the skater's clip for mode, which is VIEW_MODE_STAGE, VIEW_MODE_FINISH
 * or VIEW_MODE_DEFEAT. a finish or defeat clip holds its last frame. at its
 * last frame, a stage clip moves the view to VIEW_MODE_RESET and clears
 * player->stage_view. every clip must have a frame */
void play_player_view(PlayerView *view, Player *player, int mode);
/* align_player_view places the desired eye and aim at once, at
 * player_camera_offset and player_camera_target_offset. each follow_ function
 * places the desired aim at once. it eases the desired eye and the field of
 * view toward its preset */
void align_player_view(PlayerView *view, Player *player);
void follow_player_wall(PlayerView *view, Player *player);
void follow_player_grind(PlayerView *view, Player *player);
void follow_player_low(PlayerView *view, Player *player);
void follow_player_high(PlayerView *view, Player *player);
/* move point the fraction weight of the way to target */
void approach_view_point(Vec3 *point, Vec3 *target, float weight);
/* the overhead view, which tracking takes for a wall close to the skater.
 * while probe_active is still set, view->alternate takes the last probe's eye,
 * or the point it hit. use_alternate then makes it the tick's pose. each call
 * registers the probe again */
void update_view_probe(PlayerView *view, Player *player);
void chase_player_view(PlayerView *view, Player *player);
/* move the eye, the aim and their desired places by
 * player->position_delta */
void move_player_view(PlayerView *view, Player *player);
/* probe_player_view registers two probes to the desired eye. sight starts at
 * the skater's upper_position, and path at the eye. probe_view_ground
 * registers ground, from upper_position to below and beyond player->position,
 * as seen from the desired eye. the scan after this tick's updates fills their
 * hit lists. an inactive view clears them */
void probe_player_view(PlayerView *view, Player *player);
void probe_view_ground(PlayerView *view, Player *player);

#endif

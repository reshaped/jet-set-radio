#ifndef JGR_SCRIPT_PLAYER_H
#define JGR_SCRIPT_PLAYER_H

#include "event/script_actor.h"
#include "menu/player_selection.h"

/* the clip the event skater and the partner start in, and return to when a
 * script positions them. the partner also returns to it after a hold */
enum { SCRIPT_IDLE_CLIP = 112 };
enum { SKATER_SHOW_EFFECT = 1 };
enum { SKATER_NEW, SKATER_LOOP, SKATER_HOLD, SKATER_BLEND };

typedef struct {
    Task task;
    unsigned flags;
    int state, next_state, skater;
    Vec3 position;
    Angles rotation;
    Vec3 scale;
    TextureList *texture;
    Model *model, *shadow;
    Motion *motion, *previous;
    int motion_id;
    KeyMotion *path;
    float frame, previous_frame, path_frame;
    Model *effect_model;
    Motion *effect_motion;
    TextureList *effect_texture;
    float effect_frame, blend_frames;
    SoundEffect *sound;
    int sound_ticks;
    float accessory_matrix[4][4];
    signed char accessory;
    int reserved;
    Model *extra_model;
    Motion *extra_motion;
    TextureList *extra_texture;
    float extra_frame;
    /* the one-frame pose the body and shadow draw, filled each tick */
    Motion *pose;
} ScriptPlayer;

/* the event skater, a child of the camera parent, or null when there is
 * none */
extern ScriptPlayer *script_player;

void set_camera_cleanup_flags(int flags);

/* make the event skater the scene's selected skater, in its normal model,
 * starting in SCRIPT_IDLE_CLIP. a scene must exist. init allocates pose, which
 * destroy frees */
void init_script_player(ScriptPlayer *player);
void destroy_script_player(ScriptPlayer *player);
void update_script_player(ScriptPlayer *player);
void draw_script_player(ScriptPlayer *player);
/* 1 when motion_id, the last clip selected by number, takes the alternate
 * model */
int player_clip_is_alternate(ScriptPlayer *player);
/* select clip id by number. the outgoing clip and its frame become the next
 * blend's source. during a blend, that frame is 0 */
void select_player_motion(ScriptPlayer *player, int id);
/* select motion itself. the outgoing clip and its frame become the next
 * blend's source, even during a blend. motion_id keeps the last clip selected
 * by number. the blend's curve, the steps and the clip effects follow
 * motion_id */
void select_player_clip(ScriptPlayer *player, Motion *motion);
int script_player_blending(ScriptPlayer *player);
void blend_script_player(ScriptPlayer *player, int next_state);
void script_player_steps(ScriptPlayer *player, int id);
/* set *out to where show_script_player_effect's effect draws:
 * script_effect_offset moved by the position keys at frame of 8 tracks. those
 * are tracks 0, 1, 8, 9 and 12 to 15. the clip must have 16 tracks, and each of
 * those 8 needs position keys through frame, or none */
void script_player_effect_position(Vec3 *out, ScriptPlayer *player);
/* draw show_script_player_effect's effect, then the effect of clip
 * motion_id, if it has one. a clip's effect loads its model into
 * effect_model, which show_script_player_effect's effect also draws */
void draw_script_player_effects(ScriptPlayer *player);
void set_player_accessory(ScriptPlayer *player, int index);
/* fill pose with the clip at frame. during a blend, pose mixes the outgoing
 * clip at previous_frame with the clip's first frame. the first frame's
 * weight is frame / blend_frames, mapped through motion_id's curve where it
 * has one */
void sample_script_player(ScriptPlayer *player);
/* move the lead skater to position at speed, turned to rotation, in motion's
 * pose at frame. without TASK_PLAYER, the original never returns and the
 * port does nothing */
void place_player_in_pose(Vec3 *position, Angles *rotation, Motion *motion,
                          float frame, float speed);

void create_script_player(void);
/* stop any path, and put the event skater at (x, y, z) in SCRIPT_IDLE_CLIP.
 * the position, path, hold, loop and effect commands need an event skater.
 * the others do nothing without one */
void position_script_player(float x, float y, float z);
/* start the event skater on path. it follows path once and keeps its last
 * transform. path must stay valid while the event skater follows it */
void set_script_player_path(KeyMotion *path);
/* blend into clip id over duration / MOTION_STEP frames, at 30 a second. a
 * hold then plays the clip once and stops on its last frame, and a loop
 * repeats it. the event skater draws the alternate model for a clip that
 * takes it. the _clip forms take the clip itself, and draw the alternate
 * model when alternate is nonzero */
void hold_script_player(int id, float duration);
void hold_script_player_clip(Motion *clip, int alternate, float duration);
void loop_script_player(int id, float duration);
void loop_script_player_clip(Motion *clip, int alternate, float duration);
/* have the camera parent call apply_script_player_pose when the cleanup
 * script ends */
void request_script_player_pose(void);
/* draw the EFFECT_SPRAY player effect at script_player_effect_position,
 * until hide_script_player_effect */
void show_script_player_effect(void);
void hide_script_player_effect(void);
/* play sound id from its bank in script_player_banks, at the event skater.
 * id must be below SCRIPT_SOUNDS. the sound follows the event skater for
 * ticks ticks, or for good when ticks is 0 or less. a sound that starts
 * replaces the event skater's last one */
void play_script_player_sound(int id, int ticks);
void change_player_accessory(int index);
/* move the lead skater to the event skater, in its clip at its frame, at
 * speed 0. the lead skater faces the event skater's rotation. where the clip's
 * root track has rotation keys, their yaw at that frame turns it further.
 * without an event skater, this does nothing */
void apply_script_player_pose(void);
void set_script_player_view(Camera *camera);

#endif

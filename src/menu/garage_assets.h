#ifndef JGR_MENU_GARAGE_ASSETS_H
#define JGR_MENU_GARAGE_ASSETS_H

#include "draw/sprite_quad.h"
#include "save/settings.h"
#include "task/task.h"
#include "draw/sprites.h"
#include "motion/motion.h"

extern Model **garage_room_model;
extern Model *garage_furniture;
extern TextureList *garage_texture;
extern KeyMotion **garage_room_motion;
extern Camera garage_camera;
extern Camera garage_challenge_camera;
/* these tables are by skater ID, and the challenge tables by challenge slot.
 * a skater's overlay is its shadow volume. garage_character_cameras is null
 * for a skater with no pose */
extern Camera *garage_character_cameras[GARAGE_SKATERS];
extern Model **garage_origins[GARAGE_SKATERS];
extern Model **garage_character_models[GARAGE_SKATERS];
extern Model **garage_overlay_models[GARAGE_SKATERS];
extern TextureList *garage_character_textures[GARAGE_SKATERS];
extern Model **garage_challenge_models[GARAGE_SKATERS];
extern TextureList *garage_challenge_textures[GARAGE_SKATERS];
/* each time a skater's idle motion ends, garage_active_motions picks the
 * next. it takes motion a three times in four, and motion b otherwise.
 * garage_frames holds each motion's frame. the challenge screen indexes both
 * tables by challenge slot instead, so its slot 12 is Pots */
extern Motion **garage_active_motions[GARAGE_SKATERS];
extern Motion **garage_idle_motions_a[GARAGE_SKATERS];
extern Motion **garage_idle_motions_b[GARAGE_SKATERS];
extern Motion **garage_select_motions[GARAGE_SKATERS];
extern Motion **garage_challenge_motions[GARAGE_SKATERS];
extern float garage_frames[GARAGE_SKATERS];

/* garage_borders' sprite 0 is the top border and sprite 1 the bottom.
 * garage_second_heading heads the rival's pick. the right-hand label moves
 * so its first sprite starts where garage_right_anchor's does */
extern SpriteList *garage_heading;
extern SpriteList *garage_second_heading;
extern SpriteList *garage_footer;
extern SpriteList *garage_borders;
extern SpriteList *garage_right_anchor;
extern SpriteList *garage_map_title;
extern SpriteList *garage_map_background;

/* the Combo and Cube screen's tables, Combo first. garage_mode_skaters holds
 * their skater IDs */
extern SpriteList **garage_mode_headings[2];
extern SpriteList **garage_mode_numbers[2];
extern Model **garage_mode_eyes[2];
extern Model **garage_mode_targets[2];
extern int garage_mode_skaters[2];

/* garage_challenge_camera follows garage_challenge_track, and the challenger
 * stands at garage_challenge_origin */
extern Model *garage_challenge_origin;
extern KeyMotion *garage_challenge_track;
extern SpriteList *garage_challenge_heading;
extern SpriteList *garage_challenge_prompt;
extern SpriteList *garage_challenge_yes;
extern SpriteList *garage_challenge_no;
extern SpriteList *garage_challenge_choice;

extern Model *garage_music_model;
extern Model *garage_music_cover;
extern Motion *garage_music_motion;
extern Vec3 garage_music_translation;
extern Vec3 garage_music_scale;
extern const char **garage_track_titles;
extern const char **garage_track_artists;

/* the model and its overlay share the motion and frame. draw_garage_fade
 * blends motion base into other by weight */
void draw_garage_skater(Model *model, Model *overlay, Motion *motion,
                        float frame);
void draw_garage_overlay(Model *model, Model *overlay, Motion *motion,
                         float frame);
void draw_garage_skaters(Task *task);
void draw_garage_fade(Model *model, Model *overlay, Motion *base, float frame,
                      Motion *other, float other_frame, float weight);
/* draw_garage_display and draw_garage_alternate draw the props that story
 * progress puts in the room */
void draw_garage_display(void);
void draw_garage_alternate(void);
void draw_garage_stats(Task *task, int current);

/* where draw_garage_stats puts the three stat labels, for each language */
extern SpritePoint *garage_mode_positions[6];

/* a skater's model draws only while a sphere about garage_culling_center, in
 * the model's own space, is in view. its overlay draws regardless */
extern Vec3 garage_culling_center;
extern Model *garage_display_origin;
extern Model *garage_display_model_a;
extern Model *garage_display_model_b;
extern Model *garage_display_model_c;
extern Motion *garage_display_motion_a;
extern Motion *garage_display_motion_b;
extern Motion *garage_display_motion_c;

/* the carousel's camera tracks. in the first story the carousel uses
 * menu_alternate_track once Shibuya 3 is cleared and Combo is available. it
 * goes back when Grind Square is cleared */
extern KeyMotion *menu_camera_track;
extern KeyMotion *menu_alternate_track;
extern SpriteList *menu_marker;

#endif

#ifndef JGR_PLAYER_GRAFFITI_H
#define JGR_PLAYER_GRAFFITI_H

#include "player/player_hits.h"
#include "graffiti/graffiti_score.h"
#include "event/attract.h"
#include "player/graffiti_gestures.h"
#include "player/player.h"
#include "stages/stage_targets.h"

enum SprayState {
    SPRAY_SETUP = 0,
    SPRAY_WAIT_FOR_GESTURE = 1,
    SPRAY_PAINTING = 2,
    SPRAY_WAIT_FOR_PROMPT = 3
};

enum GestureState { GESTURE_FIND_START = 0, GESTURE_TRACE_ARC = 1 };

enum { GESTURE_WAIT, GESTURE_ACTIVE, GESTURE_COMPLETE, GESTURE_MISSED };

#ifdef NONMATCHING
/* select_graffiti_camera's choice in the port: the next camera in
 * Player.camera_order that mask permits and Player.used_cameras lacks.
 * used_cameras starts over once it holds every permitted camera. a mask that
 * permits none gives camera 0. the original never returns there */
static inline int next_graffiti_camera(Player *player, unsigned mask)
{
    unsigned i;
    mask &= GRAFFITI_CAMERA_MASK;
    if (!mask) {
        return 0;
    }
    if (!(mask & ~player->used_cameras)) {
        player->used_cameras = 0;
    }
    for (i = 0; i < GRAFFITI_CAMERA_COUNT; ++i) {
        unsigned camera, bit;
        player->camera_index =
            (player->camera_index + 1) % GRAFFITI_CAMERA_COUNT;
        camera = player->camera_order[player->camera_index];
        bit = 1U << camera;
        if ((mask & bit) && !(player->used_cameras & bit)) {
            player->used_cameras |= bit;
            return camera;
        }
    }
    return 0;
}
#endif

/* start the gesture effect under parent, or under the TASK_HUD_ROOT task
 * when parent is null. it returns null while one is live. with a null parent
 * and no TASK_HUD_ROOT task, the original never returns and the port returns
 * null. a negative ticks ends the effect on its first update. any other
 * keeps it 60 ticks, whatever its value */
Task *create_gesture_effect(Task *parent, int ticks);

/* start spraying Player.target, which must be set, at the target's next
 * stroke. the skater stops, and update_player_graffiti takes over */
void start_player_graffiti(Player *player);
void update_player_graffiti(Player *player);

/* match this tick's stick against the stroke's current gesture, while
 * Player.gesture_angle and gesture_length still hold the last tick's. it
 * returns GESTURE_WAIT while an arc waits for its start. GESTURE_MISSED means
 * the stick turned back on an arc, or fell to STICK_AT_REST or less during one.
 * GESTURE_COMPLETE means the sequence's last gesture is done. GESTURE_ACTIVE
 * covers the rest */
int read_graffiti_gesture(Player *player);

/* set Player.motion at random to a pose the current gesture's motion mask
 * permits, from Player.effect_camera's table */
void choose_gesture_motion(Player *player);
/* add to Player.stroke_progress on each tick of a
 * PLAYER_MOTION_STROKE_PROGRESS pose. the step is the gesture's share of
 * STROKE_COMPLETE over the pose's frame count. the target's progress rises to
 * the sum where it is lower */
void advance_graffiti_paint(Player *player);
void choose_spray_idle(Player *player);
void choose_spray_start(Player *player);
void choose_spray_miss(Player *player);

/* spend a can, and make update_player_graffiti wait for the prompt's task to
 * end. a miss keeps the stroke and sets Player.graffiti_sequence back to 0. a
 * completed stroke moves the target's stroke and the sequence on */
void miss_graffiti_stroke(Player *player);
void complete_graffiti_stroke(Player *player);

/* release Player.target, which is marked completed if every stroke is done,
 * and delete the prompt and point tasks. exit_graffiti also jumps when jump is
 * set, or skates on */
void exit_graffiti(Player *player, int jump);
void interrupt_graffiti(Player *player);
/* skate on, as exit_graffiti does without jump */
void resume_after_graffiti(Player *player);

/* call out a finished gesture. the last gesture of the target's last stroke
 * plays play_player_voice_0_or_1, and any other play_player_voice_7_to_9 */
void voice_graffiti_gesture(Player *player, GraffitiSequence *sequence);

/* create the stroke's prompt as the skater's child task, with ID
 * Player.prompt_task. its popups take free IDs from prompt_task + 1 to
 * last_point_task. no prompt may still hold prompt_task, or register_task
 * never returns */
void create_graffiti_prompt(Player *player);

#endif

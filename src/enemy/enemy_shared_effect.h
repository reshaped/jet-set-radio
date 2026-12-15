#ifndef JGR_ENEMY_SHARED_EFFECT_H
#define JGR_ENEMY_SHARED_EFFECT_H

#include "enemy/enemy_resources.h"
#include "runtime.h"
#include "draw/matrix.h"
#include "draw/ninja_state.h"
#include "motion/aim.h"
#include "motion/enemy_view.h"
#include "player/player.h"
#include "collision/body_model.h"
#include "sound/effect_ids.h"
#include "enemy/enemy_sound.h"
#include "sound/playback.h"

/* EnemyEffect.mode. every effect first tests the line from its position to
 * target against scenery */
enum BeamMode {
    /* shows where the line is blocked. on a clear line, it shows where
     * probe_enemy_effect_ground finds ground near the skater */
    BEAM_GROUND,
    /* as BEAM_GROUND, but on a clear line it first tests its body against the
     * skater. a hit ends it. init_enemy_beam_effect makes it a BEAM_GROUND
     * while the skater has hit_timer left and enemy_can_target_player() is
     * false */
    BEAM_HIT,
    /* sets *result to 1 if the line is blocked, and ends either way */
    BEAM_PROBE
};
enum BeamState {
    BEAM_AIM,
    BEAM_CHECK_LINE,
    BEAM_CHECK_BODY,
    BEAM_CHECK_GROUND,
    BEAM_PLACE,
    BEAM_ANIMATE,
    BEAM_FINISH,
    BEAM_STATE_COUNT
};
enum { BEAM_HIDDEN = 1 };

typedef struct {
    Task task;
    int state;
    Vec3 position, origin, target;
    Angles rotation;
    unsigned flags;
    unsigned short type, mode;
    int *result;
    Model *model;
    Motion *motion;
    float frame;
    Segment *segment;
    Hit *line_hit;
    CollisionBody *body;
    Hit *body_hits;
    SoundEffect *sound;
} EnemyEffect;

#define EFFECT(t) ((EnemyEffect *)(t))

/* the body of an effect that isn't a probe, a sphere of radius 0.1 */
extern CollisionModel enemy_shared_sphere_model;
extern TaskCallback enemy_shared_states[BEAM_STATE_COUNT];
extern Angles enemy_shared_initial_angles;
/* start an effect under TASK_HUD_ROOT, if one is alive. *result becomes 0, and
 * a BEAM_PROBE sets it to 1 once its line test finds the line blocked. result
 * must outlive the effect, and may be null but for a probe */
void create_enemy_beam_effect(Vec3 *position, Vec3 *target, int mode,
                              unsigned type, int *result);

void init_enemy_beam_effect(Task *task, void *arg);
void destroy_enemy_beam_effect(Task *task);
void update_enemy_beam_effect(Task *task);
void draw_enemy_beam_effect(Task *task);
void enemy_shared_effect_aim(Task *);
void enemy_effect_probe_line(Task *);
void enemy_effect_check_body(Task *);
void enemy_effect_check_ground(Task *);
void enemy_effect_place(Task *);
void enemy_effect_advance_motion(Task *);
void enemy_effect_finish(Task *);

/* register the segment that finds where an effect lands near the skater. it
 * lies 5 to 15 units out from the skater's effect_position, in a random
 * direction. it runs down from 5 to 15 units below that height.
 * place_enemy_effect reads its hit */
void probe_enemy_effect_ground(Task *task);
void place_enemy_effect(Task *task);
void register_enemy_effect_body(Task *task);

#endif

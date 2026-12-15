/* Denki, ENEMY_ELECTRIC. setup_denki creates a Denki under the placement's
 * EnemyTask, its owner. Denki charges, then releases a burst of waves. each
 * wave is a DenkiWave, which child.h declares */
#ifndef JGR_DENKI_H
#define JGR_DENKI_H

#include "enemy/enemy_resources.h"
#include "enemy/enemy_tracking.h"
#include "runtime.h"
#include "motion/vector.h"
#include "ninja_memory.h"
#include "enemy/enemy_group.h"
#include "player/player.h"
#include "draw/matrix.h"
#include "sound/effect_ids.h"
#include "sound/playback.h"
#include "enemy/enemy_sound.h"
#include "enemy/enemy_sound_slots.h"
#include "collision/body_model.h"

/* Denki.state. update_denki runs its entry of denki_states each tick.
 * DENKI_WAIT_FOR_ACTIVATION alone answers a stop request */
enum {
    DENKI_START,
    /* Denki shows once its fade test has culled it, so it appears out of
     * view. a stop request before then ends it */
    DENKI_WAIT_FOR_ACTIVATION,
    /* polls poll_enemy_trigger each tick once owner->timer runs out */
    DENKI_CHARGE,
    DENKI_WAIT_FOR_WINDUP, /* until DENKI_ANIM_WINDUP ends */
    DENKI_RELEASE_WAVES, /* releases the first wave on its first tick */
    DENKI_COOLDOWN, /* until DENKI_ANIM_RESET ends */
    DENKI_STATE_COUNT
};

/* Denki.animation, which is also its clip's index in denki_motions.
 * animate_denki runs its entry of denki_motion_steps each tick, after the
 * state's */
enum {
    DENKI_ANIM_START, /* becomes DENKI_ANIM_IDLE as its clip ends */
    DENKI_ANIM_IDLE,
    DENKI_ANIM_WINDUP, /* becomes DENKI_ANIM_RELEASE as its clip ends */
    DENKI_ANIM_RELEASE,
    DENKI_ANIM_RESET, /* becomes DENKI_ANIM_START as its clip ends */
    DENKI_ANIM_COUNT
};

/* DenkiWave.state. update_denki_wave runs its entry of denki_wave_states
 * each tick */
enum {
    /* a wave's first tick, which reads no hits, since no tick has registered
     * the probe or the body */
    DENKI_WAVE_START,
    /* until the wave loses the ground or hits the skater. a hit sets the
     * skater's speed to 0 and flips its grind_stance */
    DENKI_WAVE_FOLLOW_GROUND,
    DENKI_WAVE_FINISH, /* plays denki_extra_motion_1, the hit's clip, once */
    DENKI_WAVE_REMOVE, /* deletes the wave */
    DENKI_WAVE_STATE_COUNT
};

/* Denki's bit of its owner's EnemyTask.flags: draw_denki's last fade test
 * culled it */
enum { DENKI_CULLED = 0x10000 };

/* codes for play_enemy_sound: samples 0, 1 and 6 of group 22,
 * ENEMY_ELECTRIC's bank */
enum {
    DENKI_SFX_WINDUP = 0x160000,
    DENKI_SFX_RELEASE = 0x160001,
    DENKI_SFX_CONTACT = 0x160006
};

/* the counts of denki_part_models, of denki_part_texture's names and of
 * Denki.detail_points */
#define DENKI_PARTS 3
#define DENKI_PART_TEXTURES 10
#define DENKI_DETAIL_POINTS 2

/* the most part_delay grows to, as an int and as a float. a source that uses
 * them includes timing.h */
#define DENKI_PART_DELAY_MAX (2 * GAME_TICKS_PER_SECOND)
#define DENKI_PART_DELAY_MAX_F (2.0F * GAME_TICKS_PER_SECOND)

/* the bounds of Denki.detail_scale */
#define DENKI_DETAIL_SCALE_MIN 0.1F
#define DENKI_DETAIL_SCALE_MAX 1.5F

/* Denki and a wave register their bodies while the skater is nearer than
 * DENKI_CONTACT_DISTANCE. farther, but nearer than DENKI_REFRESH_DISTANCE,
 * they only refresh the bodies' positions */
#define DENKI_CONTACT_DISTANCE 50.0F
#define DENKI_REFRESH_DISTANCE 70.0F

/* motion_points poses joint1 and detail_points each update, in Denki's model
 * space */
typedef struct {
    Task task;
    EnemyTask *owner;
    int state, reserved;
    unsigned released; /* the waves of this burst released so far */
    TextureList *textures;
    Model *model, *lod_model, *shadow;
    Motion *motion;
    float frame;
    int started, animation, previous_animation;
    CollisionBody *capsule, *sphere;
    /* part i shows while part_timers[i] is above 0. it shows at joint1's x
     * and z and at y 0, turned to part_yaws[i]. once the timer falls below
     * -part_delay, update_part_timers restarts it at a new random yaw. a
     * charge shortens part_delay toward 0 each tick, and a burst lengthens it
     * toward DENKI_PART_DELAY_MAX */
    int part_delay, part_timers[DENKI_PARTS], part_yaws[DENKI_PARTS];
    Vec3 joint1;
    /* a copy of denki_part_texture's names, for the part models. draw_denki
     * rotates the first nine one place on each call while the owner has
     * neither ENEMY_DEPARTED nor ENEMY_HIDDEN. update_denki_wave rotates a
     * wave's copy every tick */
    TextureList parts;
    TextureName names[DENKI_PART_TEXTURES];
    /* outside DENKI_COOLDOWN a detail model draws at each. a wave starts at
     * their midpoint */
    Vec3 detail_points[DENKI_DETAIL_POINTS];
    /* detail_scale scales the detail models. a charge grows it by even steps to
     * DENKI_DETAIL_SCALE_MAX. a burst shrinks it by even steps to
     * DENKI_DETAIL_SCALE_MIN */
    float detail_scale, detail_frame;
    SoundEffect *sound;
} Denki;

/* the type of denki_timing. near_range and far_range are the depths
 * set_enemy_fade takes as start and end */
typedef struct {
    float near_range, far_range;
    /* waves is the count a burst releases, release_ticks + 1 ticks apart. a
     * charge counts owner->timer down from charge_ticks before it polls
     * poll_enemy_trigger. a charge after a cooldown counts up to two seconds
     * more */
    unsigned waves, release_ticks, charge_ticks;
} DenkiTiming;

extern DenkiTiming denki_timing;
typedef void (*DenkiState)(Denki *enemy);

extern DenkiState denki_states[DENKI_STATE_COUNT];
/* ends in a null entry at DENKI_ANIM_COUNT, which nothing reads */
extern DenkiState denki_motion_steps[DENKI_ANIM_COUNT + 1];
extern TaskCallback denki_wave_states[DENKI_WAVE_STATE_COUNT];

/* a contact with Denki's capsule reports BODY_ENEMY, and one with its sphere
 * BODY_HEAVY. one with the wave's capsule reports part 25, which
 * PlayerBodyPart doesn't name */
extern CollisionModel denki_capsule_model, denki_sphere_model, denki_wave_model;

/* three points, posed on joints 1, 9 and 11 into Denki.joint1 and
 * detail_points. every Denki shares the table, so update_denki points each
 * dst at its own Denki before it calls motion_points */
extern JointPoints *denki_joints;
/* the sphere draw_denki tests with set_enemy_fade */
extern BoundingSphere denki_bounds;

/* a Denki's callbacks. update_denki and draw_denki do nothing once the owner
 * has ENEMY_DEPARTED. draw_denki sets or clears DENKI_CULLED by
 * set_enemy_fade, and does nothing more while the owner has ENEMY_HIDDEN */
void init_denki(Task *task);
void destroy_denki(Task *);
void update_denki(Task *);
void draw_denki(Task *);

/* register the capsule, and outside DENKI_COOLDOWN the sphere. with the skater
 * farther off, only refresh both, as DENKI_CONTACT_DISTANCE says. do nothing
 * while the owner has DENKI_CULLED or ENEMY_HIDDEN */
void register_denki_collision(Denki *);
/* pose Denki by its animation's callback, and loop the detail models' clip,
 * unless the owner has ENEMY_DEPARTED or ENEMY_HIDDEN. a new animation starts
 * at frame 0, with started 0 */
void animate_denki(Denki *);

/* start a wave at position, a world position the wave copies, facing yaw. the
 * wave is a child of the TASK_HUD_ROOT task, and none starts without one */
void spawn_denki_wave(Vec3 *position, int yaw);

/* the entries of denki_states, in state order */
void denki_start(Denki *);
void denki_wait_for_activation(Denki *);
void denki_charge(Denki *);
void denki_wait_for_windup(Denki *);
void denki_release_waves(Denki *);
void denki_cooldown(Denki *);

/* the entries of denki_motion_steps, in animation order */
void denki_motion_start(Denki *);
void denki_motion_idle(Denki *);
void denki_motion_windup(Denki *);
void denki_motion_release(Denki *);
void denki_motion_reset(Denki *);

/* the entries of denki_wave_states, in state order */
void denki_wave_start(Task *);
void denki_wave_follow_ground(Task *);
void denki_wave_finish(Task *);
void denki_wave_remove(Task *);

#endif

#ifndef JGR_POLICE_BIKE_STATES_H
#define JGR_POLICE_BIKE_STATES_H

#include "enemy/vehicle/maneuver.h"

/* each BIKE_ENTER action pauses the route and enters its state. it then slows
 * the bike to a stop while it stays there */
enum BikeAction {
    BIKE_ENTER_IMPACT_A = DRIVER_EXIT_TURN + 1,
    BIKE_ENTER_IMPACT_B, /* it also sets the bike's speed to 3 as it enters */
    BIKE_START_POSE,
    BIKE_ADVANCE_RECOVERY,
    BIKE_STOP,
    BIKE_TURN_SOUND,
    BIKE_ENTER_SELECTED /* its state is the selected_state a hit chose */
};

enum BikeState {
    BIKE_START,
    BIKE_WAIT,
    BIKE_IMPACT_A,
    BIKE_IMPACT_B,
    BIKE_IMPACT_C,
    BIKE_IMPACT_D,
    BIKE_TURN_IMPACT_A,
    BIKE_TURN_IMPACT_B,
    BIKE_BLEND_TURN_A,
    BIKE_BLEND_TURN_B,
    BIKE_IDLE,
    BIKE_BEGIN_TURN_A,
    BIKE_BEGIN_TURN_B,
    BIKE_POSE_HOLD, /* until the bike lands, then BIKE_POSE_FINISH */
    BIKE_POSE_START, /* then BIKE_POSE_LOOP */
    BIKE_POSE_LOOP, /* until BIKE_ADVANCE_RECOVERY, then BIKE_POSE_FINISH */
    BIKE_POSE_FINISH /* then BIKE_IDLE */
};

enum BikeClip {
    BIKE_CLIP_IMPACT_A,
    BIKE_CLIP_IMPACT_B,
    BIKE_CLIP_IMPACT_C,
    BIKE_CLIP_IMPACT_D,
    BIKE_CLIP_TURN_IMPACT_A,
    BIKE_CLIP_TURN_IMPACT_B,
    BIKE_CLIP_BLEND_TURN_A,
    BIKE_CLIP_BLEND_TURN_B,
    BIKE_CLIP_IDLE,
    BIKE_CLIP_LAYER,
    BIKE_CLIP_BEGIN_TURN_A,
    BIKE_CLIP_BEGIN_TURN_B,
    BIKE_CLIP_POSE_HOLD,
    BIKE_CLIP_POSE_START,
    BIKE_CLIP_POSE_LOOP,
    BIKE_CLIP_POSE_FINISH
};

/* where hit_direction_police_bike finds a hit's other body: ahead of the bike,
 * or to its A or B side */
#define BIKE_HIT_FRONT 0
#define BIKE_HIT_SIDE_A 1
#define BIKE_HIT_SIDE_B 2
#define BIKE_HIT_SIDES 3

typedef struct {
    int state[BIKE_HIT_SIDES];
} PoliceBikeContactStates;

/* indexed by BIKE_HIT_FRONT, BIKE_HIT_SIDE_A or BIKE_HIT_SIDE_B: the state a
 * BODY_VEHICLE hit from that side chooses */
extern PoliceBikeContactStates police_bike_contact_states;

typedef struct PoliceBike PoliceBike;
typedef void (*PoliceBikeState)(PoliceBike *);

enum {
    POLICE_BIKE_ACTION_COUNT = BIKE_ENTER_SELECTED + 1,
    POLICE_BIKE_STATE_COUNT = BIKE_POSE_FINISH + 1
};

/* indexed by BikeState. update_vehicle_police_bike calls the handler for the
 * bike's state once a tick. the slot past BIKE_POSE_FINISH is null, and
 * nothing reads it */
extern PoliceBikeState police_bike_states[POLICE_BIKE_STATE_COUNT + 1];

void police_bike_start(PoliceBike *);
void police_bike_wait_for_activation(PoliceBike *);
void police_bike_idle(PoliceBike *);
void police_bike_impact_a(PoliceBike *);
void police_bike_impact_b(PoliceBike *);
void police_bike_impact_c(PoliceBike *);
void police_bike_impact_d(PoliceBike *);
void police_bike_turn_impact_a(PoliceBike *);
void police_bike_turn_impact_b(PoliceBike *);
void police_bike_blend_turn_a(PoliceBike *);
void police_bike_blend_turn_b(PoliceBike *);
void police_bike_begin_turn_a(PoliceBike *);
void police_bike_begin_turn_b(PoliceBike *);
void police_bike_pose_hold(PoliceBike *);
void police_bike_pose_start(PoliceBike *);
void police_bike_pose_loop(PoliceBike *);
void police_bike_pose_finish(PoliceBike *);

/* indexed by driver->action, a DriverTurn or a BikeAction, which each waypoint
 * sets as the bike reaches it. a hit, an obstacle or a handler can set it
 * too */
extern PoliceBikeState police_bike_actions[POLICE_BIKE_ACTION_COUNT];

void police_bike_noop(PoliceBike *);
/* the eight DRIVER_TURN actions share police_bike_select_turn, and the two
 * DRIVER_STEER actions share police_bike_steer_turn. each enters
 * BIKE_BEGIN_TURN_A for an A action and BIKE_BEGIN_TURN_B for a B action */
void police_bike_select_turn(PoliceBike *);
void police_bike_steer_turn(PoliceBike *);
void police_bike_leave_turn(PoliceBike *);
void police_bike_enter_impact_a(PoliceBike *);
void police_bike_enter_impact_b(PoliceBike *);
void police_bike_start_pose(PoliceBike *);
void police_bike_advance_recovery(PoliceBike *);
void police_bike_stop(PoliceBike *);
void police_bike_enter_selected(PoliceBike *);
void police_bike_turn_sound(PoliceBike *);

#endif

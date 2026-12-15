#ifndef JGR_SEDAN_STATES_H
#define JGR_SEDAN_STATES_H

#include "enemy/vehicle/maneuver.h"

typedef struct Sedan Sedan;
typedef void (*SedanState)(Sedan *);

enum {
    SEDAN_ACTION_COUNT = CAR_STOP + 1,
    SEDAN_STATE_COUNT = CAR_COMPLETE + 1
};

/* indexed by CarState. update_vehicle_sedan calls the handler for the
 * sedan's state once a tick. the slot past CAR_COMPLETE is null, and nothing
 * reads it */
extern SedanState sedan_states[SEDAN_STATE_COUNT + 1];

void sedan_start(Sedan *);
void sedan_wait_for_activation(Sedan *);
void sedan_impact(Sedan *);
void sedan_lift(Sedan *);
void sedan_brake(Sedan *);
void sedan_detail_a(Sedan *);
void sedan_detail_b(Sedan *);
void sedan_turned_a(Sedan *);
void sedan_turned_b(Sedan *);
void sedan_finish_turn_a(Sedan *);
void sedan_finish_turn_b(Sedan *);
void sedan_blend_turn_a(Sedan *);
void sedan_blend_turn_b(Sedan *);
void sedan_idle(Sedan *);
void sedan_begin_turn_a(Sedan *);
void sedan_begin_turn_b(Sedan *);
void sedan_complete(Sedan *);

/* indexed by driver->action, which each waypoint sets as the sedan reaches it.
 * a hit or an obstacle can set it too */
extern SedanState sedan_actions[SEDAN_ACTION_COUNT];

void sedan_noop(Sedan *);
/* the eight DRIVER_TURN actions share sedan_select_turn, and the two
 * DRIVER_STEER actions share sedan_steer_turn. each enters CAR_BEGIN_TURN_A for
 * an A action and CAR_BEGIN_TURN_B for a B action */
void sedan_select_turn(Sedan *);
void sedan_steer_turn(Sedan *);
void sedan_leave_turn(Sedan *);
void sedan_phase_brake(Sedan *);
void sedan_enter_impact(Sedan *);
void sedan_enter_selected(Sedan *);
void sedan_stop(Sedan *);

#endif

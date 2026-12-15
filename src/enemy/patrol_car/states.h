#ifndef JGR_PATROL_CAR_STATES_H
#define JGR_PATROL_CAR_STATES_H

#include "enemy/vehicle/maneuver.h"

typedef struct PatrolCar PatrolCar;
typedef void (*PatrolCarState)(PatrolCar *);

enum {
    PATROL_CAR_ACTION_COUNT = CAR_TURN_SOUND + 1,
    PATROL_CAR_STATE_COUNT = CAR_COMPLETE + 1
};

/* indexed by CarState. update_vehicle_patrol_car calls the handler for the
 * car's state once a tick. the slot past CAR_COMPLETE is null, and nothing
 * reads it */
extern PatrolCarState patrol_car_states[PATROL_CAR_STATE_COUNT + 1];

void patrol_car_start(PatrolCar *);
void patrol_car_wait_for_activation(PatrolCar *);
void patrol_car_impact(PatrolCar *);
void patrol_car_lift(PatrolCar *);
void patrol_car_brake(PatrolCar *);
void patrol_car_detail_a(PatrolCar *);
void patrol_car_detail_b(PatrolCar *);
void patrol_car_turned_a(PatrolCar *);
void patrol_car_turned_b(PatrolCar *);
void patrol_car_finish_turn_a(PatrolCar *);
void patrol_car_finish_turn_b(PatrolCar *);
void patrol_car_blend_turn_a(PatrolCar *);
void patrol_car_blend_turn_b(PatrolCar *);
void patrol_car_idle(PatrolCar *);
void patrol_car_begin_turn_a(PatrolCar *);
void patrol_car_begin_turn_b(PatrolCar *);
void patrol_car_complete(PatrolCar *);

/* indexed by driver->action, which each waypoint sets as the car reaches it. a
 * hit, an obstacle or a handler can set it too */
extern PatrolCarState patrol_car_actions[PATROL_CAR_ACTION_COUNT];

void patrol_car_noop(PatrolCar *);
/* the eight DRIVER_TURN actions share patrol_car_select_turn, and the two
 * DRIVER_STEER actions share patrol_car_steer_turn. each enters
 * CAR_BEGIN_TURN_A for an A action and CAR_BEGIN_TURN_B for a B action */
void patrol_car_select_turn(PatrolCar *);
void patrol_car_steer_turn(PatrolCar *);
void patrol_car_leave_turn(PatrolCar *);
void patrol_car_phase_brake(PatrolCar *);
void patrol_car_enter_impact(PatrolCar *);
void patrol_car_enter_selected(PatrolCar *);
void patrol_car_stop(PatrolCar *);
void patrol_car_turn_sound(PatrolCar *);

#endif

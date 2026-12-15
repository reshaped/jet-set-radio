#ifndef JGR_VEHICLE_MANEUVER_H
#define JGR_VEHICLE_MANEUVER_H

#include "task/trail.h"

/* the driver takes these commands from its waypoints. every A command is
 * odd, so the handlers test its side with DRIVER_TURN_45_A, the low bit.
 * each B turns its A's angle the other way. a turn holds until
 * DRIVER_EXIT_TURN, but DRIVER_STEER_135_A or _B leaves the route and slows
 * to a stop */
enum DriverTurn {
    DRIVER_COAST,
    DRIVER_TURN_45_A,
    DRIVER_TURN_45_B,
    DRIVER_TURN_67_5_A,
    DRIVER_TURN_67_5_B,
    DRIVER_TURN_90_A,
    DRIVER_TURN_90_B,
    DRIVER_TURN_135_A,
    DRIVER_TURN_135_B,
    DRIVER_STEER_135_A,
    DRIVER_STEER_135_B,
    DRIVER_EXIT_TURN
};

/* the patrol car and the sedan share these actions, states and clips. the
 * sedan's action table stops at CAR_STOP */
enum CarAction {
    CAR_PHASE_BRAKE = DRIVER_EXIT_TURN + 1,
    CAR_ENTER_IMPACT,
    CAR_ENTER_SELECTED,
    CAR_STOP,
    CAR_TURN_SOUND
};

enum CarState {
    CAR_START,
    CAR_WAIT,
    CAR_IMPACT,
    CAR_LIFT,
    CAR_BRAKE,
    CAR_DETAIL_A,
    CAR_DETAIL_B,
    CAR_TURNED_A,
    CAR_TURNED_B,
    CAR_FINISH_TURN_A,
    CAR_FINISH_TURN_B,
    CAR_BLEND_TURN_A,
    CAR_BLEND_TURN_B,
    CAR_IDLE,
    CAR_BEGIN_TURN_A,
    CAR_BEGIN_TURN_B,
    CAR_COMPLETE
};

enum CarClip {
    CAR_CLIP_IMPACT,
    CAR_CLIP_LIFT,
    CAR_CLIP_BRAKE,
    CAR_CLIP_DETAIL_A,
    CAR_CLIP_DETAIL_B,
    CAR_CLIP_TURNED_A,
    CAR_CLIP_TURNED_B,
    CAR_CLIP_FINISH_TURN_A,
    CAR_CLIP_FINISH_TURN_B,
    CAR_CLIP_BLEND_TURN_A,
    CAR_CLIP_BLEND_TURN_B,
    CAR_CLIP_IDLE,
    CAR_CLIP_BEGIN_TURN_A,
    CAR_CLIP_BEGIN_TURN_B,
    CAR_CLIP_LAYER
};

/* the clip a patrol car part loops in a police or riot police roadblock */
#define CAR_CLIP_ROADBLOCK 15

/* grounded's bits in settle_patrol_car and settle_sedan, set when a hit lies
 * below rear[0] or rear[1] */
#define REAR_0_GROUNDED 1
#define REAR_1_GROUNDED 2
#define REAR_GROUNDED_MASK 3

/* the detail model falls from the car's origin at DETAIL_FALL_SPEED, 10 km/h
 * in decimetres a tick. update_vehicle_detail_patrol_car and
 * update_vehicle_detail_sedan clear the car's detail once the model is more
 * than DETAIL_FALL_DEPTH decimetres down */
#define DETAIL_FALL_SPEED (0.92592597F * MOTION_STEP)
#define DETAIL_FALL_DEPTH 30

/* these index a vehicle's part_models and part_motions */
enum VehiclePartModel { VEHICLE_PART_A, VEHICLE_PART_B, VEHICLE_PART_IDLE };

enum VehicleHitSide {
    VEHICLE_FRONT,
    VEHICLE_REAR,
    VEHICLE_SIDE_A,
    VEHICLE_SIDE_B
};

/* bounds on the angle between a hit's direction and the way to the other
 * body, in 1/65536 turns. CAR_FRONT_ANGLE is 15 degrees and CAR_REAR_ANGLE
 * 175 degrees, each rounded down. hit_direction_patrol_car and
 * hit_direction_sedan return VEHICLE_FRONT below CAR_FRONT_ANGLE and
 * VEHICLE_REAR above CAR_REAR_ANGLE */
#define CAR_FRONT_ANGLE 0xaaa
#define CAR_REAR_ANGLE 0x7c71

/* the texture's u runs from 0.5 at the strip's newest sample to 0 at its
 * oldest. each user sets textures before it creates a trail */
#define TRAIL_SETTINGS                                                         \
    {0,                                                                        \
     1,                                                                        \
     {{1, 1, 1, 1}, {1, 1, 1, 1}},                                             \
     {{1, 1, 1, 1}, {1, 1, 1, 1}},                                             \
     {{0.5F, 0}, {0.5F, 1}},                                                   \
     {{0, 0}, {0, 1}},                                                         \
     1,                                                                        \
     NJD_COLOR_BLENDING_SRCALPHA,                                              \
     NJD_COLOR_BLENDING_ONE}
extern TrailSettings patrol_car_trail, police_bike_trail;

#endif

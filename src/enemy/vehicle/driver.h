/* a patrol car, police bike or sedan runs as two tasks over one EnemyTask.
 * the driver moves it along the route, and the vehicle draws it */
#ifndef JGR_VEHICLE_DRIVER_H
#define JGR_VEHICLE_DRIVER_H

#include "enemy/enemy_group.h"
#include "enemy/enemy_groups.h"

/* these bits share EnemyTask.flags with EnemyFlags. a vehicle's action
 * handlers set VEHICLE_PAUSE_ROUTE, and nothing clears it. a paused driver
 * never resumes its route. nothing tests VEHICLE_WAYPOINT_REACHED */
enum {
    VEHICLE_PAUSE_ROUTE = 0x10000,
    VEHICLE_WAYPOINT_REACHED = 0x20000,
    VEHICLE_ACCELERATING = 0x40000,
    VEHICLE_ACTION_COMPLETE = 0x80000,
    VEHICLE_ACTION_STARTED = 0x100000,
    VEHICLE_REAR_GROUNDED = 0x200000,
    VEHICLE_CULLED = 0x400000,
    VEHICLE_TURNING = 0x800000
};

/* the driver reaches each waypoint at that waypoint's speed, then takes its
 * action. the vehicle runs its action table's entry for action each update */
typedef struct {
    Vec3 position;
    float speed;
    int action;
} VehicleWaypoint;

enum {
    DRIVER_BEGIN_ROUTE,
    DRIVER_WAIT_FOR_PATH,
    DRIVER_FOLLOW_ROUTE,
    DRIVER_PAUSED,
    DRIVER_STATE_COUNT
};

/* the driver keeps distance, ticks and next_action up to date, and nothing
 * acts on them. nothing reads reserved or reserved_position */
typedef struct VehicleDriver VehicleDriver;
struct VehicleDriver {
    Task task;
    EnemyTask *enemy;
    int state, reserved;
    EnemyDrive *drive;
    /* where the driver's state sends the enemy. the next update's before
     * moves it there, or to where the front probe hit */
    Vec3 next_position;
    int reserved_position;
    /* the waypoint the driver heads for. the route loops to 0 after the last
     * of count points */
    unsigned index;
    float distance, brake_distance;
    unsigned brake_ticks;
    int ticks;
    unsigned action;
    int next_action;
    /* ticks since the front probe last found ground */
    unsigned airborne_ticks;
    /* the plane normal at the front probe's last hit. the sedan resets it to
     * +y on a tick without ground */
    Vec3 normal;
    /* the most the heading turns in a tick. turn_driver moves it by
     * turn_step toward the angle still to turn, capped at max_turn. the step
     * doubles while VEHICLE_TURNING */
    int turn;
    unsigned count;
    VehicleWaypoint *points;
    /* each update calls before, then the state's entry, then after. the
     * vehicle's before places the enemy from the front probe, and its after
     * probes the way to next_position */
    TaskCallback before, after;
    /* while paused, only steer writes next_position. steer may be null */
    void (*steer)(VehicleDriver *driver);
    Task *vehicle;
};

/* a probe starts RISE above the point it probes from. it ends DROP below
 * the floor it probes to */
#define FRONT_PROBE_RISE 3
#define FRONT_PROBE_DROP 1
#define REAR_PROBE_RISE 5
#define REAR_PROBE_DROP 1

/* the airborne_ticks past which a car's phase_brake moves it to CAR_LIFT,
 * and an idle bike moves to BIKE_POSE_HOLD */
#define AIRBORNE_LIMIT 3

/* a vehicle records its pose for the replay only within RECORD_RANGE
 * decimetres of the skater */
#define RECORD_RANGE 500

/* the most an airborne vehicle rises in a tick, as does a rear point over no
 * ground. it is 30 km/h in decimetres a tick */
#define VEHICLE_MAX_RISE (2.7777779F * MOTION_STEP)

/* update_vehicle_driver runs the entry for VehicleDriver.state each tick.
 * driver_begin_route aims at the second point, so a route needs two */
extern TaskCallback driver_states[DRIVER_STATE_COUNT];
void driver_begin_route(Task *task);
void driver_wait_for_path(Task *task);
void driver_follow_route(Task *task);
void driver_pause(Task *task);

/* adjust_driver_speed moves the speed toward the current waypoint's, braking
 * only within brake_distance. turn_driver returns 1 within the waypoint
 * radius. otherwise it returns 0, with angles stepped toward delta unless
 * the enemy is airborne */
void adjust_driver_speed(Task *task, float distance);
int turn_driver(Task *task, Angles *angles, Vec3 *delta, float distance);

/* init_vehicle_driver starts the driver at DRIVER_BEGIN_ROUTE with no steer
 * callback. the caller of create_task then binds its enemy, drive, route
 * and callbacks. update_vehicle_driver sets ENEMY_GROUP_SIGNAL on the enemy's
 * parent group while VEHICLE_ACTION_COMPLETE is set */
void init_vehicle_driver(Task *task);
void destroy_vehicle_driver(Task *task);
void update_vehicle_driver(Task *task);

/* set_driver_braking sets brake_distance and brake_ticks, the distance and
 * ticks to slow to the current waypoint's speed. set_driver_ticks reads both
 * to count the ticks to that waypoint, so it runs second */
void set_driver_braking(Task *task);
void set_driver_ticks(Task *task);

/* return 0 while the enemy has ENEMY_OBSTACLE. otherwise pass to the next
 * waypoint once within the waypoint radius. then set next_position, and
 * return the horizontal distance to the current waypoint */
float advance_driver(Task *task);

#endif

#ifndef JGR_TANK_GROUP_H
#define JGR_TANK_GROUP_H

#include "enemy/enemy_vehicle.h"
#include "enemy/tank/tank.h"
#include "enemy/squad/squad_member.h"
#include "task/draw.h"

/* TankGroup.state, which indexes tank_states. before a new state's first
 * tick, update_tank_group zeroes phase and ticks */
enum TankGroupState {
    TANK_GROUP_START,
    TANK_GROUP_WAIT_FOR_PATH,
    TANK_GROUP_SELECT_ROUTE,
    TANK_GROUP_FOLLOW_ROUTE,
    TANK_GROUP_WAIT_FOR_RANGE,
    TANK_GROUP_TURN,
    TANK_GROUP_APPROACH_PLAYER,
    TANK_GROUP_ADVANCE_ROUTE
};

typedef struct {
    float acceleration, deceleration, catch_up_speed, gravity, terminal_speed;
    float fade_start, fade_end, arrival_radius;
    int max_steering_step, steering_acceleration;
    float ground_speed_scale;
    int turn_acceleration, max_turn_speed, aim_step;
    float part_spawn_radius, min_shot_range, attack_range;
} TankMovement;

struct TankGroup {
    Task task;
    EnemyTask *owner;
    unsigned short state, previous_state, phase, reserved;
    int ticks;
    TankMovement *movement;
    Vec3 position;
    int waypoint, unused_waypoint;
    float braking_distance;
    unsigned braking_ticks;
    Vec3 normal;
    /* @bug nothing writes target_yaw, so tank_group_select_route compares
     * the heading with yaw 0 */
    int route_step, unused_steps[2], target_yaw;
    /* the number of waypoints in data. tank_group_start reads the first two.
     * the waypoint searches loop until they find one without WAYPOINT_SKIP,
     * so data needs one */
    unsigned count;
    EnemyWaypoint *data;
    Segment *segment;
    Hit *hits;
    int unused_tail;
};

typedef void (*TankGroupAction)(TankGroup *group);

/* a column of n tanks takes tank_formations[n - 1]. point i of the row sets
 * tank i's goal, in the owner's frame turned half a turn. the row ends in one
 * more point, which no tank code reads */
extern Vec3 *tank_formations[5];
extern TankMovement tank_movement;
extern VehicleRanges tank_ranges;
extern EnemyActionTiming tank_timing;
extern TankGroupAction tank_states[8];

void init_tank_group(Task *task);
void destroy_tank_group(Task *task);
void update_tank_group(Task *task);
/* the callbacks of a tank that setup_tank_vehicles puts in a VehicleGroup.
 * they read only the group's enemy, which sits where TankGroup's owner does */
void update_tank_stationary(Tank *tank);
void draw_tank_stationary(Tank *tank);

/* set position a tick along the owner's heading, with vertical_speed added
 * to its height. a grounded owner eases its speed toward the waypoint's, and
 * moves at ground_speed_scale times that speed. an owner outside
 * arrival_radius of owner->target first turns toward it by at most
 * max_steering_step. it returns whether the owner was within arrival_radius
 * before the move */
int advance_tank_route(TankGroup *group);
void calculate_tank_braking(TankGroup *group);
/* return 1 when waypoint is the point nearest the skater, of those without
 * WAYPOINT_SKIP. otherwise set route_step to 1 or -1, the shorter way to the
 * nearest point, and return 0. a point's distance is the leg from it to the
 * next */
/* @bug when it returns 1, route_step keeps its value. the port sets
 * route_step toward whichever of waypoint's neighbors is nearer the skater */
int choose_tank_direction(Task *task);
/* return 1, and keep the target, when choose_tank_direction returns 1. an
 * owner with ENEMY_WAIT_PATH or ENEMY_STOP_REQUEST skips that call. otherwise
 * it steps waypoint by route_step, past points with WAYPOINT_SKIP. it points
 * owner->target there, recomputes the braking and returns 0 */
int choose_tank_waypoint(TankGroup *group);
/* return whether the owner is within attack_range of the skater */
int tank_in_range(TankGroup *group);
/* while the owner moves, check_tank_ground registers a segment from above
 * it down to position. the next tick, read_tank_ground moves the owner to the
 * segment's first hit. its height comes from the first hit whose tag
 * enemy_ignores_hit_tag doesn't ignore. a hit it skips sets ENEMY_OBSTACLE.
 * with no hit left, it sets ENEMY_AIRBORNE and the owner falls */
void read_tank_ground(TankGroup *group);
void check_tank_ground(Task *task);
void move_tank_forward(TankGroup *group);

void tank_group_start(TankGroup *group);
void tank_group_wait_for_path(TankGroup *group);
void tank_group_select_route(TankGroup *group);
void tank_group_follow_route(TankGroup *group);
void tank_group_wait_for_range(TankGroup *group);
/* set TANK_TURN_REQUEST on each tank, then wait until each has cleared it */
void tank_group_turn(TankGroup *group);
void tank_group_approach_player(TankGroup *group);
void tank_group_advance_route(TankGroup *group);

#endif

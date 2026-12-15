/* a roadblock is a VehicleGroup over member Vehicles, which aim and fire,
 * and VehicleParts, which are scenery */
#ifndef JGR_ENEMY_VEHICLE_INIT_H
#define JGR_ENEMY_VEHICLE_INIT_H

#include "enemy/enemy_movement.h"
#include "enemy/enemy_resources.h"
#include "runtime.h"
#include "ninja_memory.h"
#include "enemy/enemy_variant.h"
#include "collision/model.h"
#include "task/trail.h"
#include "task/queue.h"
#include "motion/allocate.h"
#include "archives/relocate.h"
#include "sound/effect_ids.h"

typedef struct {
    Task task;
    Vec3 position;
    Angles rotation;
    unsigned flags;
    BoundingSphere *bounds;
    /* set once update_vehicle_part has fixed the matrix and collision */
    int initialized;
    VehicleGroup *group;
    TextureList *textures;
    Model *model, *secondary, *shadow;
    /* null for a static part. a parachutist's part draws its member's base */
    Motion *motion;
    float frame;
    struct CollisionModel *node;
    CollisionGroup *collision;
    /* create_task zeroes both, so a trail the part lacks stays null */
    Trail *front, *rear;
    Vec3 *front_offsets, *rear_offsets;
} VehiclePart;

/* placement 0 is the group's origin, and each setup places its vehicles
 * from placement 1 on. spawn->count counts placement 0, so a spawn must
 * hold at least one placement */
typedef struct {
    Vec3 position;
    Angles rotation;
    /* setup_patrol_car_squad, setup_riot_police_vehicle_group and
     * setup_killer_vehicle_group place a member where part is 0, and a part
     * elsewhere. setup_parachutist_vehicle_group places both at each
     * placement, and setup_tank_vehicles a tank */
    int part;
} VehicleSpawn;

/* the VehicleSpawn.part that places a member */
#define VEHICLE_SPAWN_MEMBER 0

/* init_vehicle_part and init_riot_police_vehicle_part make a part of this
 * value a patrol car with one trail. any other value makes the
 * patrol_car_extra model, with two */
#define VEHICLE_SPAWN_PATROL_CAR 1

/* the samples in each trail that init_vehicle_part and
 * init_riot_police_vehicle_part create */
#define VEHICLE_PART_TRAIL_SAMPLES 10

/* turn the group's enemy toward the skater, and store the horizontal delta in
 * direction */
void aim_vehicle_group(VehicleGroup *);

/* run the member's state and bake its pose into base. layer turn over motion
 * while turn is non-null. a new state starts at frame 0 with turn cleared */
void animate_vehicle(Task *);
/* add the tilt clip for the member's pitch to base. update_vehicle runs
 * tilt_vehicle after animate_vehicle */
void tilt_vehicle(Task *);
/* set facing to 1, which selects the front clips. where the member's
 * direction and the group's are more than a quarter turn apart, set 0 */
void update_vehicle_facing(Task *);

/* update_vehicle calls the member's callback with its matrix pushed.
 * vehicle_callback sets facing on the tick an attack request moves the
 * member to VEHICLE_ACTION_LOAD_TIMING. the riot police and killer
 * callbacks do nothing */
void vehicle_callback(Task *);
void riot_police_vehicle_callback(Task *);
void killer_vehicle_callback(Task *);

/* init_vehicle_part and init_riot_police_vehicle_part take VehicleSpawn.part
 * as their argument */
void init_vehicle(Task *);
void init_vehicle_part(Task *, void *);
void init_riot_police_vehicle(Task *);
void init_riot_police_vehicle_part(Task *, void *);
void init_killer_vehicle(Task *);
void init_killer_vehicle_part(Task *);
void init_parachutist_vehicle(Task *);
void init_parachutist_vehicle_part(Task *);

/* start the group at VEHICLE_GROUP_START with no sound. the caller of
 * create_task then sets its enemy, ranges and remaining_parts */
void init_vehicle_group(Task *);
void destroy_vehicle_group(Task *);
void update_vehicle_group(Task *);

/* free base, blend, the body and the task's effect ID. a parachutist's part
 * draws base too */
void destroy_vehicle(Task *);
void update_vehicle(Task *);
void draw_vehicle(Task *);

/* update_vehicle_part fixes the part's matrix and collision from its
 * placement on its first update. draw_vehicle_part retires the part from
 * remaining_parts once a stop is requested while it is hidden or culled */
void destroy_vehicle_part(Task *);
void update_vehicle_part(Task *);
void draw_vehicle_part(Task *);

/* a part's command holds its enemy bank from init_vehicle_part_command to
 * destroy_vehicle_part_command */
void init_vehicle_part_command(Task *task, Command *entry);
void destroy_vehicle_part_command(Command *entry);
void draw_vehicle_part_command(Command *entry);

#endif

#ifndef JGR_ENEMY_GROUP_H
#define JGR_ENEMY_GROUP_H

#include "archives/enemy_cache.h"
#include "collision/query.h"

struct StageObject;

/* a spawn's type indexes enemy_setup. the types below ENEMY_BANK_COUNT also
 * index enemy_banks. a later type loads the banks of one or two of those, and
 * ENEMY_CHAIN loads none */
enum EnemyType {
    ENEMY_POLICE = 0,
    ENEMY_RIOT_POLICE = 1,
    ENEMY_DOG = 2,
    ENEMY_KILLER = 3,
    ENEMY_RIOT_WIDE = 4,
    ENEMY_BOMBER = 5,
    ENEMY_STRONGMAN = 6,
    ENEMY_PARACHUTIST = 7,
    ENEMY_ROCKET = 8,
    ENEMY_FLAME = 9,
    ENEMY_TANK = 10,
    ENEMY_PATROL_CAR = 11,
    ENEMY_POLICE_BIKE = 12,
    ENEMY_HELICOPTER = 13,
    ENEMY_SEDAN = 14,
    ENEMY_HEAVY_HELICOPTER = 15,
    ENEMY_SNIPER = 16,
    ENEMY_ONISHIMA = 17,
    ENEMY_LOVE_SHOCKERS = 18,
    ENEMY_POISON_JAM = 19,
    ENEMY_NOISE_TANKS = 20,
    ENEMY_TURBAN = 21,
    ENEMY_ELECTRIC = 22,
    ENEMY_BOMBER_ALT = 23,
    ENEMY_ROCKET_ALT = 24,
    ENEMY_FLAME_ALT = 25,
    ENEMY_POLICE_CAR_SQUAD = 26,
    ENEMY_RIOT_CAR_SQUAD = 27,
    ENEMY_PARACHUTIST_GROUP = 28,
    ENEMY_KILLER_SEDAN_SQUAD = 29,
    ENEMY_TANK_CONVOY = 30,
    ENEMY_CHAIN = 31,
    ENEMY_HEAVY_HELICOPTER_ALT = 32
};

#define ENEMY_GROUP_LOAD 0
#define ENEMY_GROUP_ACTIVE 1
#define ENEMY_GROUP_STOPPING 2

typedef struct {
    unsigned type;
    int variant;
    void *test_data;
    int count;
    void *data;
} EnemySpawn;

enum EnemyGroupFlags {
    ENEMY_GROUP_TRIGGERED = 1,
    ENEMY_GROUP_SIGNAL = 2,
    ENEMY_GROUP_EMPTY = 4
};

typedef struct {
    Task task;
    unsigned short state, flags;
    /* ends at an entry whose type is ~0U. the group waits for the banks of
     * the first entry's type alone. the original takes an empty list's
     * terminator for that type */
    EnemySpawn *spawns;
    struct TargetState *target;
    TextureList *target_textures;
} EnemyGroup;

typedef struct EnemyPath EnemyPath;
struct EnemyPath {
    int index;
    Vec3 *point;
    int is_crossing;
    EnemyPath *next;
};

/* bits of EnemyTask.flags and of ChainPoint.flags. on a ChainPoint,
 * MEMBER_CAN_ATTACK takes ENEMY_MATCH_LEADER's bit */
enum EnemyFlags {
    ENEMY_WAIT_PATH = 0x1,
    ENEMY_ATTACK_REQUEST = 0x2,
    ENEMY_PLAYER_CONTACT = 0x4,
    ENEMY_ATTACK_DISPATCHED = 0x8,
    ENEMY_STOP_REQUEST = 0x10,
    ENEMY_DEPARTED = 0x20,
    ENEMY_MATCH_LEADER = 0x40,
    ENEMY_AIRBORNE = 0x80,
    ENEMY_HIDDEN = 0x100,
    ENEMY_OBSTACLE = 0x200,
    ENEMY_TRIGGERED = 0x1000,
    ENEMY_TARGET_COMPLETE = 0x2000,
    ENEMY_TARGET_SIGNAL = 0x4000,
    ENEMY_AIM_PENDING = 0x20000000,
    ENEMY_AIM_STARTED = 0x40000000
};

/* set with ENEMY_ATTACK_REQUEST on the member or follower asked to attack.
 * the one asked clears it when its attack is over. a leader waits for its
 * followers' bits to clear before it ends a request */
#define ENEMY_ATTACK_PENDING 0x80000000U
/* ChainPoint.flags only. the relay and the action ask only a member that has
 * it */
#define MEMBER_CAN_ATTACK 0x40
/* ChainPoint.flags only. a parachutist has it until it has landed. its squad
 * waits up to ten seconds for that before it plans */
#define MEMBER_PART_ACTIVE 0x100000

typedef struct EnemyTask EnemyTask;
struct EnemyTask {
    Task task;
    Vec3 position;
    Angles rotation;
    float speed;
    float vertical_speed;
    int region;
    EnemyPath *path;
    Vec3 *formation;
    unsigned timer;
    int remaining_actions;
    float distance;
    Vec3 start;
    Angles initial_rotation;
    int count;
    unsigned type;
    int variant;
    void *test_data;
    EnemyPath *storage;
    unsigned flags;
    Vec3 *target;
    Vec3 goal;
    int target_region;
    struct ChainPoint *chain;
    EnemyTask *leader, *follower;
    struct Player *player;
    Vec3 target_position;
    int reserved_target;
    struct TargetState *group_target;
    TextureList *target_textures;
    float target_frame;
    int reserved_tail;
};

typedef struct ChainPoint ChainPoint;
struct ChainPoint {
    Vec3 position;
    Angles rotation;
    float speed;
    Vec3 aim;
    Vec3 velocity;
    float distance;
    int yaw;
    unsigned flags, index;
    Vec3 goal;
    BoundingSphere *bounds;
    Task *task;
    ChainPoint *previous, *next;
};

typedef struct EnemyLink EnemyLink;
struct EnemyLink {
    EnemyTask *enemy;
    EnemyLink *next;
};

/* the live enemies of each type below ENEMY_BANK_COUNT, in the order they
 * were placed. an enemy without a leader drops its attack request while
 * another on its list has one */
extern EnemyLink *enemy_lists[ENEMY_TYPE_COUNT];

/* a path is a ring of count nodes, and count must not be zero. a route runs
 * from enemy->path to the first node whose index is negative */
EnemyPath *allocate_enemy_path(unsigned count);
int start_enemy_path(EnemyTask *enemy);
int poll_enemy_trigger(EnemyTask *enemy);
int build_enemy_patrol_in_range(EnemyTask *enemy, float limit);
/* return the EnemyRouteResult of enemy->target, and rebuild the route when the
 * target changes region */
int update_enemy_route(EnemyTask *enemy);

struct TargetState *attach_enemy_target(Task *task, struct StageObject *object,
                                        TextureList *textures);

/* spawns and the data its entries point to must outlive the group */
EnemyGroup *create_enemy_group(Task *parent, EnemySpawn *spawns);
/* set ENEMY_STOP_REQUEST on each of the group's enemies */
void stop_enemy_group(EnemyGroup *group);
/* set ENEMY_TRIGGERED on each of the group's enemies */
void trigger_enemy_group(EnemyGroup *group);
void init_group_enemy(Task *task, void *arg);
void destroy_group_enemy(Task *task);
void update_group_enemy(Task *task);
void init_enemy_group(Task *);
void destroy_enemy_group(Task *);
void update_enemy_group(Task *);
/* move the slot to the end of enemy_slot_order's resident entries, where
 * assign_enemy_slot looks last. slot_index must be below
 * ENEMY_RESIDENT_SLOTS */
void touch_enemy_slot(unsigned slot_index);

enum EnemyRouteResult { ENEMY_SAME_REGION, ENEMY_OTHER_REGION, ENEMY_OFF_MAP };

typedef int (*EnemyPathTest)(Task *task);

#define ENEMY_PATH_TESTS 6

/* poll_enemy_trigger calls the test that its enemy's variant indexes. each test
 * reads a shape of its own from EnemyTask.test_data */
extern EnemyPathTest enemy_path_tests[ENEMY_PATH_TESTS];
int path_test_world_area(Task *task);
int path_test_facing_cone(Task *task);
int path_test_segment_crossing(Task *task);
int path_test_directed_crossing(Task *task);
int path_test_radius_xz(Task *task);
int path_test_local_area(Task *task);

/* build_enemy_route and build_enemy_patrol write a route into the ring from
 * enemy->path, over the route it held. build_enemy_patrol returns zero when it
 * finds none */
void build_enemy_route(EnemyTask *enemy, int target);
int build_enemy_patrol(EnemyTask *enemy);

#endif

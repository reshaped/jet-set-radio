#ifndef JGR_ENEMY_CACHE_H
#define JGR_ENEMY_CACHE_H

#include "camera/view.h"
#include "task/task.h"
#include "motion/motion.h"
#include "textures/lists.h"

/* a bank is a pair of ENEMY.AFS members: an enemy's textures, then its models
 * and motions. a slot is ENEMY_SLOT_BYTES of enemy_buffer, and holds one
 * loaded bank. an enemy type (enum EnemyType, enemy/enemy_group.h) below
 * ENEMY_BANK_COUNT is a bank's ID. a type from there up uses one or two of
 * those banks, or none */
enum {
    ENEMY_BANK_COUNT = 23,
    ENEMY_TYPE_COUNT = 33,
    ENEMY_SLOT_COUNT = 5,
    ENEMY_RESIDENT_SLOTS = 4, /* the first slots, which alone get banks */
    ENEMY_EFFECT_TYPES = 26,
    ENEMY_EFFECT_ACTORS = 5,
    ENEMY_TEXTURE_GROUP = 7 /* slot 0's texture group. slot n's is n higher */
};

enum { ENEMY_SLOT_BYTES = 0x31000 };

/* ENEMY_REQUESTED has a loader task. ENEMY_READING has its read under way.
 * ENEMY_READY is in a slot and relocated */
enum EnemyBankState {
    ENEMY_UNLOADED,
    ENEMY_REQUESTED,
    ENEMY_READING,
    ENEMY_READY
};

/* ENEMY_SLOT_ACTIVE holds a bank in use. ENEMY_SLOT_UNUSED holds a bank with no
 * users: the bank stays ENEMY_READY until assign_enemy_slot gives the slot to
 * another. ENEMY_SLOT_LOADING is a loader's, until its bank is ready */
enum EnemySlotState {
    ENEMY_SLOT_EMPTY,
    ENEMY_SLOT_ACTIVE,
    ENEMY_SLOT_UNUSED,
    ENEMY_SLOT_LOADING
};

/* state is an EnemyBankState. slot is the last slot the bank was loaded into,
 * or -1 before its first load. unloading leaves slot as it is. previous_slot is
 * slot's value before that load */
typedef struct {
    unsigned char state;
    signed char slot, previous_slot;
    unsigned char reserved;
} EnemyBank;

/* index is the slot's place in enemy_slots. state is an EnemySlotState. type
 * is its bank's ID. offset is its start, in bytes from enemy_buffer */
typedef struct {
    unsigned char index, state, type, reserved;
    unsigned offset;
} EnemySlot;

/* a part of an enemy. each field points at a pointer the program keeps
 * (enemy/enemy_resources.h). the bank's EnemyRebase moves those pointers, and
 * the part follows them. textures or motion can be null */
typedef struct {
    Model **model;
    TextureList **textures;
    Motion **motion;
} EnemyPart;

/* an enemy type's model, textures and shadow, through pointers of the same
 * kind, and its parts. the first three are null in enemy_shared_parts */
typedef struct {
    Model **model;
    TextureList **textures;
    Model **shadow;
    int part_count;
    EnemyPart *parts;
} EnemyResources;

/* relocate a bank that has just been read into a slot (relocate.h). base is
 * the slot's offset from enemy_buffer. old_base is the last slot's offset, or 0
 * on the bank's first load */
typedef void (*EnemyRebase)(unsigned old_base, unsigned base);

/* a scene for create_enemy_effect: where each actor stands, its yaw as
 * rotate_y takes it, and the camera. the effect lasts duration + 1 updates */
typedef struct EnemyEffectScene {
    Vec3 positions[ENEMY_EFFECT_ACTORS];
    int yaw[ENEMY_EFFECT_ACTORS];
    int duration;
    Camera camera;
} EnemyEffectScene;

/* each bank's state, by bank ID. IDs 1 and 4 point at one EnemyBank */
extern EnemyBank *enemy_banks[ENEMY_BANK_COUNT];
/* each bank's users, by bank ID, as retain_enemy_bank counts them */
extern int enemy_bank_refs[ENEMY_BANK_COUNT];

/* the slots, by index. no bank gets the fifth, and STAGE_ENEMY_BUFFER
 * (buffers.h) lies inside it */
extern EnemySlot enemy_slots[ENEMY_SLOT_COUNT];
/* the order assign_enemy_slot tries the resident slots in, the least recently
 * touched first */
extern EnemySlot *enemy_slot_order[ENEMY_SLOT_COUNT];

/* the index of the enemy region that holds the skater, or -1 for none.
 * update_enemy_tracking sets it on each update that finds TASK_PLAYER */
extern int player_region;
/* nonzero while the next add_enemy_point is to empty the point list first.
 * update_enemy_tracking sets it on each update */
extern int enemy_reset_points;

/* each bank's EnemyRebase, by bank ID. the loader calls it once both of the
 * bank's members are read */
extern EnemyRebase enemy_rebase[ENEMY_BANK_COUNT];

/* the resources of types 0 to 25, by type in enemy_by_type, and those of
 * ENEMY_CHAIN, enemy_shared_parts. get_enemy_resources reads them, and checks
 * the type's bank first */
extern EnemyResources enemy_resources[];
extern EnemyResources enemy_shared_parts;
extern EnemyResources *enemy_by_type[];

/* create a loader task under parent for each bank the type uses that is
 * ENEMY_UNLOADED. each type below ENEMY_BANK_COUNT other than
 * ENEMY_RIOT_WIDE requests its own bank. when that bank is ENEMY_READY, its
 * slot is marked ENEMY_SLOT_ACTIVE and touched instead */
void request_enemy_bank(Task *parent, unsigned type);
/* the type's resources, or null while its bank isn't ENEMY_READY. ENEMY_CHAIN
 * has enemy_shared_parts whatever is loaded. types 26 to 30 have none */
/* @bug ENEMY_HEAVY_HELICOPTER_ALT gets enemy_by_type[32], past the table's 27
 * entries. the image holds police_motions[0] there, a Motion pointer */
EnemyResources *get_enemy_resources(unsigned type);

/* the bank's slot, as EnemyBank keeps it: -1 before its first load, and
 * unchanged by unloading */
int enemy_bank_slot(unsigned bank_index);

/* count one more user of each bank the type uses, or one fewer. a release
 * that takes a count to 0 or below resets it to 0. it then marks
 * ENEMY_SLOT_UNUSED the slot the bank was last loaded into */
void retain_enemy_bank(unsigned type);
void release_enemy_bank(unsigned type);
/* mark ENEMY_SLOT_UNUSED each resident slot that is ENEMY_SLOT_ACTIVE and
 * whose bank has no users */
void release_unused_enemy_slots(void);

/* create_enemy_effect, unless queue_busy is set or the type's bank isn't
 * ENEMY_READY: then it does nothing */
void start_enemy_effect(Task *parent, unsigned type, unsigned actor_count,
                        EnemyEffectScene *scene);
/* create a task under parent that plays the scene. it draws actor_count copies
 * of the type's model under the scene's camera. the task keeps pointers into
 * scene, which must outlive it. an actor_count of 0 creates no task. type must
 * be below ENEMY_EFFECT_TYPES, and actor_count at most ENEMY_EFFECT_ACTORS */
/* @bug every actor's shadow is drawn at yaw[1], and its body at its own yaw.
 * yaw[1] must be set even for one actor */
void create_enemy_effect(Task *parent, unsigned type, unsigned actor_count,
                         EnemyEffectScene *scene);

#endif

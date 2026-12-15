#include "archives/buffers.h"
#include "stages/stage_time.h"
#include "task/stage.h"
#include "stages/stage_events.h"
#include "object/area_events.h"
#include "motion/motion.h"
#include "stages/stage_triggers.h"
#include "stages/event_crossings.h"
#include "menu/training.h"

/* a record of the loaded mission as its MISSIONDATA member holds it. the
 * member is read in place at MISSION_DATA_BUFFER. its pointers are stored as
 * SH-4 addresses, ready to use, so the fields keep the member's layout. next
 * is the record after, or null */
typedef struct StageRecord StageRecord;
struct StageRecord {
    int reserved[2];
    int group, id, variant, play_state;
    int primary_id;
    const char *mission_name; /* Shift JIS */
    int partner_id;
    int texture_group;
    int flags;
    int *rank_thresholds;
    AreaEvent **area_scripts;
    CrossingEvent *crossing_events;
    TargetEvent *target_events;
    AreaThreshold *area_thresholds;
    ResultEvent *result_events;
    TrickEvent *trick_events;
    EnemyFlagEvent *first_enemy_flags;
    EnemyFlagEvent *second_enemy_flags;
    SelectionEvent *selection_events;
    StageEvent *first_event_list;
    StageEvent *second_event_list;
    StageEvent *events;
    StageEvent **event_lists;
    int **required_targets;
    int **excluded_targets;
    int **alternate_targets;
    Vec3 spawn_position;
    Angles spawn_rotation;
    Vec3 camera_origin, camera_target;
    int view_mode;
    Vec3 position;
    Angles rotation;
    Vec3 *positions;
    Angles *rotations;
    Vec3 *alternate_positions;
    Angles *alternate_rotations;
    int reserved_after_spawns[2];
    int initial_cell, intro_camera, reserved_after_camera, group_options,
        time_limit;
    TrainingObjective **objectives_by_language;
    StageRecord *next;
};

#define FIRST_STAGE ((StageRecord *)MISSION_DATA_BUFFER)
static StageRecord *stage = FIRST_STAGE;

int select_stage_record(int index)
{
    StageRecord *p = FIRST_STAGE;
    int i = 0;
    do {
        if (i == index) {
            stage = p;
            stage_number = index;
            return 1;
        }
        ++i;
        p = p->next;
    } while (p);
    return 0;
}

int stage_group(void)
{
    return stage->group;
}
int get_stage_id(void)
{
    return stage->id;
}
int stage_variant(void)
{
    return stage->variant;
}
int get_play_state(void)
{
    return stage->play_state;
}

#define STAGE_GETTER(type, member)                                             \
    type stage_##member(void)                                                  \
    {                                                                          \
        return stage->member;                                                  \
    }

STAGE_GETTER(int, primary_id)
STAGE_GETTER(const char *, mission_name)
STAGE_GETTER(int, partner_id)
STAGE_GETTER(int, texture_group)
STAGE_GETTER(int, flags)
STAGE_GETTER(int *, rank_thresholds)
STAGE_GETTER(AreaEvent **, area_scripts)
STAGE_GETTER(CrossingEvent *, crossing_events)
STAGE_GETTER(TargetEvent *, target_events)
STAGE_GETTER(AreaThreshold *, area_thresholds)
STAGE_GETTER(ResultEvent *, result_events)
STAGE_GETTER(TrickEvent *, trick_events)
STAGE_GETTER(EnemyFlagEvent *, first_enemy_flags)
STAGE_GETTER(EnemyFlagEvent *, second_enemy_flags)
STAGE_GETTER(SelectionEvent *, selection_events)
STAGE_GETTER(StageEvent *, first_event_list)
STAGE_GETTER(StageEvent *, second_event_list)
STAGE_GETTER(StageEvent *, events)
STAGE_GETTER(StageEvent **, event_lists)
STAGE_GETTER(int **, required_targets)
STAGE_GETTER(int **, excluded_targets)
STAGE_GETTER(int **, alternate_targets)

Vec3 *stage_spawn_position(void)
{
    return &stage->spawn_position;
}
Angles *stage_spawn_rotation(void)
{
    return &stage->spawn_rotation;
}
Vec3 *stage_camera_origin(void)
{
    return &stage->camera_origin;
}
Vec3 *stage_camera_target(void)
{
    return &stage->camera_target;
}
STAGE_GETTER(int, view_mode)

Vec3 *get_stage_position(void)
{
    if (find_task(TASK_STAGE)) {
        int id = get_stage_area();
        Vec3 *v;
        if (get_play_state() == PLAY_JET_TECHNIQUE) {
            v = alternate_position_at(id);
        } else {
            v = stage_position_at(id);
        }
        stage->position.x = v->x;
        stage->position.y = v->y;
        stage->position.z = v->z;
    }
    return &stage->position;
}

Angles *get_stage_rotation(void)
{
    if (find_task(TASK_STAGE)) {
        int id = get_stage_area();
        Angles *v;
        if (get_play_state() == PLAY_JET_TECHNIQUE) {
            v = alternate_rotation_at(id);
        } else {
            v = stage_rotation_at(id);
        }
        stage->rotation.x = v->x;
        stage->rotation.y = v->y;
        stage->rotation.z = v->z;
    }
    return &stage->rotation;
}

/* each returns entry index of its table, as a byte offset of index * 12. a
 * Vec3 and an Angles are each 12 bytes */
Vec3 *stage_position_at(int index)
{
    return (Vec3 *)((char *)stage->positions +
                    ((index << 1) + (unsigned)index) * 4);
}

Angles *stage_rotation_at(int index)
{
    return (Angles *)((char *)stage->rotations +
                      ((index << 1) + (unsigned)index) * 4);
}

Vec3 *alternate_position_at(int index)
{
    return (Vec3 *)((char *)stage->alternate_positions +
                    ((index << 1) + (unsigned)index) * 4);
}

Angles *alternate_rotation_at(int index)
{
    return (Angles *)((char *)stage->alternate_rotations +
                      ((index << 1) + (unsigned)index) * 4);
}

STAGE_GETTER(int, initial_cell)
STAGE_GETTER(int, intro_camera)
STAGE_GETTER(int, group_options)
STAGE_GETTER(int, time_limit)
STAGE_GETTER(TrainingObjective **, objectives_by_language)

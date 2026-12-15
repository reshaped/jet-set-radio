#ifndef JGR_STAGE_TASK_H
#define JGR_STAGE_TASK_H

#include "task/stage.h"

/* TASK_STAGE_RUN, which update_stage runs. record and mission are the
 * indexes it selects: a record of the loaded mission, and a mission set. it
 * plays them as a TASK_PLAY child. each time the child ends, it plays the
 * pair that record and mission hold then. events set them, or set
 * next_record and next_mission for restart_stage to move in. a negative
 * record or mission ends the task.
 *
 * before each play it loads the record's partner, and the GRF_STAGE image
 * of the record's texture group. it loads each only when it is nonzero and
 * differs from the last record's. in a district with area textures, it also
 * loads the area the record starts in. after the first such load, it skips
 * an area that is ready. it loads SKATER_COMBO only when primary_id moves
 * from 27 to 28 */
typedef struct {
    Task task;
    unsigned state;
    SceneSelection *selection;
    int group; /* the selection's StageGroup */
    Task *child;
    int loaded; /* 1 once an area load has started */
    /* the last record's partner_id, primary_id and texture_group, and the ID
     * of the task loading that group's image */
    int partner_id, primary_id, texture_group, transition;
    int record, mission, next_record, next_mission;
    int next_state, unused_status;
} StageTask;

enum {
    STAGE_INIT = 0,
    STAGE_SELECT_MISSION = 1,
    STAGE_CHECK_PRIMARY = 2,
    STAGE_WAIT_PRIMARY = 3,
    STAGE_PRIMARY_DONE = 4,
    STAGE_CHECK_PARTNER = 5,
    STAGE_WAIT_PARTNER = 6,
    STAGE_PARTNER_DONE = 7,
    STAGE_CHECK_TEXTURES = 8,
    STAGE_WAIT_TEXTURES = 9,
    STAGE_TEXTURES_DONE = 10,
    STAGE_CHECK_AREA = 11,
    STAGE_WAIT_AREA = 12,
    STAGE_DISPATCH = 13,
    STAGE_WAIT_SLOTS = 14,
    STAGE_START_PREVIEW = 17,
    STAGE_WAIT_PREVIEW = 18,
    STAGE_START_PLAY = 20,
    STAGE_WAIT_PLAY = 21,
    STAGE_FINISH = 23
};

#endif

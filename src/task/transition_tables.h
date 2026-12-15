#ifndef JGR_TRANSITION_TABLES_H
#define JGR_TRANSITION_TABLES_H

#include "task/transition.h"
#include "player/skater.h"
#include "task/stage.h"

typedef int (*AttractCheck)(int);

/* tables of scripts, one in each row. each row holds its own
 * TRANSITION_END, since transition_init reads up to the first it meets. it
 * reads past the row's end if need be */
typedef struct {
    TransitionStep rows[5][9];
} ReplayScripts;

typedef struct {
    TransitionStep rows[SKATER_COUNT][5];
} StageSteps;

typedef struct {
    int values[6];
} StageGroups;

typedef struct {
    AttractCheck entries[STAGE_GROUP_COUNT];
} StageChecks;

/* attract_replays has a row for each title cycle district, by StageGroup.
 * stage_primary_steps has a row for each skater, by SKATER_ ID, and
 * stage_secondary_steps one for each partner, by partner_id. update_stage
 * runs SKATER_COMBO's primary row, and a partner's row when partner_id
 * changes */
extern ReplayScripts attract_replays;
extern StageSteps stage_primary_steps, stage_secondary_steps;
/* stage_group_index maps a record's texture_group to its GRF_STAGE image.
 * stage_attract_checks holds each district's area check, by StageGroup, or
 * null for a district without area loads */
extern StageGroups stage_group_index;
extern StageChecks stage_attract_checks;
extern AttractCheck district_cell_areas[];

/* the address of a local table for START_TRANSITION's script. the caller
 * adds a row's offset in bytes. CodeWarrior's arm takes
 * &rows[0][0].value, a word past the table's start. that word makes up for
 * the word START_TRANSITION's push of flags moves SP */
#ifdef __MWERKS__
#define LOCAL_STEPS(table) ((unsigned)&(table).rows[0][0].value)
#else
#define LOCAL_STEPS(table) ((char *)&(table))
#endif

#endif

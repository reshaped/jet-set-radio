#include "player/skater.h"
#include "object/stage_play.h"
#include "task/stage.h"
#include "task/transition_call.h"
#include "task/stage_task.h"
#include "task/transition_tables.h"
#include "draw/fade.h"
#include "object/mission_set.h"
#include "task/attract_readiness.h"
#include "menu/results.h"

void update_stage(Task *task)
{
    StageTask *stage = (StageTask *)task;
    unsigned play;

    switch (stage->state) {
    case STAGE_INIT:
        start_area_loading(stage->group);
        stage->partner_id = 0;
        stage->primary_id = stage_primary_id();
        stage->texture_group = 0;
        stage->mission = 0;
        stage->record = 0;
        select_stage_record(0);
        select_mission_set(0);
        stage->next_mission = 0;
        stage->next_record = 0;
        stage->state = STAGE_SELECT_MISSION;
        /* fall through */
    case STAGE_SELECT_MISSION:
        if (stage->record < 0 || stage->mission < 0) {
            stage->next_state = STAGE_FINISH;
            stage->state = stage->next_state;
            break;
        }
        if (!select_stage_record(stage->record)) {
            for (;;) {
            }
        }
        if (!select_mission_set(stage->mission)) {
            for (;;) {
            }
        }
        play = get_play_state();
        switch (play) {
        case PLAY_STORY:
        case PLAY_JET_GRAFFITI:
        case PLAY_JET_TECHNIQUE:
        case PLAY_GANG_CHASE:
        case PLAY_TRICK_TRIAL:
        case PLAY_RACE:
        case PLAY_UNUSED_7:
        case PLAY_JET_CRUSH:
            stage->next_state = STAGE_START_PLAY;
            break;
        case PLAY_PREVIEW:
            stage->next_state = STAGE_START_PREVIEW;
            break;
        case PLAY_SLOTS:
            /* no case handles STAGE_WAIT_SLOTS. the task waits there until
             * another changes its state or deletes it */
            stage->next_state = STAGE_WAIT_SLOTS;
            break;
        default:
            stage->next_state = STAGE_FINISH;
            break;
        }
        stage->state = STAGE_CHECK_PRIMARY;
        break;
    case STAGE_CHECK_PRIMARY: {
        StageSteps primary = stage_primary_steps;
        unsigned index;
        int current;

        current = stage_primary_id();
        /* the skater becomes SKATER_COMBO only when the record moves from
         * primary_id 27 to RECRUIT_COMBO_AND_CUBE. SKATER_COMBO's
         * stage_primary_steps row then loads. 27 has no name in
         * menu/results.h */
        if (stage->primary_id == 27 && current == RECRUIT_COMBO_AND_CUBE) {
            Scene *scene = (Scene *)find_task(TASK_SCENE);
            scene->selection.character = SKATER_COMBO;
            release_list_textures(TEXTURE_PLAYER);
            index = scene->selection.character;
            /* primary.rows[index], a row of five steps */
            START_TRANSITION(task, LOCAL_STEPS(primary) +
                                       ((index << 2) + (unsigned)index) *
                                           sizeof(TransitionStep));
            show_loading_screen();
            stage->state = STAGE_WAIT_PRIMARY;
        } else {
            stage->state = STAGE_PRIMARY_DONE;
        }
        stage->primary_id = current;
        break;
    }
    case STAGE_WAIT_PRIMARY:
        if (!find_task(TASK_TRANSITION)) {
            stage->state = STAGE_PRIMARY_DONE;
        }
        break;
    case STAGE_PRIMARY_DONE:
        stage->state = STAGE_CHECK_PARTNER;
        break;
    case STAGE_CHECK_PARTNER: {
        StageSteps partner = stage_secondary_steps;
        unsigned index;
        int current;

        current = stage_partner_id();
        if (stage->partner_id == current || !current) {
            stage->partner_id = current;
            stage->state = STAGE_PARTNER_DONE;
        } else {
            release_list_textures(TEXTURE_RIVAL);
            stage->partner_id = current;
            index = stage->partner_id;
            /* partner.rows[index], a row of five steps */
            START_TRANSITION(task, LOCAL_STEPS(partner) +
                                       ((index << 2) + (unsigned)index) *
                                           sizeof(TransitionStep));
            show_loading_screen();
            stage->state = STAGE_WAIT_PARTNER;
        }
        break;
    }
    case STAGE_WAIT_PARTNER:
        if (!find_task(TASK_TRANSITION)) {
            stage->state = STAGE_PARTNER_DONE;
        }
        break;
    case STAGE_PARTNER_DONE:
        stage->state = STAGE_CHECK_TEXTURES;
        break;
    case STAGE_CHECK_TEXTURES: {
        StageGroups groups = stage_group_index;
        int current;

        current = stage_texture_group();
        if (stage->texture_group == current || !current) {
            stage->texture_group = current;
            stage->state = STAGE_TEXTURES_DONE;
        } else {
            stage->texture_group = current;
            stage->transition = start_texture_transition(
                GRF_STAGE, groups.values[stage->texture_group]);
            show_loading_screen();
            stage->state = STAGE_WAIT_TEXTURES;
        }
        break;
    }
    case STAGE_WAIT_TEXTURES:
        if (!find_task(stage->transition)) {
            prepare_transition(TEXTURE_ALL);
            stage->state = STAGE_TEXTURES_DONE;
        }
        break;
    case STAGE_TEXTURES_DONE:
        stage->state = STAGE_CHECK_AREA;
        break;
    case STAGE_CHECK_AREA: {
        StageChecks checks = stage_attract_checks;

        if (checks.entries[stage->group]) {
            int index = district_cell_areas[stage->group](stage_initial_cell());
            if (stage->loaded) {
                if (checks.entries[stage->group](index) != AREA_READY) {
                    unsigned i;
                    use_area_heap_buffers(0);
                    i = 0;
                    do {
                        release_area_textures(i);
                    } while (++i < ATTRACT_COUNT);
                    if (stage->group == STAGE_BENTEN) {
                        load_area_textures(task, benten_area_zone(index));
                    } else {
                        load_area_textures(task, index);
                    }
                    show_loading_screen();
                    stage->state = STAGE_WAIT_AREA;
                } else {
                    stage->state = STAGE_DISPATCH;
                }
            } else {
                use_area_heap_buffers(0);
                if (stage->group == STAGE_BENTEN) {
                    load_area_textures(task, benten_area_zone(index));
                } else {
                    load_area_textures(task, index);
                }
                stage->loaded = 1;
                stage->state = STAGE_WAIT_AREA;
            }
        } else {
            stage->state = STAGE_DISPATCH;
        }
        break;
    }
    case STAGE_WAIT_AREA:
        if (!find_task(area_loader_id)) {
            stage->state = STAGE_DISPATCH;
        }
        break;
    case STAGE_DISPATCH:
        stage->state = stage->next_state;
        break;
    case STAGE_START_PREVIEW:
        cover_screen();
        hide_loading_screen();
        stage->child = create_task_with_arg(
            task, update_play_task, 0, init_stage_preview, destroy_play_task,
            sizeof(PlayTask), TASK_PLAY, stage->selection, TASK_WHEN_DISABLED);
        stage->state = STAGE_WAIT_PREVIEW;
        /* fall through */
    case STAGE_WAIT_PREVIEW:
        if (!find_task(TASK_PLAY)) {
            stage->state = STAGE_SELECT_MISSION;
        }
        break;
    case STAGE_START_PLAY:
        cover_screen();
        hide_loading_screen();
        stage->child = create_task_with_arg(
            task, update_play_task, 0, init_play_task, destroy_play_task,
            sizeof(PlayTask), TASK_PLAY, stage->selection, TASK_WHEN_DISABLED);
        stage->state = STAGE_WAIT_PLAY;
        /* fall through */
    case STAGE_WAIT_PLAY:
        if (!find_task(TASK_PLAY)) {
            stage->state = STAGE_SELECT_MISSION;
        }
        break;
    case STAGE_FINISH:
        cover_screen();
        select_stage_record(0);
        select_mission_set(0);
        stop_area_loading();
        delete_task(task);
        break;
    }
}

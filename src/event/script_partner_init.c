#include "timing.h"
#include "task/stage.h"
#include "event/script_partner.h"
#include "task/draw.h"
#include "motion/allocate.h"
#include "task/stack.h"
#include "event/partner_models.h"

void init_script_partner(ScriptPartner *partner)
{
    partner->state = SKATER_NEW;
    partner->next_state = -1;
    partner->flags = 0;
    partner->skater = script_partner_id(stage_partner_id());
    partner->motion = 0;
    partner->previous = 0;
    partner->frame = 0.0F;
    partner->path = 0;
    partner->path_frame = 0.0F;

    partner->position.x = 0.0F;
    partner->position.y = 0.0F;
    partner->position.z = 0.0F;
    partner->rotation.x = 0;
    partner->rotation.y = 0;
    partner->rotation.z = 0;
    partner->scale.x = 1.0F;
    partner->scale.y = 1.0F;
    partner->scale.z = 1.0F;
    partner->blend_frames = GAME_TICKS_PER_SECOND / 2;

#ifdef __MWERKS__
    /* the original pushes texture, the fifth argument, before it loads the
     * other four */
    push_texture(&partner->texture);
    model_selector()(partner->skater, PLAYER_MODEL_NORMAL, &partner->model,
                     &partner->shadow);
    pop_argument();
#else
    select_player_models(partner->skater, PLAYER_MODEL_NORMAL, &partner->model,
                         &partner->shadow, &partner->texture);
#endif
    lookup_player_motion(partner->skater, SCRIPT_IDLE_CLIP, &partner->motion);

    njUnitMatrix(MATRIX_ARG(partner->accessory_matrix));
    partner->accessory = ACCESSORY_LOOP;
    partner->reserved = -1;
    set_partner_accessory(partner, partner->accessory);
    partner->extra_frame = 0.0F;
    partner->pose = allocate_motion(partner->model, partner->motion, 1);
    partner->forward = 1;
}

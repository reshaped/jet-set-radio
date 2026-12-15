#include "event/script_partner.h"
#include "system/member_offset.h"
#include "event/partner_models.h"

#ifdef __MWERKS__

/* &script_partner, loaded through R3. TRANSITION keeps the partner from one
 * read of it, and reads it again for select_partner_motion or
 * select_partner_clip */
static inline ScriptPartner **partner_link(void)
{
    register ScriptPartner **link;
    /* clang-format off */
    asm {
        MOV.L script_partner, R3
        MOV R3, link
    }
    /* clang-format on */
    return link;
}

static inline ScriptPartner *model_partner(register ScriptPartner **link)
{
    register ScriptPartner *player;
    /* clang-format off */
    asm {
        MOV.L @link, R3
        MOV R3, player
    }
    /* clang-format on */
    return player;
}

static inline void *partner_field(register ScriptPartner *player,
                                  register int offset)
{
    register void *field;
    /* clang-format off */
    asm {
        MOV offset, R2
        MOV player, field
        ADD R2, field
    }
    /* clang-format on */
    return field;
}

/* drop the texture slot push_texture pushed */
static inline void pop_texture(void)
{
    /* clang-format off */
    asm { ADD 4, R15 }
    /* clang-format on */
}

#define FIELD(p, member) partner_field(p, MEMBER_OFFSET(ScriptPartner, member))
#define PARTNER_TIME(p, member) (*(float *)FIELD(p, member))
#else
#define partner_link() (&script_partner)
#define PARTNER_TIME(p, member) ((p)->member)
#endif

static inline void partner_models(int mode)
{
#ifdef __MWERKS__
    ScriptPartner *p = model_partner(&script_partner);
    push_texture(FIELD(p, texture));
    model_selector()(p->skater, mode, &p->model, FIELD(p, shadow));
    pop_texture();
#else
    ScriptPartner *p = script_partner;
    select_player_models(p->skater, mode, &p->model, &p->shadow, &p->texture);
#endif
}

/* TRANSITION names the function, and NEXT_STATE the state the partner takes
 * when its blend ends */
#ifdef DIRECT_CLIP
void TRANSITION(Motion *clip, int standard, float duration)
#else
void TRANSITION(int id, float duration)
#endif
{
    ScriptPartner **current = partner_link();
    ScriptPartner *player = *current;
    PARTNER_TIME(player, blend_frames) = duration;
#ifdef DIRECT_CLIP
    select_partner_clip(*current, clip);
    PARTNER_TIME(player, frame) = 0.0F;
    if (standard) {
        partner_models(PLAYER_MODEL_NORMAL);
    } else {
        partner_models(PLAYER_MODEL_ALTERNATE);
    }
#else
    select_partner_motion(*current, id);
    PARTNER_TIME(player, frame) = 0.0F;
    if (partner_clip_is_alternate(script_partner)) {
        partner_models(PLAYER_MODEL_ALTERNATE);
    } else {
        partner_models(PLAYER_MODEL_NORMAL);
    }
#endif
    blend_script_partner(player, NEXT_STATE);
}

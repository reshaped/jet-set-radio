#include <assert.h>
#include "event/script_partner.h"

#define PARTNER_MOTION 141

ScriptPartner *script_partner;
static ScriptPartner initial, switched;
static Motion clip;
static int use_clip, reload, want_state, want_alternate;
static int step;
static float duration;

static void check_select(ScriptPartner *p)
{
    assert(step == 0 && p == &initial);
    assert(p->frame == 11.5F && p->blend_frames == duration);
    if (reload) {
        script_partner = &switched;
    }
    step = 1;
}

void select_partner_motion(ScriptPartner *p, int id)
{
    assert(!use_clip && id == PARTNER_MOTION);
    check_select(p);
}

void select_partner_clip(ScriptPartner *p, Motion *motion)
{
    assert(use_clip && motion == &clip);
    check_select(p);
}

int partner_clip_is_alternate(ScriptPartner *p)
{
    assert(!use_clip && step == 1 && p == script_partner);
    assert(!initial.frame && switched.frame == 31.0F);
    step = 2;
    /* an answer of 3, not 1, still selects the alternate models */
    return want_alternate ? 3 : 0;
}

void select_player_models(int player, int mode, Model **model, Model **shadow,
                          TextureList **texture)
{
    assert(step == (use_clip ? 1 : 2));
    assert(!initial.frame && switched.frame == 31.0F);
    assert(script_partner == (reload ? &switched : &initial));
    assert(player == script_partner->skater && mode == want_alternate);
    assert(model == &script_partner->model &&
           shadow == &script_partner->shadow);
    assert(texture == &script_partner->texture);
    step = 3;
}

void blend_script_partner(ScriptPartner *p, int next)
{
    assert(step == 3 && p == &initial && next == want_state);
    assert(!p->frame && p->blend_frames == duration);
    step = 4;
}

static void transition(int state, int direct, int alternate, int change)
{
    /* a standard flag of -1, not 1, still selects the standard models */
    int standard = alternate ? 0 : -1;
    use_clip = direct;
    reload = change;
    want_alternate = alternate;
    want_state = state;
    duration = direct ? 0.0F : 2.75F;
    script_partner = &initial;
    initial.frame = 11.5F;
    initial.blend_frames = 9;
    initial.skater = 3;
    switched.skater = 7;
    switched.frame = 31;
    switched.blend_frames = 12;
    step = 0;
    if (state == SKATER_HOLD) {
        if (direct) {
            hold_script_partner_clip(&clip, standard, duration);
        } else {
            hold_script_partner(PARTNER_MOTION, duration);
        }
    } else {
        if (direct) {
            loop_script_partner_clip(&clip, standard, duration);
        } else {
            loop_script_partner(PARTNER_MOTION, duration);
        }
    }
    assert(step == 4 && switched.blend_frames == 12 && switched.frame == 31);
}

int main(void)
{
    int variant;
    for (variant = 0; variant < 16; ++variant) {
        transition(variant & 1 ? SKATER_HOLD : SKATER_LOOP, !!(variant & 2),
                   !!(variant & 4), !!(variant & 8));
    }
    return 0;
}

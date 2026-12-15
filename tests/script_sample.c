#include <assert.h>
#include "event/script_partner.h"
#include "task/draw.h"
#include "motion/allocate.h"
#include "motion/mix.h"

typedef struct {
    int keys;
    int *iparam;
    float *fparam;
} Spline;

static ScriptPlayer player;
static ScriptPartner partner;
static Model model, shadow;
static TextureList texture;
static Motion motion, previous, pose;
static Vec3 player_curve[11], partner_curve[11];
static int step, copies, mixes, splines;
static float weight;

int stage_partner_id(void)
{
    assert(step == 0);
    step++;
    return 4;
}

int script_partner_id(int selector)
{
    assert(step == 1 && selector == 4);
    step++;
    return 3;
}

void select_player_models(int id, int mode, Model **body, Model **shade,
                          TextureList **list)
{
    assert(step == 2 && id == 3 && !mode);
    step++;
    *body = &model;
    *shade = &shadow;
    *list = &texture;
}

void lookup_player_motion(int id, int index, Motion **out)
{
    assert(step == 3 && id == 3 && index == 112 && !*out);
    step++;
    *out = &motion;
}

void njUnitMatrix(float matrix[4][4])
{
    assert(step == 4 && matrix == partner.accessory_matrix);
    step++;
}

void set_partner_accessory(ScriptPartner *actor, int index)
{
    assert(step == 5 && actor == &partner && index == 2);
    assert(actor->accessory == index && actor->reserved == -1);
    step++;
}

Motion *allocate_motion(Model *body, Motion *source, unsigned frames)
{
    assert(step == 6 && body == &model && source == &motion && frames == 1);
    step++;
    return &pose;
}

int script_player_blending(ScriptPlayer *actor)
{
    assert(actor == &player);
    return actor->state == SKATER_BLEND;
}

int script_partner_blending(ScriptPartner *actor)
{
    assert(actor == &partner);
    return actor->state == SKATER_BLEND;
}

Vec3 *script_player_curve(int id)
{
    return id == 19 ? player_curve : 0;
}
Vec3 *script_partner_curve(int id)
{
    return id == 20 ? partner_curve : 0;
}

void njBezierSpline(float *in, float *out, Spline *attr, float frame)
{
    assert(*attr->iparam == 11 && frame == 0.25F);
    assert(in == &player_curve[0].x || in == &partner_curve[0].x);
    *out = in == &player_curve[0].x ? 0.625F : 0.125F;
    splines++;
}

int copy_motion_frame(Model *body, Motion *out, int frame, Motion *source,
                      unsigned index)
{
    assert(body == &model && out == &pose && frame == 0);
    assert(source == &motion && index == 3);
    copies++;
    return 0;
}

int bake_mix(Model *body, Motion *out, int frame, Motion *base,
             float base_frame, Motion *other, float other_frame, float fraction)
{
    assert(body == &model && out == &pose && frame == 0);
    assert(base == &previous && base_frame == 8.5F);
    assert(other == &motion && other_frame == 0);
    weight = fraction;
    mixes++;
    return 0;
}

int main(void)
{
    KeyMotion path = {0};
    partner.task.id = 123;
    partner.flags = 1;
    partner.state = SKATER_LOOP;
    partner.motion = partner.previous = &motion;
    partner.path = &path;
    partner.frame = partner.path_frame = partner.extra_frame = 5;
    partner.position = (Vec3){1, 2, 3};
    partner.rotation = (Angles){4, 5, 6};

    init_script_partner(&partner);
    assert(step == 7 && partner.task.id == 123 && partner.skater == 3);
    assert(!partner.flags && partner.state == SKATER_NEW &&
           partner.next_state == -1);
    assert(!partner.previous && !partner.path && !partner.frame &&
           !partner.path_frame);
    assert(!partner.position.x && !partner.position.y && !partner.position.z);
    assert(!partner.rotation.x && !partner.rotation.y && !partner.rotation.z);
    assert(partner.scale.x == 1 && partner.scale.y == 1 &&
           partner.scale.z == 1);
    assert(partner.blend_frames == GAME_TICKS_PER_SECOND / 2 &&
           !partner.extra_frame && partner.forward == 1);
    assert(partner.shadow == &shadow && partner.texture == &texture &&
           partner.pose == &pose);

    player.model = &model;
    player.motion = &motion;
    player.pose = &pose;
    player.blend_frames = GAME_TICKS_PER_SECOND / 2;
    player.frame = partner.frame = 3.75F;
    sample_script_player(&player);
    sample_script_partner(&partner);
    assert(copies == 2 && !mixes && !splines);

    player.previous = partner.previous = &previous;
    player.previous_frame = partner.previous_frame = 8.5F;
    player.state = partner.state = SKATER_BLEND;
    player.motion_id = partner.motion_id = 18;
    sample_script_player(&player);
    assert(weight == 0.25F && mixes == 1);
    sample_script_partner(&partner);
    assert(weight == 0.25F && mixes == 2 && !splines);

    player.motion_id = 19;
    partner.motion_id = 20;
    sample_script_player(&player);
    assert(weight == 0.625F && mixes == 3);
    sample_script_partner(&partner);
    assert(weight == 0.125F && mixes == 4 && splines == 2 && copies == 2);
    return 0;
}

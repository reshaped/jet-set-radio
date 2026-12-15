#include <assert.h>
#include <string.h>
#include "camera/view_commands.h"

Vec3 light_source = {1, 2, 3};
Vec3 player_easy_light_color = {4, 5, 6};
Vec3 player_simple_light_color = {7, 8, 9};
float light_intensity = 10, light_ambient = 11;
float player_easy_light_intensity = 12, player_easy_light_ambient = 13;
float player_simple_light_intensity = 14, player_simple_light_ambient = 15;
unsigned light_color = 0xffaabbcc, light_dark_color = 0xff112233;
int display_enabled;

static Player player;
static PlayerView view;
static TriggerRegion region;
static ViewKey keys[2];
static int reset, selected, calls, submitted, applied, positioned;
static ViewCommand command;

/* the tags the track, region and effect stubs record in selected.
 * play_player_view records its playback, VIEW_MODE_STAGE to VIEW_MODE_DEFEAT,
 * 0 to 2. the tags follow those values, and aren't view modes */
#define SHOT_TRACK 3
#define SHOT_REGION 4
#define SHOT_EFFECT 5

static void same(Vec3 a, Vec3 b)
{
    assert(a.x == b.x && a.y == b.y && a.z == b.z);
}

void reset_player_view(PlayerView *v)
{
    assert(v == &view && player.reset_view && !calls);
    ++reset;
}

static void select_view(PlayerView *v, Player *p, int shot)
{
    assert(v == &view && p == &player && !p->reset_view);
    assert(!v->use_alternate && !calls);
    ++calls;
    selected = shot;
}

void play_player_view(PlayerView *v, Player *p, int playback)
{
    select_view(v, p, playback);
}

void track_player_view(PlayerView *v, Player *p)
{
    select_view(v, p, SHOT_TRACK);
}

void region_player_view(PlayerView *v, Player *p)
{
    select_view(v, p, SHOT_REGION);
    v->use_alternate = 1;
}

void effect_player_view(PlayerView *v, Player *p)
{
    select_view(v, p, SHOT_EFFECT);
}

void apply_view_camera(Camera *out, Camera *base, ViewCamera *camera,
                       Vec3 *position, Angles *rotation, Vec3 *target,
                       float *frame)
{
    assert(calls == 1 && !applied);
    assert(out == &view.current && base == &view.main);
    assert(camera != &view.keys->camera);
    assert(camera->type == view.keys->camera.type &&
           camera->flags == view.keys->camera.flags);
    assert(camera->data == view.keys->camera.data && frame == &view.frame);
    assert(position == &player.position && target == &player.upper_position);
    assert(rotation->x == 22 && rotation->y == 33 && rotation->z == 44);
    out->angle = 952;
    ++applied;
}

void init_view_command(PlayerView *v, ViewCommand *c)
{
    (void)v;
    (void)c;
}
void draw_view_command(ViewCommand *c)
{
    (void)c;
}
void free_view_command(ViewCommand *c)
{
    (void)c;
}

Command *create_command(Task *owner, CommandCallback draw, CommandInit init,
                        CommandCallback destroy, unsigned size)
{
    assert(owner == &view.task && view.active);
    assert(draw == (CommandCallback)draw_view_command &&
           init == (CommandInit)init_view_command);
    assert(destroy == (CommandCallback)free_view_command &&
           size == sizeof(ViewCommand));
    assert(view.lighting.simple_ambient == player_simple_light_ambient);
    ++submitted;
    return &command.command;
}

void set_camera_position(Vec3 *position)
{
    assert(submitted == 1 && position == &view.current.position);
    ++positioned;
}

static void tick(int expected, int angle)
{
    ViewLighting *l = &view.lighting;
    unsigned elapsed = view.elapsed;
    calls = submitted = positioned = applied = 0;
    selected = -1;
    view.use_alternate = 1;
    memset(l, 0, sizeof(*l));
    update_player_view(&view);
    assert(calls == 1 && selected == expected);
    assert(view.current.angle == angle && view.elapsed == elapsed + 1);
    assert(applied == !!view.keys);
    assert(submitted == view.active && positioned == view.active);
    same(l->light, light_source);
    assert(l->intensity == light_intensity && l->ambient == light_ambient);
    assert(l->color == light_color && l->dark_color == light_dark_color);
    same(l->easy_color, player_easy_light_color);
    assert(l->easy_intensity == player_easy_light_intensity &&
           l->easy_ambient == player_easy_light_ambient);
    same(l->simple_color, player_simple_light_color);
    assert(l->simple_intensity == player_simple_light_intensity &&
           l->simple_ambient == player_simple_light_ambient);
    same(l->position, player.position);
    same(l->target, player.upper_position);
    assert(l->rotation.x == 22 && l->rotation.y == 33 && l->rotation.z == 44);
}

int main(void)
{
    view.task.parent = &player.task;
    view.main.angle = 112;
    view.alternate.angle = 316;
    player.position = (Vec3){20, 30, 40};
    player.upper_position = (Vec3){50, 60, 70};
    player.angle_x = 22;
    player.angle = 33;
    player.angle_z = 44;
    player.reset_view = 1;
    player.view_region = &region;
    tick(VIEW_MODE_STAGE, 112);
    assert(reset == 1 && !player.reset_view);

    view.mode = VIEW_MODE_DEFEAT;
    view.active = 1;
    player.view_action = PLAYER_VIEW_GRAFFITI;
    tick(SHOT_REGION, 316);
    player.view_region = 0;
    tick(SHOT_EFFECT, 112);
    player.view_action = PLAYER_VIEW_FINISH;
    tick(VIEW_MODE_FINISH, 112);
    player.view_action = PLAYER_VIEW_DEFEAT;
    tick(VIEW_MODE_DEFEAT, 112);
    player.view_action = PLAYER_VIEW_RESPAWN;
    tick(SHOT_TRACK, 112);
    assert(view.mode == VIEW_MODE_RESPAWN);
    player.view_action = PLAYER_VIEW_GRIND;
    tick(SHOT_TRACK, 112);

    view.elapsed = 1;
    view.keys = keys;
    view.frame = 3.25F;
    keys[0].end_tick = 2;
    keys[0].camera = (ViewCamera){1, 3, &view.alternate};
    keys[1].camera = (ViewCamera){2, 6, &view.main};
    player.view_region = &region;
    tick(SHOT_REGION, 952);
    assert(display_enabled && view.keys == keys && view.frame == 3.25F);
    display_enabled = 0;
    tick(SHOT_REGION, 952);
    assert(!display_enabled && view.keys == keys + 1 && view.frame == 0);
    assert(reset == 1);
    return 0;
}

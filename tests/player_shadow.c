#include <assert.h>
#include <zam.h>

#define DREAMCAST
#include "player/player_draw.c"

static _Alignas(32) NinjaMatrix stack[2];
NinjaMatrix *_nj_current_matrix_ptr_ = stack;
Int _nj_stack_size_ = 1, _nj_max_stack_size_ = 2;
int queue_paused;
static int eligible, begun, active, ended, draws;
static Model models[2];
static Motion poses[2];
static int expected;

int shadow_ground_begin(void)
{
    ++begun;
    return eligible;
}

int display_enabled = 1;
static int handoff, texture, closed;

int passport_requested(void)
{
    return handoff;
}

int render_enabled(void)
{
    return texture;
}

void opaque_list_close(void)
{
    assert(!queue_paused && !active);
    ++closed;
}

void shadow_ground_use(void)
{
    assert(!active);
    active = 1;
}

void shadow_ground_end(void)
{
    assert(active);
    active = 0;
    ++ended;
}

static void check_view(int index)
{
    NinjaMatrix matrix;
    njGetMatrix(&matrix);
    assert(matrix[12] == 5 + index && matrix[15] == 1);
    assert(light_vector.x == 10 + index && light_length == 40 + index);
}

int draw_motion(Model *model, Motion *pose, float frame, int mode)
{
    assert(model == &models[expected] && pose == &poses[expected]);
    assert(!frame && mode == MESH_SHADOW);
    assert(active == (_nj_stack_size_ == 2));
    check_view(expected);
    ++draws;
    return 1;
}

static void move_to(Player *player, int index)
{
    Vec3 light = {10 + index, 20, 30};
    njUnitMatrix(0);
    njTranslate(0, 5 + index, 0, 0);
    set_light_vector(&light, 40 + index);
    player->overlay_model = &models[index];
    player->current_pose = &poses[index];
    expected = index;
}

int main(void)
{
    Player player = {.flags = PLAYER_SECONDARY};
    move_to(&player, 0);
    draw_overlay(&player);
    assert(!begun && draws == 1);
    player.flags = 0;
    queue_paused = 1;
    draw_overlay(&player);
    assert(!begun && draws == 2);
    queue_paused = 0;
    draw_overlay(&player);
    assert(begun == 1 && draws == 3);

    /* The second draw stays immediate, leaving the first pose pending. */
    eligible = 1;
    draw_overlay(&player);
    assert(begun == 2 && draws == 3);
    move_to(&player, 1);
    draw_overlay(&player);
    assert(begun == 2 && draws == 4);
    expected = 0;
    draw_deferred_player_shadow();
    draw_deferred_player_shadow();
    assert(draws == 5 && ended == 1 && !active);
    assert(_nj_stack_size_ == 1 && _nj_current_matrix_ptr_ == stack);
    check_view(1);

    expected = 1;
    draw_overlay(&player);
    draw_deferred_player_shadow();
    assert(draws == 6 && ended == 2 && closed == 2);

    handoff = 1;
    draw_overlay(&player);
    draw_deferred_player_shadow();
    handoff = 0;
    texture = 1;
    draw_overlay(&player);
    draw_deferred_player_shadow();
    texture = 0;
    display_enabled = 0;
    draw_overlay(&player);
    draw_deferred_player_shadow();
    assert(draws == 9 && ended == 5 && closed == 2);
    return 0;
}

#include <assert.h>
#include "draw/sprites.h"
#include "event/attract.h"
#include "menu/pause_input.h"

Buttons buttons[INPUT_PAD_COUNT];
Stick sticks[INPUT_PAD_COUNT];
GameSettings game_settings;
TextureList attract_textures;
SpriteList *title_prompt;

static Task demo;
static RootTask prompt;
static int playing, prompts, next_task, preset;

Task *find_task(int id)
{
    if (id == TASK_TITLE_PROMPT && prompts) {
        return &prompt.task;
    }
    return id == TASK_DEMO_REPLAY && playing ? &demo : 0;
}

Task *create_task(Task *parent, TaskCallback update, TaskCallback draw,
                  TaskCallback init, TaskCallback destroy, unsigned size,
                  int id, unsigned flags)
{
    assert(id == TASK_TITLE_PROMPT && !prompts && size == sizeof(prompt));
    ++prompts;
    return &prompt.task;
}

void delete_task(Task *task)
{
    if (task) {
        assert(task == &prompt.task && prompts);
        --prompts;
    }
}

int set_next_task(int id)
{
    next_task = id;
    return 1;
}

SoundEffect *play_effect(int type, Task *parent, Vec3 *position, int bank,
                         int sound, int channel)
{
    return 0;
}

void njGetMatrix(NJS_MATRIX *matrix)
{
}
void njSetBackColor(Uint32 a, Uint32 b, Uint32 c)
{
}
void position_sprites(SpriteList *list, float x, float y, float z)
{
}
void draw_sprites(TextureList *textures, SpriteList *list)
{
}
void reset_game_progress(int mode)
{
    assert(0);
}
void select_practice_title_music(void)
{
    assert(0);
}

float njSin(int angle)
{
    return angle == 0x4000 ? 1 : -1;
}
float njCos(int angle)
{
    return 0;
}
void set_sound_preset(int value)
{
    preset = value;
}

static void test_title_exit(void)
{
    TitleTask title = {.state = TITLE_WAIT_START, .animation = 6};
    buttons[0].pressed = PAD_START;
    update_title(&title.task);
    assert(title.state == TITLE_EXIT && !next_task && !prompts);
    title.state = TITLE_MENU;
    buttons[0].pressed = PAD_A;
    update_title(&title.task);
    assert(title.state == TITLE_EXIT && !next_task);
}

static void test_start_prompt(void)
{
    TitleTask title = {.state = TITLE_WAIT_START, .animation = 6};
    playing = 1;
    buttons[0].pressed = PAD_START;
    update_title(&title.task);
    assert(title.state == TITLE_MENU && next_task == TASK_DEMO && !prompts);

    title = (TitleTask){.state = TITLE_WAIT_START, .animation = 6};
    buttons[0].pressed = 0;
    update_title(&title.task);
    assert(prompts == 1);
    buttons[0].pressed = PAD_START;
    update_title(&title.task);
    assert(title.state == TITLE_MENU && !prompts);
}

static void test_balance(void)
{
    game_settings.sound_balance = 0.5F;
    adjust_balance(STICK_NEUTRAL_ANGLE);
    assert(game_settings.sound_balance == 0.5F && preset == 8);

    sticks[0].length = 1;
    game_settings.sound_balance = 0.995F;
    adjust_balance(0x4000);
    assert(game_settings.sound_balance == 1 && preset == 16);
    sticks[0].length = 0;
    game_settings.sound_balance = 0.005F;
    buttons[0].held = PAD_LEFT;
    adjust_balance(STICK_NEUTRAL_ANGLE);
    assert(game_settings.sound_balance == 0 && preset == 0);
}

int main(void)
{
    test_title_exit();
    test_start_prompt();
    test_balance();
    return 0;
}

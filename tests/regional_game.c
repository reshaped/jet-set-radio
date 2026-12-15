#include <assert.h>
#include "event/script.h"
#include "enemy/enemy_tracking.h"
#include "hud/message.h"
#include "input/input.h"
#include "player/player_input.h"
#include "hud/trick_display.h"

extern Message *script_message;

int language;
Buttons buttons[INPUT_PAD_COUNT];
Stick sticks[INPUT_PAD_COUNT];
static int deleted, plain, scaled;
static Message message;

void delete_task(Task *task)
{
    assert(task == &message.task);
    ++deleted;
}

void draw_text(int x, int y, float depth, const char *text, unsigned color)
{
    assert(x == 100 && y == 140 && depth == -2);
    assert(text && color == 0xffffffffU);
    ++plain;
}

void draw_font_text(int x, int y, float depth, const char *text, unsigned color,
                    float sx, float sy)
{
    assert(x == 100 && y == 140 && depth == -2);
    assert(text && color == 0xffffffffU);
    assert(sx == 0.5F && sy == 1.0F);
    ++scaled;
}

static void check_input(void)
{
    PlayerInput input = {0};
    Player player = {0};

    buttons[0].held = PAD_UP | PAD_RIGHT | PAD_A;
    read_player_input(&input.task);
    assert(input.current.buttons == PLAYER_BUTTON_A);
#ifdef JGR_JP
    assert(input.current.angle == 32 && input.current.length == 255);
#else
    assert(input.current.length == 0);
#endif
    /* with the d-pad still held, a stick off center sets angle and length */
    sticks[0].angle = 0x8000;
    sticks[0].length = 1.0F;
    read_player_input(&input.task);
    assert(input.current.angle == -128 && input.current.length == 255);

#ifdef JGR_PAL50
    assert(STICK_HISTORY == 7 && PLAYER_HISTORY == 25);
#else
    assert(STICK_HISTORY == 9 && PLAYER_HISTORY == 30);
#endif
    for (int i = 0; i < STICK_HISTORY; ++i) {
        player.stick_angles[i] = 1;
        player.stick_lengths[i] = 1.0F;
    }
    player.lean = 0.75F;
    clear_player_stick_history(&player);
    for (int i = 0; i < STICK_HISTORY; ++i) {
        assert(!player.stick_angles[i] && !player.stick_lengths[i]);
    }
    assert(player.lean == 0.75F);
}

int main(void)
{
    TrickName name = {0};
    check_input();
    script_message = &message;
    clear_script_message();
    assert(!script_message);
#if defined(JGR_EU) || defined(JGR_JP)
    assert(!deleted);
#else
    assert(deleted == 1);
#endif

    name.x = 100;
    name.y = 140;
    name.z = -2;
    name.text = "trick";
    language = 0;
    draw_trick_name(&name);
    language = 1;
    draw_trick_name(&name);
#ifdef JGR_JP
    assert(plain == 1 && scaled == 1);
#else
    assert(plain == 2 && !scaled);
#endif
    return 0;
}

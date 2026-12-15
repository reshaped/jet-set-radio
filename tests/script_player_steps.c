#include <assert.h>
#include "event/script_player.h"

static ScriptPlayer player;
static int sounds;

SoundEffect *play_effect(int type, Task *parent, Vec3 *position, int bank,
                         int sound, int channel)
{
    assert(type == 7 && parent == &player.task && position == &player.position);
    assert(bank == 4 && sound == 10 && channel == -1);
    ++sounds;
    return 0;
}

static void check(int motion, float frame, int expected)
{
    player.frame = frame;
    sounds = 0;
    script_player_steps(&player, motion);
    assert(sounds == expected && player.frame == frame);
}

int main(void)
{
    int motion;
    for (motion = -1; motion <= 59; ++motion) {
        int audible = (motion >= 0 && motion <= 7) || motion == 58;
        check(motion, 1.0F, audible);
        check(motion, 16.75F, audible);
    }
    check(0, 0.99F, 0);
    check(7, 1.99F, 1);
    check(7, 2.0F, 0);
    check(58, 15.99F, 0);
    check(58, 16.0F, 1);
    check(58, 17.0F, 0);
    return 0;
}

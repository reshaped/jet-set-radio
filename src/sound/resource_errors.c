#include "sound/driver.h"
#include "sound/resources.h"
#include "system/system.h"
#include "game.h"

enum { GD_TRAY_OPEN = -23, GD_UNIT_ATTENTION = -33 };

void resource_read_error(void *arg, int code)
{
    (void)arg;
    if (game_initialized) {
        if (code == GD_TRAY_OPEN || code == GD_UNIT_ATTENTION) {
            tray_open = 1;
        }
    } else {
        if (code == GD_TRAY_OPEN || code == GD_UNIT_ATTENTION) {
            tray_open = 1;
            game_finish();
            syBtExit();
        }
    }
}

void sound_vsync(void)
{
    sdSysServer();
}

void resource_error(void)
{
    game_finish();
    syBtExit();
}

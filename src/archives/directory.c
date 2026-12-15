#include "archives/archives.h"
#include "archives/gdrom.h"
#include "task/factories.h"
#include "sound/sound.h"
#include "sound/stream.h"

/* init_resources has entered \JETRADIO once already, and exits to the boot ROM
 * when it can't. nothing reads the result this second change stores */
void init_game_files(void)
{
    config_result = gdFsChangeDir("\\JETRADIO");
    create_sound(0, (void *)MUSIC_STOP); /* no track to start */
    create_effects_task(0);
    create_sound_test(0);
}

#include "player/player_contact_motion.h"
#include "player/player.h"
#include "collision/segment_call.h"

void register_player_water_probe(Player *player)
{
    Vec3 line[2];

    line[0] = player->position;
    line[1] = player->position;
    line[0].y += 5.1F;
    line[1].y -= 2.0F;
#ifdef __MWERKS__
    /* line is the lowest local in the stack frame. with two words pushed,
     * line[0] is two words above R15, and line[1] is a Vec3 above line[0] */
    push_int_argument(PROBE_WATER);
    push_int_argument(player->task.id);
    {
        Hit **hits = &player->water_hits;
        Vec3 *end = LOCAL_POINT(line[1], 1);
        Vec3 *start = LOCAL_POINT(line[0], 0);
        segment_call()(player->water_probe, start, end, hits);
    }
    pop_argument_pair();
#else
    register_segment(player->water_probe, &line[0], &line[1],
                     &player->water_hits, player->task.id, PROBE_WATER);
#endif
}

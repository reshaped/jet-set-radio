#include "event/script_player.h"
#include "motion/vector.h"
#include "event/script_effect_table.h"
#include "draw/matrix.h"
#include "task/draw.h"

int script_player_blending(ScriptPlayer *player)
{
    int blending;

    switch (player->state) {
    case SKATER_BLEND:
        blending = 1;
        break;
    default:
        blending = 0;
        break;
    }
    return blending;
}

void blend_script_player(ScriptPlayer *player, int next_state)
{
    player->next_state = next_state;
    player->state = SKATER_BLEND;
}

#pragma opt_propagation off

void script_player_effect_position(Vec3 *out, ScriptPlayer *player)
{
    Vec3 offset = script_effect_offset;
    int frame = (int)player->frame;
    int i, track_offset;

    /* the original makes these stores, though njCalcPoint below sets all
     * three */
    out->x = 50.0F;
    out->y = 0.0F;
    out->z = 0.0F;
    njPushMatrix(0);
    njUnitMatrix(0);

    i = 0;
    if (i < 16) {
        track_offset = 0;
        do {
            if (!((i >= 2 && i <= 7) || i == 10 || i == 11)) {
                MotionTrack *track;
                track = (MotionTrack *)((char *)player->motion->tracks +
                                        track_offset);
                if (track && track->positions) {
                    njTranslateEx(vec_at(track->positions, frame));
                }
            }
            ++i;
            track_offset += sizeof(MotionTrack);
        } while (i < 16);
    }
    njCalcPoint(0, &offset, out);
    njPopMatrix(1);
}

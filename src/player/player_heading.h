#ifndef JGR_PLAYER_HEADING_H
#define JGR_PLAYER_HEADING_H

#include "player/player.h"
#include "system/member_offset.h"

/* HEADING(player, offset) is player->angle, read at offset, which must be
 * HEADING_OFFSET. each caller holds that in a local first */
#define HEADING_OFFSET MEMBER_OFFSET(Player, angle)
#define HEADING(player, offset)                                                \
    (*(const int *)((const char *)(player) + (offset)))

#endif

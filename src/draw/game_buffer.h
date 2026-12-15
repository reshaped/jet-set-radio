#ifndef JGR_GAME_BUFFER_H
#define JGR_GAME_BUFFER_H

#include "archives/buffers.h"
/* member 0 of GAME.AFS is read to game_buffer, and member 0 of TUTORIAL.AFS
 * to tutorial_buffer. each holds tables of pointers to its assets. a slot is
 * one of those pointers, ASSET_SLOT_SIZE bytes in the image */
#define ASSET_SLOT_SIZE 4
/* the address of slot number slot in the table at buffer. a table of these
 * addresses is initialized before the read. its users load each asset's pointer
 * from the slot */
#define ASSET_SLOT(buffer, slot) ((buffer) + ASSET_SLOT_SIZE * (slot))
#ifdef NONMATCHING
_Static_assert(sizeof(void *) == 4,
               "ASSET_SLOT packed 4-byte tables require a 32-bit pointer ABI");
#endif

#endif

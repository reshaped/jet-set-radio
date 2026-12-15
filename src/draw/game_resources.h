#ifndef JGR_GAME_RESOURCES_H
#define JGR_GAME_RESOURCES_H

#include "motion/motion.h"

/* game_buffer's address in each program that links it */
#define GAME_BUFFER_ADDRESS 0x8c980000
/* the asset pointer at a byte offset in game_buffer */
#define GAME_RESOURCE(type, offset) (*(type **)(GAME_BUFFER_ADDRESS + (offset)))
#define GAME_MODEL(offset) GAME_RESOURCE(Model, offset)
#define GAME_KEY_MOTION(offset) GAME_RESOURCE(KeyMotion, offset)
#define GAME_MOTION(offset) GAME_RESOURCE(Motion, offset)

#endif

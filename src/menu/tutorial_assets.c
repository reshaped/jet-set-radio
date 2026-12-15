#include "archives/buffers.h"
#include "menu/training.h"
#include "motion/motion.h"
#include "draw/game_buffer.h"

#define MODEL_SLOT(index) ((Model **)ASSET_SLOT(tutorial_buffer + 0x20, index))
#define MOTION_SLOT(index)                                                     \
    ((Motion **)ASSET_SLOT(tutorial_buffer + 0x84, index))

Model **tutorial_model_slots[25] = {
    MODEL_SLOT(0),  MODEL_SLOT(1),  MODEL_SLOT(2),  MODEL_SLOT(3),
    MODEL_SLOT(4),  MODEL_SLOT(5),  MODEL_SLOT(6),  MODEL_SLOT(7),
    MODEL_SLOT(8),  MODEL_SLOT(9),  MODEL_SLOT(10), MODEL_SLOT(11),
    MODEL_SLOT(12), MODEL_SLOT(13), MODEL_SLOT(14), MODEL_SLOT(15),
    MODEL_SLOT(16), MODEL_SLOT(17), MODEL_SLOT(18), MODEL_SLOT(19),
    MODEL_SLOT(20), MODEL_SLOT(21), MODEL_SLOT(22), MODEL_SLOT(23),
    MODEL_SLOT(24),
};
Motion **tutorial_motion_slots[25] = {
    MOTION_SLOT(0),  MOTION_SLOT(1),  MOTION_SLOT(2),  MOTION_SLOT(3),
    MOTION_SLOT(4),  MOTION_SLOT(5),  MOTION_SLOT(6),  MOTION_SLOT(7),
    MOTION_SLOT(8),  MOTION_SLOT(9),  MOTION_SLOT(10), MOTION_SLOT(11),
    MOTION_SLOT(12), MOTION_SLOT(13), MOTION_SLOT(14), MOTION_SLOT(15),
    MOTION_SLOT(16), MOTION_SLOT(17), MOTION_SLOT(18), MOTION_SLOT(19),
    MOTION_SLOT(20), MOTION_SLOT(21), MOTION_SLOT(22), MOTION_SLOT(23),
    MOTION_SLOT(24),
};

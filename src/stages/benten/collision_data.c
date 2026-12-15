#include "stages/models.h"
#include "archives/buffers.h"
#include "collision/model.h"

#pragma aligndata8(stage3_extra_collision)
CollisionModel *stage3_extra_collision[10] = {
    (CollisionModel *)(stage_buffer + STAGE3_OFFSET(0x264c8c)),
    (CollisionModel *)(stage_buffer + STAGE3_OFFSET(0x264d98)),
    (CollisionModel *)(stage_buffer + STAGE3_OFFSET(0x265094))};

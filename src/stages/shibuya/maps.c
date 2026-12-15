#include "archives/buffers.h"
#include "stages/models.h"
#include "stages/maps.h"

void *stage1_special_collision = stage_buffer + STAGE1_OFFSET(0x276ad4);
CameraMap *stage1_camera =
    (CameraMap *)(stage_buffer + STAGE1_OFFSET(0x28ce8c));
EffectMap *stage1_volumes_map =
    (EffectMap *)(stage_buffer + STAGE1_OFFSET(0x289d34));
StageObject ***stage1_object_lists =
    (StageObject ***)(stage_buffer + STAGE1_OFFSET(0x2df04c));
Model *stage1_backdrop_a = (Model *)(stage_buffer + 0x1e33c0);
Model *stage1_backdrop_b = (Model *)(stage_buffer + 0x1e2ebc);
TextureList *stage1_backdrop_b_texture = &stage1_textures.set_616.list;

#include "player/player_reflection.h"

void free_reflection_command(Command *command)
{
    syFree(REFLECTION_COMMAND(command)->pose);
}

void draw_reflection_command(Command *command)
{
    if (origin_visible(EFFECT_CULL_RADIUS, EFFECT_DRAW_DISTANCE)) {
        njControl3D(NJD_CONTROL_3D_MIRROR_MODEL);
        njSetTexture(REFLECTION_COMMAND(command)->textures);
        draw_motion(REFLECTION_COMMAND(command)->model,
                    REFLECTION_COMMAND(command)->pose, 0, MESH_SIMPLE);
    }
}

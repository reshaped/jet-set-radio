#include "stages/kogane/track_prop.h"

void init_stage2_track_command(TrackProp *prop, TrackCommand *cmd)
{
    cmd->textures = prop->textures;
    cmd->model = prop->model;
    cmd->track = prop->track;
    cmd->frame = prop->frame;
}

void destroy_stage2_track_command(TrackCommand *cmd)
{
}

void draw_stage2_track_command(TrackCommand *cmd)
{
    njControl3D(NJD_CONTROL_3D_SHADOW);
    njSetTexture(cmd->textures);
    njCnkEasyDrawMotion(cmd->model, cmd->track, cmd->frame);
}

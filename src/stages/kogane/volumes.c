#include "stages/stage_cells.h"
#include "stages/kogane/volumes.h"
#include "timing.h"

StagePlane stage2_plane_0 = {
#include "content/stage2_plane_0.inc"
};

StagePlane stage2_plane_1 = {
#include "content/stage2_plane_1.inc"
};

StagePlane stage2_plane_2 = {
#include "content/stage2_plane_2.inc"
};

StagePlane stage2_plane_3 = {
#include "content/stage2_plane_3.inc"
};

StagePlane stage2_plane_4 = {
#include "content/stage2_plane_4.inc"
};

StagePlane stage2_plane_5 = {
#include "content/stage2_plane_5.inc"
};

StagePlane stage2_plane_6 = {
#include "content/stage2_plane_6.inc"
};

StagePlane stage2_plane_7 = {
#include "content/stage2_plane_7.inc"
};

StagePlane stage2_plane_8 = {
#include "content/stage2_plane_8.inc"
};

StagePlane stage2_plane_9 = {
#include "content/stage2_plane_9.inc"
};

StagePlane stage2_plane_10 = {
#include "content/stage2_plane_10.inc"
};

StagePlane stage2_plane_11 = {
#include "content/stage2_plane_11.inc"
};

StagePlane stage2_plane_12 = {
#include "content/stage2_plane_12.inc"
};

StagePlane stage2_plane_13 = {
#include "content/stage2_plane_13.inc"
};

static ConvexVolume volumes[10] = {
#include "content/stage2_volumes.inc"
};

PlayerRespawn stage2_respawn_0 = {
    {0.0F, -0.5F, -SPEED_KMH(5.0F)}, {-0.0248F, -3.0F, -210.7F}, {0, 31717, 0}};
ConvexVolume *stage2_volumes_0[] = {
    &volumes[1], &volumes[2], &volumes[3], &volumes[4], &volumes[5],
    &volumes[6], &volumes[7], &volumes[8], 0,
};

PlayerRespawn stage2_respawn_1 = {
    {0.0F, -0.5F, SPEED_KMH(5.0F)}, {204.6F, -415.0F, 927.1F}, {0, -16384, 0}};
ConvexVolume *stage2_volumes_1[] = {
    &volumes[9],
    0,
};

PlayerRespawn stage2_respawn_2 = {{0.0F, -0.5F, SPEED_KMH(5.0F)},
                                  {-595.4F, 440.0F, 1741.41F},
                                  {0, -16384, 0}};
ConvexVolume *stage2_volumes_2[] = {
    &volumes[0],
    0,
};

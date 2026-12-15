#include "stages/models.h"

typedef struct {
    int type, index;
    Vec3 center;
    float radius_squared;
} StageRegion;

int stage6_regions_reserved[1] = {0};
/* nothing reads this table */
StageRegion stage6_regions[4] = {
    {18, 0, {1281.41F, -30.92F, 70.1844F}, 40000.0F},
    {18, 1, {-783.521F, -177.18F, -852.601F}, 10000.0F},
    {18, 1, {1228.397F, -182.34F, -154.135F}, 10000.0F},
    {18, 2, {1138.391F, -32.5444F, -1150.82F}, 40000.0F},
};

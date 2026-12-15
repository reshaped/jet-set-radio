#include "stages/reactive_prop.h"
#include "task/stage.h"
#include "object/mission_set.h"
#include "motion/vector.h"
#include "stage_targets.h"
#include "stages/resources.h"
#include "draw/matrix.h"
#include "task/draw.h"

/* find_target_anchor's stack copy of target_anchor_cell_counts, as the
 * original makes it */
typedef struct {
    int count[ANCHOR_GROUP_COUNT];
} SearchCounts;

#define ANCHOR_DISTANCE 20.0F

void target_anchor_transform(float matrix[4][4], Vec3 *position,
                             Angles *rotation, Vec3 *target_position,
                             Angles *target_rotation)
{
    float x = -position->x;
    float y = -position->y;
    float z = -position->z;
    int rx = -rotation->x;
    int ry = -rotation->y;
    int rz = -rotation->z;

    /* @bug rotate_z gets -X and rotate_x gets -Z. that undoes the prop's
     * njRotateXYZ only where its X and Z angles are equal */
    njPushMatrixEx();
    njUnitMatrix(0);
    rotate_z(rx);
    rotate_y(ry);
    rotate_x(rz);
    translate(x, y, z);
    njGetMatrix(MATRIX_ARG(matrix));
    njPopMatrixEx();
}

TargetAnchor *find_target_anchor(Vec3 *position, Angles *rotation)
{
#ifdef __MWERKS__
    SearchCounts counts = *(SearchCounts *)target_anchor_cell_counts;
#endif
    Vec3 point;
    TargetAnchor ***cells;
    TargetAnchor **list;
    TargetAnchor *result = 0;
    Task *parent = find_task(TASK_CELL_OBJECTS);
#ifdef __MWERKS__
    /* @bug a stage group past STAGE_FINAL reads past the copy */
    int count = counts.count[stage_group()];
#else
    unsigned group = stage_group();
    int count =
        group < ANCHOR_GROUP_COUNT ? target_anchor_cell_counts[group] : 0;
#endif
    int i;
    TargetAnchor *anchor;

    if (parent) {
        cells = mission_cell_objects();
        for (i = 0; i < count; ++i) {
            if (cells && (list = cells[i]) != 0) {
                while ((anchor = *list) != 0) {
                    float distance;
                    point.x = position->x;
                    point.y = position->y;
                    point.z = position->z;
                    distance = horizontal_distance(&anchor->position, &point);
                    /* the last anchor within reach wins. a distance under 20
                     * is also under 10000, so the second test never fails */
                    if (distance < ANCHOR_DISTANCE && distance < 10000.0F) {
                        result = anchor;
                    }
                    ++list;
                }
            }
        }
    }
    return result;
}

int target_anchor_matrix(float (**matrix)[4], TargetAnchor *anchor)
{
    ReactiveProp *prop;

    if (anchor && anchor->task) {
        prop = ((PropAnchor *)anchor->task)->prop;
        if (prop && prop->sway_enabled && !prop->settled) {
            *matrix = prop->task.matrix;
            return prop->state;
        }
    }
    return -1;
}

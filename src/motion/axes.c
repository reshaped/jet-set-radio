#include "motion/vector.h"
#include "draw/matrix.h"

void transform_axes(Vec3 *axes)
{
    Vec3 basis[3] = {
        {1.0F, 0.0F, 0.0F}, {0.0F, 1.0F, 0.0F}, {0.0F, 0.0F, 1.0F}};
    njCalcVectors(0, basis, axes, 3);
}

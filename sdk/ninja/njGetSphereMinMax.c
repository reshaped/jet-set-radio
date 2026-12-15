#include <ninja.h>

void njGetSphereMinMax(NJS_SPHERE *sphere, NJS_POINT3 *min, NJS_POINT3 *max)
{
    min->x = sphere->c.x - sphere->r;
    min->y = sphere->c.y - sphere->r;
    min->z = sphere->c.z - sphere->r;
    max->x = sphere->c.x + sphere->r;
    max->y = sphere->c.y + sphere->r;
    max->z = sphere->c.z + sphere->r;
}

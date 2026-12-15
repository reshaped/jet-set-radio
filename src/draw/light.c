#include "motion/shadow.h"

float light_length;
Vec3 light_vector;

void set_light_vector(Vec3 *vector, float length)
{
    light_vector = *vector;
    light_length = length;
}

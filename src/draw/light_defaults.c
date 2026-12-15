/* the scene's light until a stage's color fade writes it */
#include "draw/chunk_light.h"

Vec3 light_source = {-1, -1, -1};
float light_intensity = 1;
float light_ambient;
unsigned light_color = 0xffffffff;
unsigned light_dark_color = 0xff8a8aaa;

#include "player/player_contact_motion.h"
#include "draw/matrix.h"
#include "player/player.h"

void transform_player_offset(Vec3 *out, float x, float y, float z)
{
    Vec3 v;
    v.x = x;
    v.y = y;
    v.z = z;
    transform_vector(&v, out);
}

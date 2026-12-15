/* the color, intensity and ambient level of Ninja's chunk easy light and
 * simple light. apply_player_view sets both lights from these */
#include "motion/vec3.h"
#include "camera/view_commands.h"

float player_easy_light_intensity = 0.45F;
float player_easy_light_ambient = 0.4F;
Vec3 player_easy_light_color = {1, 1, 1};

float player_simple_light_intensity = 0.9F;
float player_simple_light_ambient = 0.5F;
Vec3 player_simple_light_color = {1, 1, 1};

int player_lights_reserved = 0;

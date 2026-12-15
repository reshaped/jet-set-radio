/* backdrop_speed_c and stage_backdrop_mode are stored and never read */
#include "stages/resources.h"
#include "stages/models.h"

Model *backdrop_model_a, *backdrop_model_b, *backdrop_model_c;
TextureList *backdrop_texture_a, *backdrop_texture_b, *backdrop_texture_c;
int backdrop_speed_a, backdrop_speed_b, backdrop_speed_c;
int stage_backdrop_active;
int stage_backdrop_mode;

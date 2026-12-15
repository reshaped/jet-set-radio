#include "enemy/enemy_banks.h"
#include "enemy/enemy_resources.h"
#include "archives/relocate.h"

void rebase_rocket(unsigned old_base, unsigned base)
{
    int i = 0;

    relocate_model_ref(&rocket_model_a, old_base, base);
    relocate_model_ref(&rocket_model_b, old_base, base);
    relocate_model_ref(&rocket_model_c, old_base, base);
    relocate_model_ref(&rocket_model_d, old_base, base);
    relocate_model_ref(&rocket_shadow, old_base, base);

    for (; rocket_motions[i]; ++i) {
        relocate_motion_ref(rocket_model_a, &rocket_motions[i], old_base, base);
    }

    relocate_model_ref(&rocket_part_model_a, old_base, base);
    relocate_model_ref(&rocket_part_model_b, old_base, base);
    for (i = 0; rocket_part_motions[i]; ++i) {
        relocate_motion_ref(rocket_part_model_b, &rocket_part_motions[i],
                            old_base, base);
    }
}

#include "player/player.h"
#pragma opt_common_subs off

int has_contact_tag(int tag, int *tags)
{
    int i;

    for (i = 0; tags[i] >= 0; i++) {
        if (tag == tags[i]) {
            return 1;
        }
    }
    return 0;
}

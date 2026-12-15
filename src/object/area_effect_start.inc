#include "object/area_effects.h"

void PICKUP_NAME(start, area)(Task *parent, unsigned area)
{
    requested[area] = 1;
    start_slot(parent, area);
}

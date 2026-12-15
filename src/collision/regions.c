#include "collision/regions.h"
#include "motion/motion.h"

RegionList *region_lists[REGION_LIMIT];
unsigned region_list_count, region_point_count;
TriggerRegion **region_results[REGION_LIMIT];
Vec3 region_points[REGION_LIMIT];

void reset_regions(void)
{
    region_point_count = 0;
    region_list_count = 0;
}

/* the list and the region at a byte offset. check_regions steps its loops by
 * these offsets */
#define LIST_AT(off) (*(RegionList **)((char *)region_lists + (off)))
#define REGION_AT(list, off)                                                   \
    ((TriggerRegion *)((char *)(list)->regions + (off)))

#pragma opt_propagation off
#pragma opt_strength_reduction off
#pragma opt_loop_invariants off
#pragma opt_common_subs off
void check_regions(void)
{
    unsigned j, k, region_offset, list_offset;
    Vec3 *point;
    unsigned output_offset, i;
    RegionList *list;
    i = 0;
    point = vec_at(region_points, i);
    output_offset = i;
    for (; i < region_point_count;
         ++point, output_offset += sizeof(TriggerRegion **), ++i) {
        j = 0;
        list_offset = j * sizeof(RegionList *);
        for (; j < region_list_count;
             list_offset += sizeof(RegionList *), ++j) {
            k = 0;
            region_offset = k * sizeof(TriggerRegion);
            for (; k < (list = LIST_AT(list_offset))->count;
                 ++k, region_offset += sizeof(TriggerRegion)) {
                if (in_volume(point, &REGION_AT(list, region_offset)->bounds)) {
                    TriggerRegion **result =
                        *(TriggerRegion ***)((char *)region_results +
                                             output_offset);
                    *result = REGION_AT(LIST_AT(list_offset), region_offset);
                }
            }
        }
    }
}
#pragma opt_common_subs on
#pragma opt_loop_invariants on
#pragma opt_propagation on
#pragma opt_strength_reduction on
void query_region(Vec3 *position, TriggerRegion **result)
{
    unsigned index = region_point_count;
    if (index < REGION_LIMIT) {
        if (position && result) {
            *vec_at(region_points, index) = *position;
            region_results[index] = result;
            ++region_point_count;
            *result = 0;
        }
    } else {
#ifndef NONMATCHING
        for (;;) {
        }
#endif
    }
}

void register_regions(RegionList *list)
{
#ifdef NONMATCHING
    if (!list) {
        return;
    }
#endif
    if (region_list_count < REGION_LIMIT) {
        region_lists[region_list_count] = list;
        ++region_list_count;
    } else {
#ifndef NONMATCHING
        for (;;) {
        }
#endif
    }
}

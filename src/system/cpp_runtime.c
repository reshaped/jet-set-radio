/* exceptions on emits this file's .exceptlist, its entry in the image's
 * exception index (config/1ST_READ.units) */
#pragma exceptions on

#include "cpp_runtime.h"

void *destroy_partial_array(PartialArray *array, short release)
{
    if (array) {
        if (array->built < array->count && array->destroy) {
            char *elem = array->base + array->stride * array->built;
            while (array->built) {
                elem -= array->stride;
                array->destroy(elem, -1);
                --array->built;
            }
        }
        if (release > 0) {
            __dl__FPv(array);
        }
    }
    return array;
}

#ifndef JGR_SELECTOR
void *__register_global_object(void *object, Destructor destroy,
                               GlobalObject *record)
{
    record->next = __global_destructor_chain;
    record->destroy = destroy;
    record->object = object;
    __global_destructor_chain = record;
    return object;
}
#endif

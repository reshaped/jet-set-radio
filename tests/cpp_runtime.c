#include <assert.h>
#include "system/cpp_runtime.h"

static int elements[4], alive, frees;
static PartialArray array;

static void destroy(void *element, int release)
{
    assert(release == -1 && alive > 0);
    assert(element == &elements[--alive]);
}

void __dl__FPv(void *block)
{
    assert(block == &array && !alive);
    ++frees;
}

int main(void)
{
    GlobalObject a, b;
    assert(!__global_destructor_chain);
    assert(__register_global_object(elements, destroy, &a) == elements);
    assert(__global_destructor_chain == &a && !a.next);
    assert(__register_global_object(elements + 1, destroy, &b) == elements + 1);
    assert(__global_destructor_chain == &b && b.next == &a);
    assert(b.object == elements + 1 && b.destroy == destroy);

    /* construction stopped after three of four elements, which
     * destroy_partial_array destroys in reverse order. its positive release
     * flag then frees the PartialArray */
    array =
        (PartialArray){(char *)elements, sizeof(elements[0]), 4, destroy, 3};
    alive = 3;
    assert(destroy_partial_array(&array, 1) == &array);
    assert(!array.built && !alive && frees == 1);

    /* a fully built array keeps its elements, and a negative release flag
     * keeps the PartialArray */
    array.built = array.count;
    assert(destroy_partial_array(&array, -1) == &array);
    assert(array.built == array.count && frees == 1);
    assert(!destroy_partial_array(0, 1) && frees == 1);
    return 0;
}

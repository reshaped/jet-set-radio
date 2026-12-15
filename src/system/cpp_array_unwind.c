#include "cpp_runtime.h"
#include "cpp_unwind.h"

typedef struct {
    unsigned char unwind[8];
    void *(*destroy)(PartialArray *, short);
} ArrayHandler;

/* an array constructor's table (cpp_unwind.h): one range, whose one action
 * destroys a local with destroy_partial_array */
#define ARRAY_HANDLER(regs, size, start)                                       \
    {{FRAME(regs, size), RANGE(start, 0, 6), 0, LAST | DESTROY_LOCAL,          \
      SMALL(0)},                                                               \
     destroy_partial_array}

const ArrayHandler construct_array_handler = ARRAY_HANDLER(5, 44, 44);
const ArrayHandler construct_new_array_handler = ARRAY_HANDLER(6, 48, 62);

const struct {
    unsigned char destroy_bad_cast[15];
    unsigned char destroy_exception[15];
    unsigned char destroy_bad_typeid[15];
} rtti_handlers = {
    {CLEANUP(2, 36, 40)}, {CLEANUP(2, 36, 32)}, {CLEANUP(2, 36, 40)}};

#ifndef JGR_SELECTOR
/* operator delete's exception index entry, which cpp_runtime.c's
 * .exceptlist follows in the game (config/1ST_READ.units). it gives operator
 * delete 52 bytes, where sdk/runtime/new_dl.c's takes 24 */
extern const unsigned char delete_handler[];
const struct {
    void (*function)(void *);
    unsigned size;
    const unsigned char *unwind;
} delete_exception_index = {__dl__FPv, 52, delete_handler};
#endif

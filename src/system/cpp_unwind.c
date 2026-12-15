/* exception tables of C++ runtime functions, in cpp_unwind.h's encoding.
 * only delete_handler is named, by operator delete's exception index entry in
 * cpp_array_unwind.c */
#include "cpp_unwind.h"

typedef struct {
    unsigned char find_handler[9];
    unsigned char handle_unexpected[7];
    unsigned char unexpected[19];
    unsigned char destroy_bad_exception[15];
    unsigned char destroy_exception[15];
    unsigned char unwind_stack[9];
} HandlerTables;

/* the tables end where cpp_catch.s starts (config/1ST_READ.units). the
 * union's unsigned puts them on a word boundary. it also pads them from 74
 * bytes to 76, so they end there */
const union {
    HandlerTables handlers;
    unsigned alignment;
} exception_handlers = {
    {{FRAME_POINTER | 7, LARGE(288), LARGE(404), SMALL(34), SMALL(8), 0,
      LAST | TERMINATE},
     {FRAME(5, 24), RANGE(28, 34, 6), 0, LAST | TERMINATE},
     {FRAME(4, 72), RANGE(24, 0, 10), SMALL(16), LARGE(200), SMALL(17), 0,
      LAST | CATCH, 0, 0, 0, 0, SMALL(28), SMALL(12), END_CATCH(12)},
     {CLEANUP(2, 36, 40)},
     {CLEANUP(2, 36, 32)},
     {FRAME_POINTER | 7, LARGE(160), SMALL(42), LARGE(1528), SMALL(8), 0,
      LAST | TERMINATE}}};

const struct {
    unsigned char delete_array[28];
    unsigned char new_array_nothrow[15];
    unsigned char destroy_bad_alloc[28];
    unsigned char destroy_exception[28];
} allocation_handlers = {{NESTED_CLEANUP(1, 56, 18)},
                         {CLEANUP(1, 32, 14)},
                         {NESTED_CLEANUP(2, 60, 44)},
                         {NESTED_CLEANUP(2, 60, 36)}};

const unsigned char delete_handler[] = {CLEANUP(1, 32, 18)};

/* the table ends at its catch action's kind byte. cpp_catch.s holds the
 * rest, from the action's type pointer on */
const unsigned char new_nothrow_handler[] = {
    FRAME(2, 60), RANGE(34, 0, 12), RANGE(12, 16, 19), RANGE(14, 0, 23), 0,
    CATCH};

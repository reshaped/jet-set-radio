/* Ninja's matrix stack, which main gives njInitMatrix. the port aligns it to 32
 * bytes. its push stores a matrix with 32-byte-aligned stores */
#include "game.h"

#ifdef NONMATCHING
__attribute__((aligned(32)))
#endif
float matrix_stack[MATRIX_STACK_DEPTH][4][4];

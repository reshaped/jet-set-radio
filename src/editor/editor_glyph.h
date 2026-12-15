#ifndef JGR_EDITOR_GLYPH_H
#define JGR_EDITOR_GLYPH_H

#include "editor/editor3d.h"

typedef struct {
    char bytes[3];
} EditorGlyph;

/* write code as a string: one byte and a 0 below 256, else its two bytes, high
 * first. a two-byte code leaves the terminator, bytes[2], to the caller */
void editor_write_glyph(unsigned code, unsigned char *bytes);

#ifdef __MWERKS__
#define LETTERS_OFFSET ((unsigned)&((Editor3D *)0)->letters)
#else
#include <stddef.h>
#define LETTERS_OFFSET offsetof(Editor3D, letters)
#endif

#endif

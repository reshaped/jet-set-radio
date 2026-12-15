/* Sofdec's arithmetic and copy utilities */
#ifndef SOFDEC_UTY_H
#define SOFDEC_UTY_H

#include <sg_xpt.h>

/* UtyUint64 and UtySint64 hold a 64-bit value as two words, the high word
 * first. a 64-bit integer in the SH-4's little-endian memory has its low word
 * first */
typedef struct {
    Uint32 high;
    Uint32 low;
} UtyUint64;

typedef struct {
    Sint32 high;
    Uint32 low;
} UtySint64;

void UTY_Dmuls(Sint32 a, Sint32 b, UtySint64 *product);
void UTY_Dmulu(Uint32 a, Uint32 b, UtyUint64 *product);
Int UTY_CmpEqUint64(UtyUint64 *a, UtyUint64 *b);
Int UTY_CmpEqSint64(UtySint64 *a, UtySint64 *b);
Int UTY_CmpLeUint64(UtyUint64 *a, UtyUint64 *b);
Int UTY_CmpLeSint64(UtySint64 *a, UtySint64 *b);
Int UTY_CmpLtUint64(UtyUint64 *a, UtyUint64 *b);
Int UTY_CmpLtSint64(UtySint64 *a, UtySint64 *b);
Int UTY_CmpPlSint64(UtySint64 *value);
Int UTY_CmpPzSint64(UtySint64 *value);
Int UTY_CmpTime(Sint32 left, Sint32 left_scale, Sint32 right,
                Sint32 right_scale);
Sint32 UTY_MulAbDivC(Sint32 a, Sint32 b, Sint32 c);

void UTY_MemcpyByte(Uint8 *dst, const Uint8 *src, Uint32 count);
void UTY_MemcpyWord(Uint16 *dst, const Uint16 *src, Uint32 count);
void UTY_MemcpyDword(Uint32 *dst, const Uint32 *src, Uint32 count);
void UTY_MemsetDword(Uint32 *dst, Uint32 value, Uint32 count);

#endif

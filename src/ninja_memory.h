#ifndef JGR_NINJA_MEMORY_H
#define JGR_NINJA_MEMORY_H

/* njMemCopy copies size bytes, and njMemCopy4 copies count 32-bit words. each
 * copies one before its first test, so size and count must be positive */
void njMemCopy(void *dst, const void *src, int size);
void njMemCopy4(void *dst, const void *src, int count);

#endif

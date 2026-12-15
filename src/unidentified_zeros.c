/* the zero bytes between the data of system/jpeg_markers.c and the code of
 * motion/matrix.src */
#if defined(JGR_JP)
#define ZERO_BYTES 70
#elif defined(JGR_PAL50)
#define ZERO_BYTES 78
#else
#define ZERO_BYTES 86
#endif
static const unsigned char unidentified_zeros[ZERO_BYTES] = {0};

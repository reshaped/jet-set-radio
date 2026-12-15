/* the float decoders' step tables, which sofdec.h describes */
#include <sg_xpt.h>

/* a 4-bit code's top bit is its sign: a code from CODE_SIGN up stands for
 * code - CODE_COUNT. a step is the signed code times SAMPLE_ONE, the decoders'
 * scale of a float sample */
#define CODE_SIGN 8
#define CODE_COUNT 16
#define SAMPLE_ONE 65536.0F
#define STEP(code)                                                             \
    ((Float)((code) < CODE_SIGN ? (code) : (code) - CODE_COUNT) * SAMPLE_ONE)
#define CODES                                                                  \
    STEP(0), STEP(1), STEP(2), STEP(3), STEP(4), STEP(5), STEP(6), STEP(7),    \
        STEP(8), STEP(9), STEP(10), STEP(11), STEP(12), STEP(13), STEP(14),    \
        STEP(15)
#define SIXTEEN(code)                                                          \
    STEP(code), STEP(code), STEP(code), STEP(code), STEP(code), STEP(code),    \
        STEP(code), STEP(code), STEP(code), STEP(code), STEP(code),            \
        STEP(code), STEP(code), STEP(code), STEP(code), STEP(code)

const Float AdxQtblFloat[16] = {CODES};

const Float AdxQtblFloat0[256] = {
    SIXTEEN(0),  SIXTEEN(1),  SIXTEEN(2),  SIXTEEN(3),
    SIXTEEN(4),  SIXTEEN(5),  SIXTEEN(6),  SIXTEEN(7),
    SIXTEEN(8),  SIXTEEN(9),  SIXTEEN(10), SIXTEEN(11),
    SIXTEEN(12), SIXTEEN(13), SIXTEEN(14), SIXTEEN(15),
};
const Float AdxQtblFloat1[256] = {
    CODES, CODES, CODES, CODES, CODES, CODES, CODES, CODES,
    CODES, CODES, CODES, CODES, CODES, CODES, CODES, CODES,
};

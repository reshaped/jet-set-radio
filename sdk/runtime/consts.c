/* the float constants the runtime's math functions read, each declared const
 * float where it is read. the original defines the NaN, the two infinities and
 * -0 by their bits, as unsigned. C89 has no literal for a NaN or an infinity */
#include "runtime/float_bits.h"

#define PI 3.141592654F
/* in the European selector, _PAIS and _NPAIS alone round pi to 3.141593F.
 * that float is a unit in the last place above PI */
#ifdef JGR_SELECTOR
#define PI_SINGLE 3.141593F
#else
#define PI_SINGLE PI
#endif
#define LOG_TWO 0.6931471806F

#ifdef NONMATCHING
const float _IFNANS = __builtin_nanf("1");
const float _IFZEROS = 0.0F;
const float _IFINFS = __builtin_inff();
#else
const unsigned _IFNANS = F32_EXP_MASK | 1;
const float _IFZEROS = 0.0F;
const unsigned _IFINFS = F32_EXP_MASK;
#endif
const float _IFONES = 1.0F;
const float _HALFS = 0.5F;
const float _QUOTS = 0.25F;
const float _TWOS = 2.0F;
const float _FOURS = 4.0F;
const float _PAIS = PI_SINGLE;
const float _2PAIS = 2 * PI;
const float _HLFPAIS = PI / 2;
const float _QUOPAIS = PI / 4;
const float _LOGE2S = LOG_TWO;
#ifdef NONMATCHING
const float _NIFZEROS = -0.0F;
const float _NIFINFS = -__builtin_inff();
#else
const unsigned _NIFZEROS = F32_SIGN_MASK;
const unsigned _NIFINFS = F32_SIGN_MASK | F32_EXP_MASK;
#endif
const float _NIFONES = -1.0F;
const float _NHALFS = -0.5F;
const float _NQUOTS = -0.25F;
const float _NTWOS = -2.0F;
const float _NFOURS = -4.0F;
const float _NPAIS = -PI_SINGLE;
const float _N2PAIS = -2 * PI;
const float _NHLFPAIS = -PI / 2;
const float _NQUOPAIS = -PI / 4;
const float _NLOGE2S = -LOG_TWO;

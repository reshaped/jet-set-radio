/* the C runtime's float math: its functions, the workers behind them and
 * the constants they share */
#ifndef MATHF_H
#define MATHF_H

#ifdef NONMATCHING
#define _builtin_sqrtf __builtin_sqrtf
#define _builtin_fabsf __builtin_fabsf
#endif

float acosf(float x);
float asinf(float x);
float atan2f(float y, float x);
float ceilf(float x);
float floorf(float x);
float modff(float value, float *iptr);
float powf(float x, float y);
#define sqrtf _builtin_sqrtf

float atanf(float x);

/* the workers behind the functions above and math.h's. a worker the game
 * links doesn't set errno. the functions over it do, for a NaN or an
 * infinite result */
float _in_acoss(float x);
float _in_asins(float x);
float _in_atans(float x);
float _in_atan2s(float y, float x);
float _in_ceils(float x);
float _in_coss(float x);
float _in_exps(float x);
float _in_floors(float x);
float _in_logs(float x);
float _in_modfs(float value, float *iptr);
float _in_pows(float x, float y);
float _in_ldexps(float x, int n);

extern const float _IFNANS; /* a NaN */
extern const float _IFZEROS; /* 0 */
extern const float _IFINFS; /* infinity */
extern const float _IFONES; /* 1 */
extern const float _HALFS; /* a half */
extern const float _PAIS; /* pi */
extern const float _HLFPAIS; /* half of pi */
/* each is the negative of the constant named without its N */
extern const float _NIFZEROS;
extern const float _NIFINFS;
extern const float _NIFONES;
extern const float _NPAIS;

#endif

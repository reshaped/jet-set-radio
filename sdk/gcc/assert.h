/* the port as tools/gcc.py builds it is freestanding and has no stderr, so
 * a failed assert traps at the call site. like the standard header, this one
 * has no include guard. each inclusion defines assert again by whether NDEBUG
 * is defined */
#undef assert
#ifdef NDEBUG
#define assert(expression) ((void)0)
#else
#define assert(expression) ((expression) ? (void)0 : __builtin_trap())
#endif

#if !defined(__cplusplus) && __STDC_VERSION__ < 202311L
#define static_assert _Static_assert
#endif

/* Kamui's profile: fixed settings, which no file backs */
#include <kamui.h>
#include <string.h>

KMINT32 kmiGetProfileInt(const char *section, const char *key, KMINT32 fallback)
{
    KMINT32 value;

#ifdef NONMATCHING
    value = fallback;
#endif
    if (strcmp(section, "HARDWARE") == 0) {
        /* NOLINTNEXTLINE(clang-diagnostic-sometimes-uninitialized) */
        if (strcmp(key, "EnableTexture16MB") == 0) {
            value = 0;
        }
    } else {
        value = fallback;
    }
    /* @bug for any other HARDWARE key, it returns a value nothing has set. the
     * port sets value to fallback first */
    return value;
}

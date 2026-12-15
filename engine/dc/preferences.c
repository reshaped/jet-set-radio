#include "preferences.h"
#include "port.h"

/* the stored bytes are 'J', 'S', FORMAT, and then the WIDE and SMOOTH bits */
enum { WIDE = 1, SMOOTH = 2 };
#define FORMAT 1

/* the WIDE and SMOOTH bits of the settings a shortcut changed since boot */
static unsigned shortcut_changed;

void port_choose_wide(void)
{
    shortcut_changed |= WIDE;
}

void port_choose_smooth(void)
{
    shortcut_changed |= SMOOTH;
}

void port_store_preferences(unsigned char *out)
{
    out[0] = 'J';
    out[1] = 'S';
    out[2] = FORMAT;
    out[3] =
        (presentation.wide ? WIDE : 0) | (presentation.smooth ? SMOOTH : 0);
}

void port_load_preferences(const unsigned char *data, unsigned size)
{
    unsigned flags = 0;
    if (size >= PREFERENCE_BYTES && data[0] == 'J' && data[1] == 'S' &&
        data[2] == FORMAT) {
        flags = data[3];
    }
    if (!(shortcut_changed & WIDE)) {
        presentation.wide = (flags & WIDE) != 0;
    }
    if (!(shortcut_changed & SMOOTH)) {
        presentation.smooth = (flags & SMOOTH) != 0;
        presentation.hold_ticks = 0;
    }
}

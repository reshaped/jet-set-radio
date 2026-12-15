#ifndef DC_PREFERENCES_H
#define DC_PREFERENCES_H

enum { PREFERENCE_BYTES = 4 };

/* note that a shortcut changed wide or smooth, which port_load_preferences
 * then keeps */
void port_choose_wide(void);
void port_choose_smooth(void);
/* write wide and smooth to out, PREFERENCE_BYTES bytes */
void port_store_preferences(unsigned char *out);
/* set wide and smooth from size bytes of data, or turn them off when the
 * bytes aren't port_store_preferences's. a setting a shortcut changed since
 * boot keeps its value. setting smooth ends any hold */
void port_load_preferences(const unsigned char *data, unsigned size);

#endif

#include "save/metadata.h"

/* the three graffiti palettes hold six words past their 16 colors.
 * buMakeBackupFileImage copies only the 16 */
unsigned short small_palette[22] = {
#include "content/small_palette.inc"
};

IconPixels small_icon = {
#include "content/small_icon.inc"
};

unsigned short large_palette[22] = {
#include "content/large_palette.inc"
};

IconPixels large_icon = {
#include "content/large_icon.inc"
};

unsigned short xlarge_palette[22] = {
#include "content/xlarge_palette.inc"
};

IconPixels xlarge_icon = {
#include "content/xlarge_icon.inc"
};

unsigned short system_palette[16] = {
#include "content/system_palette.inc"
};

IconPixels system_icon = {
#include "content/system_icon.inc"
};

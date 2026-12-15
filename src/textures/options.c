/* fifteen lists of one image, and a sixteenth under JGR_JP. the records
 * screen draws its skater icons with the first (menu/records_icon.c) */
#include "textures/lists.h"
#include "textures/archives.h"
#include "textures/interface.h"

#define IMAGE(offset) (option_buffer + (offset))

DEFINE_LIST(sysoption_02_set_000, 1) = {IMAGE(0x000000)};
DEFINE_LIST(sysoption_02_set_001, 1) = {IMAGE(0x000000)};
DEFINE_LIST(sysoption_02_set_002, 1) = {IMAGE(0x000000)};
DEFINE_LIST(sysoption_02_set_003, 1) = {IMAGE(0x000000)};
DEFINE_LIST(sysoption_02_set_004, 1) = {IMAGE(0x000000)};
DEFINE_LIST(sysoption_02_set_005, 1) = {IMAGE(0x000000)};
DEFINE_LIST(sysoption_02_set_006, 1) = {IMAGE(0x000000)};
DEFINE_LIST(sysoption_02_set_007, 1) = {IMAGE(0x000000)};
DEFINE_LIST(sysoption_02_set_008, 1) = {IMAGE(0x000000)};
DEFINE_LIST(sysoption_02_set_009, 1) = {IMAGE(0x000000)};
DEFINE_LIST(sysoption_02_set_010, 1) = {IMAGE(0x000000)};
DEFINE_LIST(sysoption_02_set_011, 1) = {IMAGE(0x000000)};
DEFINE_LIST(sysoption_02_set_012, 1) = {IMAGE(0x000000)};
DEFINE_LIST(sysoption_02_set_013, 1) = {IMAGE(0x000000)};
DEFINE_LIST(sysoption_02_set_014, 1) = {IMAGE(0x000000)};
#ifdef JGR_JP
DEFINE_LIST(sysoption_02_set_015, 1) = {IMAGE(0x000000)};
#endif

TextureBinding sysoption_02_textures[] = {BIND_LIST(sysoption_02_set_000),
                                          BIND_LIST(sysoption_02_set_001),
                                          BIND_LIST(sysoption_02_set_002),
                                          BIND_LIST(sysoption_02_set_003),
                                          BIND_LIST(sysoption_02_set_004),
                                          BIND_LIST(sysoption_02_set_005),
                                          BIND_LIST(sysoption_02_set_006),
                                          BIND_LIST(sysoption_02_set_007),
                                          BIND_LIST(sysoption_02_set_008),
                                          BIND_LIST(sysoption_02_set_009),
                                          BIND_LIST(sysoption_02_set_010),
                                          BIND_LIST(sysoption_02_set_011),
                                          BIND_LIST(sysoption_02_set_012),
                                          BIND_LIST(sysoption_02_set_013),
                                          BIND_LIST(sysoption_02_set_014),
#ifdef JGR_JP
                                          BIND_LIST(sysoption_02_set_015),
#endif
                                          {0, 0}};

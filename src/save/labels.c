/* save_names for De La and the European releases. metadata.c defines the
 * US release's */
#include "save/metadata.h"

#if defined(JGR_JP)
/* Jet Set Radio in Shift JIS katakana, for the comments the boot ROM shows */
#define GAME_TITLE                                                             \
    "\x83\x57\x83\x46\x83\x62\x83\x67"                                         \
    "\x83\x5a\x83\x62\x83\x67\x83\x89\x83\x57\x83\x49"
SaveNames save_names = {{"JETSETDX_SYS", "JETRADIO_SMA", "JETRADIO_LAR",
                         "JETRADIO_XLA", "JETSETDX_NET", "JETSETDX__VM"},
                        "JET_SYSTEM",
                        "\x83\x66\x83\x89" GAME_TITLE
                        "\x83\x56\x83\x58\x83\x65\x83\x80",
                        "JET_GRAFFITI_S",
                        GAME_TITLE " \x83\x58\x83\x82\x81\x5b\x83\x8b",
                        "JET_GRAFFITI_L",
                        GAME_TITLE " \x83\x89\x81\x5b\x83\x57",
                        "JET_GRAFFITI_X",
                        GAME_TITLE " \x82\x77\x81\x45\x83\x89\x81\x5b\x83\x57",
                        "%d",
                        "EXEC_FILE"};
#elif defined(JGR_EU)
SaveNames save_names = {{"JETSET___SYS", "JETSET___SMA", "JETSET___LAR",
                         "JETSET___XLA", "JETSET___NET", "JETSET____VM"},
                        "JET_SYSTEM",
                        "JETSETRADIO SYSTEM",
                        "JET_GRAFFITI_S",
                        "JETSETRADIO SMALL",
                        "JET_GRAFFITI_L",
                        "JETSETRADIO LARGE",
                        "JET_GRAFFITI_X",
                        "JETSETRADIO XLARGE",
                        "%d",
                        "EXEC_FILE"};
#endif

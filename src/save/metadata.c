#include "save/metadata.h"
#include "task/transition.h"

/* each list is one part, then the entry of zeros that ends it */
SaveFile system_files[2] = {
    {make_system, system_size, save_names.files[SAVE_SYSTEM]}};
SaveFile small_files[2] = {
    {make_small, small_size, save_names.files[SAVE_SMALL]}};
SaveFile large_files[2] = {
    {make_large, large_size, save_names.files[SAVE_LARGE]}};
SaveFile xlarge_files[2] = {
    {make_xlarge, xlarge_size, save_names.files[SAVE_XLARGE]}};

/* by graffiti size, small first */
GraffitiList graffiti_banks = {
    {GRF_GRAFFITI_A, GRF_GRAFFITI_B, GRF_GRAFFITI_C}};
GraffitiList graffiti_masks = {{TEXTURE_A, TEXTURE_B, TEXTURE_C}};

#if !defined(JGR_EU) && !defined(JGR_JP)
/* the US release's. labels.c defines De La's and the European releases' */
SaveNames save_names = {{"JETGRIND_SYS", "JETGRIND_SMA", "JETGRIND_LAR",
                         "JETGRIND_XLA", "JETGRIND_NET", "JETGRIND__VM"},
                        "JET_SYSTEM",
                        "JETGRINDRADIO SYSTEM",
                        "JET_GRAFFITI_S",
                        "JETGRINDRADIO SMALL",
                        "JET_GRAFFITI_L",
                        "JETGRINDRADIO LARGE",
                        "JET_GRAFFITI_X",
                        "JETGRINDRADIO XLARGE",
                        "%d",
                        "EXEC_FILE"};
#endif

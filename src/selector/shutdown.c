#include "selector.h"
#include "system/display.h"
#include "system/system.h"

void shutdown_selector(void)
{
    njExitTexture();
    sbExitSystem();
}

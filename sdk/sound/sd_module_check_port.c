#include <sd_work.h>
#include <sg_sd.h>

SDE_ERR sdModuleCheckPort(struct sd_port *port)
{
    SDE_ERR result = SDE_ERR_NOTHING;
    struct sd_port *record = port;

    if (port == NULL) {
        result = SDE_ERR_HANDLE_NULL;
        goto exit;
    }
    if (port == (struct sd_port *)-1 || record->opened != TRUE) {
        result = SDE_ERR_HANDLE_ILLEGAL_VALUE;
        goto exit;
    }
exit:
    if (result != SDE_ERR_NOTHING) {
        sdSysErrTrap((void *)sdModuleCheckPort, result);
    }
    return result;
}

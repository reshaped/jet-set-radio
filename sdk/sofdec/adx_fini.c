#include "adx_fs.h"
#include <string.h>

ADXF_OBJ adxf_obj[ADXF_OBJ_MAX];
ADXF_PTINFO *adxf_ptinfo[ADXF_PART_MAX];
Sint32 adxf_ocbi_fg;
ADXF_CMD_HSTRY adxf_cmd_hstry[ADXF_CMD_HSTRY_MAX];
Uint16 adxf_cmd_ncall[ADXF_CMD_NUM_MAX];
Sint32 adxf_hstry_no;

void ADXF_Init(void)
{
    memset(adxf_obj, 0, sizeof(adxf_obj));
    memset(adxf_ptinfo, 0, sizeof(adxf_ptinfo));
    memset(adxf_cmd_hstry, 0xff, sizeof(adxf_cmd_hstry));
    memset(adxf_cmd_ncall, 0, sizeof(adxf_cmd_ncall));
    adxf_hstry_no = 0;
    adxf_ocbi_fg = 0;
}

void ADXF_Finish(void)
{
    adxf_ocbi_fg = 0;
    adxf_hstry_no = 0;
    memset(adxf_cmd_ncall, 0, sizeof(adxf_cmd_ncall));
    memset(adxf_cmd_hstry, 0xff, sizeof(adxf_cmd_hstry));
    memset(adxf_ptinfo, 0, sizeof(adxf_ptinfo));
    memset(adxf_obj, 0, sizeof(adxf_obj));
}

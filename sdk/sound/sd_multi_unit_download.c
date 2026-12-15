#include <sd_work.h>
#include <sg_sd.h>
#include <sg_xpt.h>

/* the header that multi-unit data opens with. a table of num rows follows
 * it */
struct multi_unit_head {
    SDE_DATA_TYPE type;
    Uint8 ver;
    Uint8 unk_05[3];
    Sint32 num;
    Uint8 unk_0c[20];
};
#define MULTI_UNIT_VER 2
/* a row of the table: a bank, where to map it, and the data to carry to
 * it. a size below 0 maps nothing, and a data_size of 0 or less carries
 * nothing. data_ofs counts bytes from the header's start */
struct multi_unit_row {
    SDE_DATA_TYPE type;
    Sint32 bank;
    Sint32 adr;
    Sint32 size;
    Sint32 data_ofs;
    Sint32 data_size;
    Sint32 unk_18[2];
};

SDE_ERR sdMultiUnitDownload(SDMEMBLK handle)
{
    SDE_ERR result = SDE_ERR_NOTHING;
    struct multi_unit_head *head;
    struct multi_unit_row *row;
    Sint32 num;
    Sint32 i;

    (void)&head;
    if (sdgWrkPtr == NULL) {
        result = SDE_ERR_NO_INIT;
        goto exit;
    }
    if (handle == NULL) {
        result = SDE_ERR_HANDLE_NULL;
        goto exit;
    }
    head = (struct multi_unit_head *)((struct sd_memblk *)handle)->set_ptr;
    if (head == NULL || head == (struct multi_unit_head *)-1) {
        result = SDE_ERR_PTR_NULL;
        goto exit;
    }
    if (head->type != SDE_DATA_TYPE_MULTI_UNIT) {
        result = SDE_ERR_DATA_ILLEGAL_TYPE;
        goto exit;
    }
    num = head->num;
    row = (struct multi_unit_row *)(head + 1);
    if (head->ver != MULTI_UNIT_VER) {
        result = SDE_ERR_DATA_ILLEGAL_VER;
        goto exit;
    }
    for (i = 0; i < num; i++, row++) {
        if (row->size >= 0) {
            result =
                sdSndMemAllocateBank(row->type, row->bank, row->adr, row->size);
            if (result != SDE_ERR_NOTHING) {
                goto exit;
            }
        }
        if (row->data_size > 0) {
            void *data = (char *)head + row->data_ofs;
            Sint32 size = row->data_size;

            result = sdMemBlkSetPrm(sdgWrkPtr->unit_blk, data, size,
                                    SDD_MEMBLK_SYNC_FUNC, NULL);
            if (result != SDE_ERR_NOTHING) {
                goto exit;
            }
            result = sdBankDownload(sdgWrkPtr->unit_blk, row->type, row->bank);
            if (result != SDE_ERR_NOTHING) {
                goto exit;
            }
        }
    }
exit:
    if (result != SDE_ERR_NOTHING) {
        sdSysErrTrap((void *)sdMultiUnitDownload, result);
    }
    return result;
}

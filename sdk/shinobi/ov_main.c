/* the overlay library. it keeps a table of the libraries that modules share,
 * each with a count of its opens. it enters and deletes a module's libraries
 * in the table, and runs a module */
#include <machine.h>
#include <sg_ov.h>
#include <sg_xpt.h>
#include <string.h>

/* the two words every module finds the library table through: its address
 * and its capacity */
#define LIBTBL (*(OVS_LIBTBL **)OVD_LIBTBL_ADR_PTR)
#define LIBTBL_MAX (*(Sint32 *)OVD_LIBTBL_ADR_MAX)

const char *const ovgBuild = "\nov Ver.1.00Build:Apr 23 1999 22:13:01\n";

/* the IDs of the two records that bracket a module's libraries in its
 * libobj. each fills a UUID's bytes, with no NUL after them */
/* NOLINTBEGIN(clang-diagnostic-unterminated-string-initialization) */
#ifdef NONMATCHING
__attribute__((nonstring))
#endif
const char ovg_mdl_start_lidstr[sizeof(UUID)] = "Lib Handle Start";
#ifdef NONMATCHING
__attribute__((nonstring))
#endif
const char ovg_mdl_end_lidstr[sizeof(UUID)] = "Lib Handle End  ";
/* NOLINTEND(clang-diagnostic-unterminated-string-initialization) */

OVS_LIB_OBJ ovg_libhdl = {NULL, OVD_VERSION_NO, OVD_REVISION_NO, 0, 0,
                          0,    OVD_LID};

void ovLockCs(OV_CS *cs);
void ovUnlockCs(const OV_CS *cs);
OVS_LIBTBL *ovGetLibTbl(Sint32 *max);
Sint32 ovSearchLib(OVLIB lib);
Sint32 ovSearchLibByUuid(UUID *lid);

/* mask every interrupt, and save the mask it replaces in *cs for ovUnlockCs
 * to restore */
void ovLockCs(OV_CS *cs)
{
    *cs = get_imask();
    set_imask(IMASK_ALL);
}

void ovUnlockCs(const OV_CS *cs)
{
    set_imask(*cs);
}

/* return the library table, and store its capacity in *max. where no table
 * is set, the call first has ovInit set the default one */
OVS_LIBTBL *ovGetLibTbl(Sint32 *max)
{
    OVS_LIBTBL *table = LIBTBL;

    if (table == NULL) {
        ovInit((void *)OVD_DEF_LIBTBL_ADR, OVD_DEF_LIBTBL_MAX);
    }
    table = LIBTBL;
    *max = LIBTBL_MAX;
    return table;
}

/* find lib in the library table. return its index, or
 * OVE_ERR_INVALID_LIB_HDL where the table doesn't hold it */
Sint32 ovSearchLib(OVLIB lib)
{
    Sint32 max;
    int i;
    OVS_LIBTBL *table = ovGetLibTbl(&max);

    for (i = 0; i < table->nlib; i++) {
        if (lib == table->entry[i].lib) {
            return i;
        }
    }
    return OVE_ERR_INVALID_LIB_HDL;
}

/* find the library with ID *lid in the library table. return its index, or
 * OVE_ERR_INVALID_LIB_ID where the table holds none */
Sint32 ovSearchLibByUuid(UUID *lid)
{
    Sint32 max;
    int i;
    OVS_LIBTBL *table = ovGetLibTbl(&max);
    OVLIB lib;

    for (i = 0; i < table->nlib; i++) {
        lib = table->entry[i].lib;
        if (memcmp(lid, &lib->lid, sizeof(UUID)) == 0) {
            return i;
        }
    }
    return OVE_ERR_INVALID_LIB_ID;
}

void ovInit(void *ovltbl, Sint32 nlib)
{
    LIBTBL = ovltbl;
    LIBTBL_MAX = nlib;
}

void ovFinish(void)
{
}

OVLIB ovLibOpen(UUID *lid)
{
    OV_CS cs;
    Sint32 max;
    int i;
    OVS_LIBTBL *table;
    OVLIB lib;

    ovLockCs(&cs);
    table = ovGetLibTbl(&max);
    i = ovSearchLibByUuid(lid);
    if (i >= 0) {
        lib = table->entry[i].lib;
        table->entry[i].ref++;
    } else {
        lib = NULL;
    }
    ovUnlockCs(&cs);
    return lib;
}

void ovLibClose(UUID *lid)
{
    OV_CS cs;
    Sint32 max;
    int i;
    /* NOLINTNEXTLINE(clang-diagnostic-unused-but-set-variable) */
    OVE_ERR err;
    OVS_LIBTBL *table;

    ovLockCs(&cs);
    table = ovGetLibTbl(&max);
    i = ovSearchLibByUuid(lid);
    if (i >= 0) {
        err = OVE_ERR_OK;
        table->entry[i].ref--;
    } else {
        err = OVE_ERR_INVALID_LIB_ID;
    }
    ovUnlockCs(&cs);
}

OVE_ERR ovLibEntryTbl(OVLIB lib)
{
    OV_CS cs;
    Sint32 max;
    int i;
    OVS_LIBTBL *table;

    ovLockCs(&cs);
    table = ovGetLibTbl(&max);
    i = ovSearchLibByUuid(&lib->lid);
    if (i < 0) {
        int last = table->nlib;
        unsigned int entry = last;

        table->entry[entry].lib = lib;
        table->entry[entry].ref = 0;
        table->nlib++;
    }
    ovUnlockCs(&cs);
    return OVE_ERR_OK;
}

OVE_ERR ovLibDeleteTbl(OVLIB lib)
{
    OV_CS cs;
    Sint32 max;
    int i;
    int found;
    OVE_ERR err;
    OVS_LIBTBL *table;

    ovLockCs(&cs);
    table = ovGetLibTbl(&max);
    found = ovSearchLib(lib);
    if (found >= 0) {
        table->nlib--;
        for (i = found; i < table->nlib; i++) {
            int next;

            table->entry[i].lib = table->entry[next = i + 1].lib;
            table->entry[i].ref = table->entry[next].ref;
        }
        table->entry[i].lib = NULL;
        table->entry[i].ref = 0;
        err = OVE_ERR_OK;
    } else {
        err = OVE_ERR_INVALID_LIB_ID;
    }
    ovUnlockCs(&cs);
    return err;
}

OVLIB_IF ovLibGetLibIf(OVLIB lib)
{
    return lib->lif;
}

void ovLibGetVersion(OVLIB lib, Uint8 *ver, Uint8 *revi)
{
    *ver = lib->ver;
    *revi = lib->revi;
}

UUID *ovLibGetUuid(OVLIB lib)
{
    return &lib->lid;
}

OVE_ERR ovMdlEntryTbl(OVMDL ovmdl)
{
    const char *start = ovg_mdl_start_lidstr;
    const char *end = ovg_mdl_end_lidstr;
    OVLIB lib;
    int i;

    if (memcmp(&ovmdl->libobj[0].lid, start, sizeof(UUID)) != 0) {
        return OVE_ERR_INVALID_FORMAT;
    }
    for (i = 1;; i++) {
        lib = &ovmdl->libobj[i];
        if (memcmp(&lib->lid, end, sizeof(UUID)) == 0) {
            break;
        }
        ovLibEntryTbl(lib);
    }
    return OVE_ERR_OK;
}

OVE_ERR ovMdlDeleteTbl(OVMDL ovmdl)
{
    const char *start = ovg_mdl_start_lidstr;
    const char *end = ovg_mdl_end_lidstr;
    OVLIB lib;
    int i;

    if (memcmp(&ovmdl->libobj[0].lid, start, sizeof(UUID)) != 0) {
        return OVE_ERR_INVALID_FORMAT;
    }
    for (i = 1;; i++) {
        lib = &ovmdl->libobj[i];
        if (memcmp(&lib->lid, end, sizeof(UUID)) == 0) {
            break;
        }
        ovLibDeleteTbl(lib);
    }
    return OVE_ERR_OK;
}

Sint32 ovMdlExec(OVMDL ovmdl)
{
#ifdef NONMATCHING
    return ((Sint32 (*)(void))((Uint32)ovmdl | P2))();
#else
    /* the original returns nothing in C. the module's result stays in R0,
     * where ovMdlExec's caller reads it */
    ((Sint32 (*)(void))((Uint32)ovmdl | P2))();
    /* NOLINTNEXTLINE(clang-diagnostic-return-type) */
#endif
}

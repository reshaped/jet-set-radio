/* the overlay library. it keeps a table of libraries, each known by its ID.
 * a module enters its libraries in the table. the four ovLib calls that
 * read or change the table mask every interrupt while they do */
#ifndef SG_OV_H
#define SG_OV_H
#include <sg_xpt.h>

#ifndef UUID_DEFINED
#define UUID_DEFINED
typedef struct _UUID {
    Uint32 Data1;
    Uint16 Data2;
    Uint16 Data3;
    Uint8 Data4[8];
} UUID;
#endif

/* the overlay library's own ID, version and revision */
#define OVD_LID                                                                \
    {0xba7e0a00,                                                               \
     0xbda9,                                                                   \
     0x11d1,                                                                   \
     {0x8a, 0xeb, 0x00, 0x60, 0x08, 0x95, 0x62, 0x5f}}
#define OVD_VERSION_NO 0x01
#define OVD_REVISION_NO 0x00

typedef enum {
    OVE_ERR_OK = 0,
    OVE_ERR_INVALID_FORMAT = -1,
    OVE_ERR_INVALID_LIB_ID = -2,
    OVE_ERR_INVALID_LIB_HDL = -3
} OVE_ERR;

/* a library's handle. lif points to the library's interface, and lid is its
 * ID. ver and revi are its version and revision */
typedef struct {
    struct _ov_lif *lif;
    Uint8 ver;
    Uint8 revi;
    Sint16 rsv1;
    Sint32 rsv2;
    Sint32 rsv3;
    UUID lid;
} OVS_LIB_OBJ;
typedef OVS_LIB_OBJ *OVLIB;
typedef struct _ov_lif OVS_LIB_IF;
typedef OVS_LIB_IF *OVLIB_IF;

/* a module. ovMdlExec calls the module's first byte, so rsv holds code.
 * libobj is a list of library handles between two records. the record that
 * opens the list has the 16 bytes "Lib Handle Start" for its lid. the one
 * that closes it has "Lib Handle End  " */
typedef struct {
    Sint32 rsv[8];
    OVS_LIB_OBJ libobj[1];
} OVS_MDL_OBJ;
typedef OVS_MDL_OBJ *OVMDL;

/* an interrupt mask, saved while a call masks every interrupt */
typedef Sint32 OV_CS;

/* the addresses of two words: the library table's address, and its
 * capacity */
#define OVD_LIBTBL_ADR_PTR 0x8c00fff0
#define OVD_LIBTBL_ADR_MAX 0x8c00fff4
/* the default table's address and capacity. a call that finds the table's
 * address null passes the two to ovInit first */
#define OVD_DEF_LIBTBL_ADR 0x8c00fc00
#define OVD_DEF_LIBTBL_MAX 120
/* the library table: nlib entries, each a library's handle and the count of
 * its references */
typedef struct {
    Sint32 nlib;
    Sint32 rsv1;
    struct {
        OVLIB lib;
        Sint32 ref;
    } entry[1];
} OVS_LIBTBL;

/* the overlay library's own handle */
extern OVS_LIB_OBJ ovg_libhdl;

/* add 1 to the references of the library whose ID is *lid, and return its
 * handle. it returns null when the table holds no such library */
OVLIB ovLibOpen(UUID *lid);
/* take 1 from the references of the library whose ID is *lid. a library
 * with none left stays in the table */
void ovLibClose(UUID *lid);
/* ovMdlEntryTbl passes each library handle in ovmdl's list to ovLibEntryTbl,
 * and ovMdlDeleteTbl each to ovLibDeleteTbl. each returns OVE_ERR_OK. it
 * returns OVE_ERR_INVALID_FORMAT, and does nothing, when the list's opening
 * record is missing. nothing bounds its search for the closing record */
OVE_ERR ovMdlEntryTbl(OVMDL ovmdl);
OVE_ERR ovMdlDeleteTbl(OVMDL ovmdl);
/* call the module at ovmdl through P2, uncached, and return what it
 * returns */
Sint32 ovMdlExec(OVMDL ovmdl);
OVLIB_IF ovLibGetLibIf(OVLIB lib);
void ovLibGetVersion(OVLIB lib, Uint8 *ver, Uint8 *revi);
UUID *ovLibGetUuid(OVLIB lib);
/* make the OVS_LIBTBL at ovltbl the library table, and nlib its capacity.
 * the table's count and entries stay as they are, so the caller sets them
 * first. no call checks the capacity */
void ovInit(void *ovltbl, Sint32 nlib);
/* ovFinish does nothing */
void ovFinish(void);
/* add lib to the table with no references, unless the table holds a library
 * of its ID already. it returns OVE_ERR_OK either way */
OVE_ERR ovLibEntryTbl(OVLIB lib);
/* take lib out of the table, and close its gap. it returns
 * OVE_ERR_INVALID_LIB_ID when the table doesn't hold that handle */
OVE_ERR ovLibDeleteTbl(OVLIB lib);

#endif

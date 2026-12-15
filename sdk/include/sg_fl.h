/* the boot ROM's flash memory services */
#ifndef SG_FL_H
#define SG_FL_H
#include <sg_xpt.h>

/* the flash memory manager takes a block's number from 1 to one less than
 * this */
#define SYD_BT_FL_MAXBLOCK 5

/* the results the flash memory manager tests for. an erase that succeeds
 * returns SYD_BT_FL_OK. a read or an erase that fails returns
 * SYD_BT_FL_ERR */
#define SYD_BT_FL_OK 0
#define SYD_BT_FL_ERR (-1)

/* a block's address in the flash, and its size in bytes */
typedef struct SYS_BT_FL_BLK_INFO {
    Sint32 fmaddr;
    Sint32 size;
} SY_BT_FL_BLKINFO;

/* store the address and size of block part in *info. the flash memory
 * manager reads *info whatever syBtFlGetInfo returns */
Sint32 syBtFlGetInfo(Sint32 part, SY_BT_FL_BLKINFO *info);
/* read size bytes of the flash at address into buffer */
Sint32 syBtFlRead(Sint32 address, void *buffer, Sint32 size);
/* write size bytes from buffer to the flash at address. the flash memory
 * manager takes any result but size for a failure */
Sint32 syBtFlWrite(Sint32 address, void *buffer, Sint32 size);
/* erase a block. the flash memory manager passes the block's address, as
 * syBtFlGetInfo gave it */
Sint32 syBtFlDeleteSct(Sint32 address);

#endif

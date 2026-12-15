/* Shinobi's store queues: the pages that map them, and a destination's
 * address through them */
#ifndef SG_SQ_H
#define SG_SQ_H
#include <sg_xpt.h>

/* map the store queues onto main memory and the tile accelerator's two FIFOs.
 * that takes 25 pages of a megabyte each. it adds them only while the MMU
 * translates addresses */
void sySqInit(void);
/* delete the 25 pages. it doesn't test that sySqInit added them. where
 * sySqInit added none, each delete is of the MMU's entry 0 */
void sySqFinish(void);
/* the store queue address that writes to dstArray. it keeps dstArray's low
 * 24 bits. above them it puts 0xe0 where dstArray's physical address is
 * below 0x0d000000. it puts 0xe1 for any other */
void *sySqStart(void *dstArray);
/* the destination that store queue address sqArray writes to. it keeps
 * sqArray's low 24 bits. above them it puts 0x8c, main memory's cached
 * address, for an sqArray below 0xe1000000. it puts 0x10 for any other */
void *sySqEnd(void *sqArray);

#endif

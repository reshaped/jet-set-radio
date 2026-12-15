/* the ADX file system's calls on the SH-4's operand cache */
#ifndef ADX_FCCH_H
#define ADX_FCCH_H
#include <sg_xpt.h>

/* the cache calls' version, in four bytes. nothing reads it */
extern const Uint8 adxf_cch_ver[4];

/* empty the operand cache. it writes each line the cache changed to memory,
 * then drops every line. in RAM mode it leaves alone the entries given over
 * to RAM. it masks every interrupt meanwhile */
void adxf_purge_all(void);
/* empty the operand cache as adxf_purge_all does, then set CCR, the cache
 * control register, to ccr. it then sets CCR's two bits that empty the
 * instruction cache and the operand cache. the SH-4 takes a write to CCR
 * only from code in P2, the area that maps memory uncached. this makes no
 * jump there, so it has to be called through its P2 address. nothing calls
 * it */
void ADXF_InitCache_P2_(Uint32 ccr);
/* drop the operand cache's lines that hold any of the bsize bytes at buf. a
 * dropped line is not written to memory first. its unwritten bytes are
 * lost, those outside the range on the first and last lines too. a bsize of
 * 0 does nothing, and any other is read as unsigned. a range of 0x30000
 * bytes or more takes one pass over the cache's entries, with every
 * interrupt masked */
/* @bug in index mode, that pass over the cache's second half can drop no
 * line but the range's last */
void ADXF_Ocbi(void *buf, Sint32 bsize);

#endif

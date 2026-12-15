/* a global index's listings among the texture records, a free record's mark
 * and a disc sector's size. Ninja's texture loaders share them */
#ifndef NJTEXMEM_H
#define NJTEXMEM_H

/* how a texture's global index stands among the texture records:
 *
 *   UNLISTED    no record has it
 *   OTHER_BANK  a record has it, but none in the texture's palette bank
 *   LISTED      a record has it and, for a texture with a palette bank, the
 *               bank too */
#define OTHER_BANK 0
#define LISTED 1
#define UNLISTED 2

/* the global index and bank of a free record */
#define TEXMEM_FREE 0xffffffff

/* a disc sector's bytes, GDD_FS_SCTSIZE, as a shift */
#define SECTOR_SHIFT 11

/* the record whose address *handle holds */
#define RECORD(handle) ((NJS_TEXMEMLIST *)*(handle))

#endif

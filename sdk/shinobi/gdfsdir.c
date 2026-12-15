/* GD file system directory reads and searches */
#include <sg_xpt.h>
#include <shinobi.h>

#include "shinobi/gdfs.h"

/* byte offsets in an ISO 9660 directory record. the record stores its extent
 * and its size twice each, little-endian first and then big-endian. DR_EXTENT
 * and DR_SIZE are the little-endian copies */
#define DR_LEN 0
#define DR_EXTENT 2
#define DR_SIZE 10
#define DR_FLAGS 25
#define DR_NAME_LEN 32
#define DR_NAME 33
/* the shortest record with a name */
#define DR_MIN_LEN 34
/* the one-byte names of a directory's own record and its parent's */
#define DR_NAME_SELF 0
#define DR_NAME_PARENT 1
/* the bytes of the version that ends a file's name: ;1 */
#define VERSION_LEN 2

/* a record of the ISO 9660 type L path table, whose numbers are
 * little-endian */
struct path_record {
    Uint8 name_len;
    Uint8 ext_len; /* extended attribute length in logical blocks */
    Uint8 extent[4]; /* the directory's first sector */
    Uint8 parent[2]; /* the parent's record number, from 1 */
    /* name_len bytes without a terminator, followed by a pad byte if
     * name_len is odd. the root's identifier is one zero byte */
    char name[1];
};
/* bytes before a path table record's name */
#define PT_HEADER 8
/* the root's record number, which is also its parent's */
#define ROOT_RECORD 1

static char name_upper(char c)
{
    if (c >= 'a' && c <= 'z') {
        c -= 'a' - 'A';
    }
    return c;
}

void gdFsMemcpy(const void *src, void *dst, Sint32 size)
{
    const char *from = src;
    char *to = dst;

    while (size > 0) {
        *to++ = *from++;
        size--;
    }
}

/* whether name and str match in their first size characters, ignoring
 * case. where name ends sooner, str must end at the same place */
static Bool name_starts(const char *name, const char *str, Sint32 size)
{
    while (size > 0) {
        if (*name != '\0') {
            if (name_upper(*name++) != name_upper(*str++)) {
                return FALSE;
            }
        } else {
            if (*str == '\0') {
                return TRUE;
            }
            return FALSE;
        }
        size--;
    }
    return TRUE;
}

static Bool name_same(const char *name, const char *str)
{
    while (*name != '\0') {
        if (*name++ != *str++) {
            return FALSE;
        }
    }
    if (*str != '\0') {
        return FALSE;
    }
    return TRUE;
}

static Bool name_same_any_case(const char *name, const char *str)
{
    while (*name != '\0') {
        if (name_upper(*name++) != name_upper(*str++)) {
            return FALSE;
        }
    }
    if (*str != '\0') {
        return FALSE;
    }
    return TRUE;
}

/* the length of the name that starts path: its characters up to the first
 * that is in sep, or to its end */
static Sint32 name_len(const char *path, const char *sep)
{
    const char *s;
    Sint32 len = 0;

    while (*path != '\0') {
        for (s = sep; *s != '\0'; s++) {
            if (*path == *s) {
                return len;
            }
        }
        path++;
        len++;
    }
    return len;
}

/* a name's search ID: one byte, the same for names that differ only in
 * case. gdFsSearchName compares IDs before it compares names */
static Sint32 name_sid(const char *name)
{
    Uint32 sum = 218;

    while (*name != '\0') {
        sum += (Uint8)name_upper(*name++);
    }
    return (Uint8)(sum >> 2);
}

/* copy the directory record at dr into ent, and return the record's length.
 * a file's name loses its version. a directory's own record and its parent's
 * take the names "." and "..". it returns 0 for a length byte below
 * DR_MIN_LEN, as the zeros after a sector's last record are. ent then stays
 * as it was */
static Sint32 read_dirrec(Uint8 *dr, GDFS_DIRREC_ENT *ent)
{
    Sint32 len;

    if (dr[DR_LEN] < DR_MIN_LEN) {
        return 0;
    }
    gdFsMemcpy(dr + DR_EXTENT, &ent->sector, 4);
    gdFsMemcpy(dr + DR_SIZE, &ent->fsize, 4);
    ent->flag = dr[DR_FLAGS];
    len = dr[DR_NAME_LEN];
    if (!(ent->flag & GDD_FF_DIRECTORY)) {
        len -= VERSION_LEN;
    }
    gdFsMemcpy(dr + DR_NAME, ent->fname, len);
    ent->fname[len] = '\0';
    if (ent->flag & GDD_FF_DIRECTORY) {
        if (ent->fname[0] == DR_NAME_SELF) {
            ent->fname[0] = '.';
        } else if (ent->fname[0] == DR_NAME_PARENT) {
            ent->fname[0] = '.';
            ent->fname[1] = '.';
            ent->fname[2] = '\0';
        }
    }
    ent->sid = name_sid((const char *)ent->fname);
    return dr[DR_LEN];
}

Sint32 gdFsGetDirEnt(Uint8 *buf, Sint32 fad, GDFS_DIRREC gf_dirrec, Sint32 size)
{
    Uint8 *dr;
    GDFS_DIRREC_ENT *ent = gf_dirrec->dirrec_tbl;
    Uint8 *end;
    Sint32 num;
    Sint32 max_ent;
    Sint32 result;

    if (gf_dirrec->dir_fad == fad) {
        return GDD_ERR_OK;
    }
    gf_dirrec->dir_fad = fad;
    num = 0;
    max_ent = gf_dirrec->max_ent;
#ifdef NONMATCHING
    /* every path that reads dr below sets it in the loop first, so this
     * assignment changes no result. it spares GCC a maybe-uninitialized
     * warning, which the port's -Werror would make an error */
    dr = buf;
#endif
    end = buf + GDD_FS_SCTSIZE;
    while (size > 0) {
        result = gdFsReadWG(fad, 1, buf);
        if (result != GDD_ERR_OK) {
            gf_dirrec->dir_fad = 0;
            return result;
        }
        dr = buf;
        while (num < max_ent) {
            if ((result = read_dirrec(dr, ent)) == 0) {
                break;
            }
            if (num == 0 && ent->fsize != size) {
                size = ent->fsize;
            }
            dr += result;
            ent++;
            num++;
            if (dr >= end) {
                break;
            }
        }
        if (num >= max_ent) {
            break;
        }
        size -= GDD_FS_SCTSIZE;
        fad++;
    }
    gf_dirrec->dir_num = num;
    /* a full table means GDD_ERR_DIROVER. the exception is a table that
     * filled in the directory's last sector, with no record after dr */
    if (num == max_ent && size != 0) {
        if (size != GDD_FS_SCTSIZE) {
            goto over;
        }
        if (dr < end) {
            if (*dr != 0) {
            over:
                gf_dirrec->dir_fad = 0;
                return GDD_ERR_DIROVER;
            }
        }
    }
    return GDD_ERR_OK;
}

Sint32 gdFsSearchName(const char *name, GDFS_DIRREC gf_dirrec, Bool exact)
{
    Sint32 dir_num = gf_dirrec->dir_num;
    GDFS_DIRREC_ENT *ent = gf_dirrec->dirrec_tbl;
    Uint8 sid = name_sid(name);
    Sint32 i;

    for (i = 0; i < dir_num; i++, ent++) {
        if (ent->sid == sid) {
            if (exact == TRUE) {
                if (name_same(name, (const char *)ent->fname) == TRUE) {
                    return i + 1;
                }
            } else {
                if (name_same_any_case(name, (const char *)ent->fname) ==
                    TRUE) {
                    return i + 1;
                }
            }
        }
    }
    return 0;
}

Sint32 gdFsSearchPath(Uint8 *buf, Sint32 fad, Sint32 size, const char *path)
{
    Sint32 parent;
    Sint32 no;
    Sint32 len;
    const char *name;
    Uint8 *pt;
    Uint8 *end;
    struct path_record *cur;
    struct path_record *rec;
    Uint16 rec_parent;
    Sint32 result;
    Sint32 step;
    Sint32 done;

    parent = ROOT_RECORD;
    done = 0;
    no = ROOT_RECORD;
    name = path + 1;
    pt = buf + GDD_FS_SCTSIZE;
    len = 0;
    cur = (struct path_record *)pt;
    end = (Uint8 *)cur;
    for (;;) {
        cur = (struct path_record *)pt;
        /* where the record at pt reaches the sector's end or crosses it, the
         * next sector is read. the record's bytes in this sector first move to
         * just before buf, so the new bytes continue them */
        if (pt >= end ||
            cur->name_len + (cur->name_len & 1) + PT_HEADER + pt >= end) {
            step = buf + GDD_FS_SCTSIZE - pt;
            cur = (struct path_record *)(buf - step);
            gdFsMemcpy(pt, cur, step);
            result = gdFsReadWG(fad, 1, buf);
            if (result != GDD_ERR_OK) {
                break;
            }
            pt = (Uint8 *)cur;
            fad++;
        }
        rec = cur;
        gdFsMemcpy(rec->parent, &rec_parent, 2);
        if (rec_parent == parent &&
            (no == ROOT_RECORD ||
             (rec->name_len == len && name_starts(rec->name, name, len)))) {
            name += len;
            parent = no;
            if (*name == '\0') {
                return gdFsGetLE4(rec->extent);
            }
            if (no != ROOT_RECORD) {
                name++;
            }
            len = name_len(name, "/\\");
        }
        no++;
        done += step = rec->name_len + (rec->name_len & 1) + PT_HEADER;
        pt += step;
        if (done >= size) {
            break;
        }
    }
    return 0;
}

Sint32 gdFsSearchPath_dds(Uint8 *buf, Sint32 fad, Sint32 size, const char *path,
                          const char *first_name)
{
    Sint32 parent;
    Sint32 no;
    Sint32 done;
    Sint32 len;
    Bool first;
    Sint32 first_len;
    Sint32 want;
    const char *match;
    const char *s;
    const char *name;
    Uint8 *pt;
    Uint8 *end;
    struct path_record *cur;
    struct path_record *rec;
    Uint16 rec_parent;
    Sint32 step;
    Sint32 result;

    name = path;
    first = TRUE;
    first_len = 0;
    s = first_name;
    while (*s++ != '\0') {
        first_len++;
    }
    name++;
    parent = ROOT_RECORD;
    no = ROOT_RECORD;
    done = 0;
    pt = buf + GDD_FS_SCTSIZE;
    cur = (struct path_record *)pt;
    end = (Uint8 *)cur;
    len = 0;
    do {
        cur = (struct path_record *)pt;
        if (pt >= end ||
            cur->name_len + (cur->name_len & 1) + PT_HEADER + pt >= end) {
            step = buf + GDD_FS_SCTSIZE - pt;
            cur = (struct path_record *)(buf - step);
            gdFsMemcpy(pt, cur, step);
            result = gdFsReadWG(fad, 1, buf);
            if (result != GDD_ERR_OK) {
                break;
            }
            pt = (Uint8 *)cur;
            fad++;
        }
        rec = cur;
        gdFsMemcpy(rec->parent, &rec_parent, 2);
        if (rec_parent == parent) {
            if (no == ROOT_RECORD) {
                parent = no;
            } else {
                if (first == TRUE) {
                    want = first_len;
                    match = first_name;
                } else {
                    want = len;
                    match = name;
                }
                if (rec->name_len == want &&
                    name_starts((const char *)rec->name, match, want)) {
                    if (!first) {
                        name += len;
                    }
                    if (*name == '\0') {
                        return gdFsGetLE4(rec->extent);
                    }
                    if (first == TRUE) {
                        for (;;) {
                            first = FALSE;
                            break;
                        }
                    } else if (no != ROOT_RECORD) {
                        name++;
                    }
                    len = name_len(name, "/\\");
                    parent = no;
                }
            }
        }
        for (;;) {
            no++;
            break;
        }
        step = rec->name_len + (rec->name_len & 1) + PT_HEADER, done += step;
        pt += step;
    } while (done < size);
    return 0;
}

/* Ginsu's calls. gsExitTo loads the next program and the transfer program,
 * GINXFER.BIN, from the disc. it then starts the transfer program, with a
 * record of where the next program lies */
#include <shinobi.h>
#include <string.h>

int isspace(int c);
int isalnum(int c);
Sint32 syDdsSetAppDir(Sint8 *dir);
Sint32 syDdsSetAppTno(Sint8 track);

enum {
    GS_OK,
    GS_ERROR,
    GS_NO_LOAD_XFER,
    GS_NO_LOAD_NEXT,
    GS_BAD_XFER_HEADER,
    GS_USER_PARTIAL_COPY = 13,
    GS_FORCE_APP_EXIT = 14
};
/* the values of a transfer record's first three words. gsExitTo takes a
 * record of version GCX_VERSION_ID or later */
enum {
    GCX_HEADER_ID = 0x47494e53,
    GCX_VERSION_ID = 1,
    GCX_VERIFY_ID = 0x3ac59e76
};
enum { PATH_SIZE = 64, CMD_SIZE = 256, GCX_SIZE = 0x2000, SECTOR_SIZE = 2048 };
/* gdFsInit's handles, one for each program gsExitTo loads, and its
 * directory's entries */
enum { OPEN_FILES = 2, DIRECTORY_ENTRIES = 1024 };
/* gsGDDALogicalToPhysical moves a track by first_track - APP_TRACK_BASE,
 * and keeps the result from APP_TRACK_BASE to MAX_TRACK */
enum { APP_TRACK_BASE = 4, MAX_TRACK = 95 };
/* low memory can name an app root, a directory that gdFsInit mounts in
 * place of the disc's root. APP_MODE is 1 while it names one, and
 * APP_ROOT_BLANK names none */
#define APP_MODE (*(char *)0x8c0080fc)
#define APP_ROOT_BLANK ' '
#define GD_WORK ((void *)0x8cff0000)
#define DIR_BUFFER ((char *)0x8cfe0000)
#define ROUND_DOWN_64K 0xffff0000

/* the bytes of a transfer record before extra */
enum { GCX_FIELDS_SIZE = 0x380 };
/* a transfer record. the transfer program starts with one, and its code
 * starts size bytes past the record's start. gsExitTo fills that record in
 * from InternalGCX and the next program before it calls that code */
typedef struct Transfer {
    long header, version, verify, size;
    void *load_addr; /* where gsExitTo loaded the next program */
    int sector_count; /* the next program's length in sectors */
    /* first_track is the track gsGDDALogicalToPhysical moves APP_TRACK_BASE
     * to. active is 1 in each record gsExitTo hands on, and 0 in
     * InternalGCX's initializer */
    long first_track, active;
    long exec; /* a function gsExec calls with the record, or 0 */
    long reserved[7];
    char default_program[PATH_SIZE];
    char transfer_program[PATH_SIZE];
    char base_path[PATH_SIZE];
    /* the arguments, as gs_prepCmdLine packs them. the first names the next
     * program */
    char command_line[CMD_SIZE];
    char user_data[CMD_SIZE];
    char corner_icon[PATH_SIZE];
    char default_path[PATH_SIZE];
    char extra[GCX_SIZE - GCX_FIELDS_SIZE]; /* pads the record to GCX_SIZE */
} Transfer;

/* this program's own transfer record */
Transfer InternalGCX = {GCX_HEADER_ID,
                        GCX_VERSION_ID,
                        GCX_VERIFY_ID,
                        sizeof(Transfer),
                        NULL,
                        0,
                        APP_TRACK_BASE,
                        0,
                        0,
                        {0},
                        "\\manifest.bin",
                        "\\ginxfer.bin",
                        "",
                        "\\manifest.bin",
                        "",
                        "\\manifest",
                        "",
                        {0}};

int gsExitTo(const char *cmdline, const char *path, int first_track);

/* pack s's arguments into info->command_line, each ended by a NUL. an
 * empty string after the last ends the list. white space separates the
 * arguments. one that starts with a quote runs to its closing quote. two
 * quotes inside it stand for one. a list that fills the array loses its last
 * argument, whole or cut short. that makes room for the empty string */
void gs_prepCmdLine(Transfer *info, const char *s)
{
    int i = 0, in_arg = 0, quoted = 0;

    memset(info->command_line, 0, CMD_SIZE);
    while (*s && i < CMD_SIZE) {
        if (quoted) {
            if (*s == '"') {
                if (s[1] == '"') {
                    info->command_line[i++] = *s++;
                    ++s;
                } else {
                    info->command_line[i++] = 0;
                    ++s;
                    in_arg = 0;
                    quoted = 0;
                }
            } else {
                info->command_line[i++] = *s++;
            }
        } else if (in_arg) {
            if (isspace(*s)) {
                info->command_line[i++] = 0;
                ++s;
                in_arg = 0;
            } else {
                info->command_line[i++] = *s++;
            }
        } else if (isspace(*s)) {
            ++s;
        } else {
            in_arg = 1;
            quoted = *s == '"';
            if (quoted) {
                ++s;
            }
        }
    }
    /* @bug where s runs out inside an argument whose last byte lands at
     * CMD_SIZE - 2, i stops at CMD_SIZE - 1 and the test misses the list.
     * the array's last byte ends that argument, and no empty string ends the
     * list */
    if (i == CMD_SIZE) {
        info->command_line[--i] = 0;
        while (i--) {
            if (!info->command_line[i]) {
                return;
            }
            info->command_line[i] = 0;
        }
    }
}

int gsInit(void)
{
    return GS_OK;
}

int gsExec(void)
{
    int status;
    if (InternalGCX.exec) {
        int (*exec)(Transfer *) = (int (*)(Transfer *))InternalGCX.exec;
        status = exec(&InternalGCX);
        if (status) {
            return GS_FORCE_APP_EXIT;
        }
    }
    return GS_OK;
}

int gsExit(void)
{
    memcpy(InternalGCX.base_path, InternalGCX.default_path, PATH_SIZE);
    return gsExitTo(InternalGCX.default_program, InternalGCX.default_path,
                    InternalGCX.first_track);
}

/* open name, a path whose last backslash ends its directory, and return
 * gdFsOpen's handle. where that backslash is name's first byte, the
 * directory is the root. the call first makes the directory the current one,
 * and ignores a failure. a name without a backslash opens in the current
 * directory. a name of CMD_SIZE - 1 bytes or more opens nothing and returns
 * null */
GDFS gs_FsOpenEx(const char *name)
{
    char buf[CMD_SIZE];
    char *slash = NULL, *p = buf;

    if ((int)strlen(name) + 1 >= CMD_SIZE) {
        return NULL;
    }
    strcpy(buf, name);
    while (*p) {
        if (*p == '\\') {
            slash = p;
        }
        ++p;
    }
    if (slash) {
        *slash = 0;
        if (slash == buf) {
            gdFsChangeDir("\\");
        } else {
            gdFsChangeDir(buf);
        }
        return gdFsOpen(slash + 1, NULL);
    } else {
        return gdFsOpen(name, NULL);
    }
}

/* load the next program and the transfer program, then start the transfer
 * program. cmdline's first argument names the next program. where no file
 * has that name, the next program is default_program, else
 * \MANIFEST\MANIFEST.BIN, \MANIFEST.BIN or \1ST_READ.BIN. the transfer
 * program is transfer_program, else GINXFER.BIN. gdFsInit and each read
 * repeat until they succeed.
 *
 * cmdline's arguments replace InternalGCX's. the transfer program's record
 * takes InternalGCX's strings and reserved words, with path as its base_path.
 * it also takes the next program's place and length, first_track, and an
 * active of 1. then path, from its first letter or digit, becomes the app
 * root, where path has one. first_track becomes the app root's track.
 *
 * on a failure, gsExitTo calls syBtExit, and returns a GS_ code if syBtExit
 * returns. it calls syBtExit too when the transfer program returns, and then
 * returns GS_OK */
int gsExitTo(const char *cmdline, const char *path, int first_track)
{
    /* command is never read or written. it gives the frame the CMD_SIZE unused
     * bytes that the original's holds */
    char command[CMD_SIZE];
    GDFS loader, next;
    long base;
    long loader_addr;
    Sint32 loader_size, next_size;
    Transfer *out;
    void (*start)(void);
    int result;

    /* a gdFsInit that starts the library then mounts the disc's root, where
     * the paths below start */
    APP_MODE = APP_ROOT_BLANK;
    base = (long)DIR_BUFFER;
    do {
        result = gdFsInit(OPEN_FILES, GD_WORK, DIRECTORY_ENTRIES, DIR_BUFFER);
    } while (result);
    gs_prepCmdLine(&InternalGCX, cmdline);
    loader = gs_FsOpenEx(InternalGCX.transfer_program);
    if (!loader) {
        loader = gs_FsOpenEx("GINXFER.BIN");
    }
    if (!loader) {
        gdFsFinish();
        syBtExit();
        return GS_NO_LOAD_XFER;
    }

    next = gs_FsOpenEx(InternalGCX.command_line);
    if (!next) {
        next = gs_FsOpenEx(InternalGCX.default_program);
    }
    if (!next) {
        next = gs_FsOpenEx("\\MANIFEST\\MANIFEST.BIN");
    }
    if (!next) {
        next = gs_FsOpenEx("\\MANIFEST.BIN");
    }
    if (!next) {
        next = gs_FsOpenEx("\\1ST_READ.BIN");
    }
    if (!next) {
        gdFsFinish();
        syBtExit();
        return GS_NO_LOAD_NEXT;
    }

    /* the transfer program goes below the directory buffer, and the next
     * program below the transfer program */
    gdFsGetFileSize(loader, &loader_size);
    gdFsGetFileSize(next, &next_size);
    loader_addr = (long)((base - loader_size) & ROUND_DOWN_64K);
    base = (long)((loader_addr - next_size) & ROUND_DOWN_64K);
    loader_size = (loader_size + (SECTOR_SIZE - 1)) / SECTOR_SIZE;
    next_size = (next_size + (SECTOR_SIZE - 1)) / SECTOR_SIZE;
    do {
        result = gdFsRead(next, next_size, (void *)base);
    } while (result);
    do {
        result = gdFsRead(loader, loader_size, (void *)loader_addr);
    } while (result);
    gdFsClose(loader);
    gdFsClose(next);
    gdFsFinish();

    out = (Transfer *)loader_addr;
    if (out->header != GCX_HEADER_ID) {
        syBtExit();
        return GS_BAD_XFER_HEADER;
    }
    if (out->version < GCX_VERSION_ID) {
        syBtExit();
        return GS_BAD_XFER_HEADER;
    }
    if (out->verify != GCX_VERIFY_ID) {
        syBtExit();
        return GS_BAD_XFER_HEADER;
    }
    if ((size_t)out->size < sizeof(Transfer)) {
        syBtExit();
        return GS_BAD_XFER_HEADER;
    }

    out->load_addr = (void *)base;
    out->sector_count = next_size;
    out->first_track = first_track;
    out->active = 1;
    out->reserved[0] = InternalGCX.reserved[0];
    out->reserved[1] = InternalGCX.reserved[1];
    out->reserved[2] = InternalGCX.reserved[2];
    out->reserved[3] = InternalGCX.reserved[3];
    out->reserved[4] = InternalGCX.reserved[4];
    out->reserved[5] = InternalGCX.reserved[5];
    out->reserved[6] = InternalGCX.reserved[6];
    memcpy(out->default_program, InternalGCX.default_program, PATH_SIZE);
    memcpy(out->transfer_program, InternalGCX.transfer_program, PATH_SIZE);
    /* @bug the copy reads PATH_SIZE bytes of path whatever its length, and
     * before the test of path for null below */
    memcpy(out->base_path, path, PATH_SIZE);
    memcpy(out->command_line, InternalGCX.command_line, sizeof(command));
    memcpy(out->user_data, InternalGCX.user_data, CMD_SIZE);
    memcpy(out->corner_icon, InternalGCX.corner_icon, PATH_SIZE);
    memcpy(out->default_path, InternalGCX.default_path, PATH_SIZE);

    if (path) {
        while (*path && !isalnum(*path)) {
            ++path;
        }
        if (*path) {
            syDdsSetAppDir((Sint8 *)path);
        }
    }
    syDdsSetAppTno(first_track);
    start = (void (*)(void))(loader_addr + out->size);
    start();
    syBtExit();
    return GS_OK;
}

int gsGDDALogicalToPhysical(int logical)
{
    logical += InternalGCX.first_track - APP_TRACK_BASE;
    if (logical < APP_TRACK_BASE) {
        logical = APP_TRACK_BASE;
    }
    if (logical > MAX_TRACK) {
        logical = MAX_TRACK;
    }
    return logical;
}

const char *gsGetBasePath(void)
{
    return InternalGCX.base_path;
}

const char *gsGetCornerIconPath(void)
{
    const char *path = InternalGCX.corner_icon;
    if (*path) {
        return path;
    }
    return NULL;
}

int gsGetArgC(void)
{
    const char *p = InternalGCX.command_line;
    int count = 0;
    while (*p) {
        while (*p++) {
        }
        /* @bug this step skips the next argument's first byte. so the count
         * stops before any one-byte argument after the first */
        ++p;
        ++count;
    }
    return count;
}

const char *gsGetArgV(int index)
{
    const char *p = InternalGCX.command_line;
    int i = 0;
    while (*p) {
        if (i == index) {
            return p;
        }
        while (*p++) {
        }
        ++i;
    }
    return NULL;
}

int gsSetUserData(const void *src, int size)
{
    int status = GS_OK;
    if (size > CMD_SIZE) {
        size = CMD_SIZE;
        status = GS_USER_PARTIAL_COPY;
    }
    memcpy(InternalGCX.user_data, src, size);
    return status;
}

int gsGetUserData(void *dest, int size)
{
    int status = GS_OK;
    if (size > CMD_SIZE) {
        size = CMD_SIZE;
        status = GS_USER_PARTIAL_COPY;
    }
    memcpy(dest, InternalGCX.user_data, size);
    return status;
}

int gsIsActive(void)
{
    return InternalGCX.active;
}

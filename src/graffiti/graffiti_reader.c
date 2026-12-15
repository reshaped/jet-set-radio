#include "task/scene.h"
#include "runtime.h"
#include "graffiti/graffiti_reader.h"
#include "system/member_offset.h"
#include "save/backup.h"

/* poll_graffiti_ports's modes. every call passes CHECK_DRIVES */
enum { CHECK_DRIVES = 0, SCAN_DRIVES = 2 };
/* the byte offsets of icon_num and visual_type in a backup file's header,
 * which sdk/shinobi/vmsutil.c lays out */
enum { ICON_COUNT_AT = 64, VISUAL_TYPE_AT = 68 };

Task *graffiti_reader;

void init_graffiti_reader(GraffitiReader *reader);
void update_graffiti_reader(GraffitiReader *reader);
void draw_graffiti_reader(Task *task);
void destroy_graffiti_reader(Task *task);
void poll_graffiti_ports(GraffitiReader *reader, int mode);
void scan_graffiti_port(GraffitiReader *reader, int slot);
#ifndef NONMATCHING
/* the original's graffiti_port_index is static in graffiti_counts.c. the
 * calls here reach it at the address the symbol tables give */
int graffiti_port_index(int drive);
#else
static int reader_failed;
static unsigned reader_payload_size;

int graffiti_reader_failed(void)
{
    return reader_failed;
}

unsigned graffiti_reader_payload_size(void)
{
    return reader_payload_size;
}

static void finish_reader_request(GraffitiReader *reader, int failed)
{
    if (failed) {
        reader->size = 0;
        reader_payload_size = 0;
    }
    reader_failed = failed;
    reader->drive = -1;
    reader->file_type = -1;
    reader->index = -1;
    reader->output = 0;
    reader->done = 1;
    reader->state = GRAFFITI_READER_POLL;
}

static void init_graffiti_reader_cb(Task *task)
{
    init_graffiti_reader((GraffitiReader *)task);
}

static void update_graffiti_reader_cb(Task *task)
{
    update_graffiti_reader((GraffitiReader *)task);
}
#endif

Task *create_graffiti_reader(Task *parent)
{
#ifdef NONMATCHING
    return graffiti_reader = create_task(
               parent, update_graffiti_reader_cb, draw_graffiti_reader,
               init_graffiti_reader_cb, destroy_graffiti_reader,
               sizeof(GraffitiReader), TASK_GRAFFITI_READER,
               TASK_WHEN_DISABLED | TASK_WHEN_PAUSED | TASK_WHEN_BUSY);
#else
    return graffiti_reader = create_task(
               parent, (TaskCallback)update_graffiti_reader,
               draw_graffiti_reader, (TaskCallback)init_graffiti_reader,
               destroy_graffiti_reader, sizeof(GraffitiReader),
               TASK_GRAFFITI_READER,
               TASK_WHEN_DISABLED | TASK_WHEN_PAUSED | TASK_WHEN_BUSY);
#endif
}

/* LIST(field) and FLAG(field) are that member of the port that lies offset
 * bytes into ports. LIST adds ports[0].field's offset in GraffitiReader to
 * base, which must be the reader's address plus offset. FLAG adds offset to
 * the address of ports[0].field. the original's code reaches lists and flags
 * these two ways */
#define LIST(field)                                                            \
    (*(GraffitiFileList *)((char *)base +                                      \
                           MEMBER_OFFSET(GraffitiReader, ports[0].field)))
#define FLAG(field) GRAFFITI_PORT_FIELD(signed char, reader, field, offset)
/* set every flag of the port at offset but network. the original sets
 * network only when a scan finds its file */
#define SET_FLAGS(value)                                                       \
    FLAG(custom_flags[0]) = value;                                             \
    FLAG(custom_flags[1]) = value;                                             \
    FLAG(custom_flags[2]) = value;                                             \
    FLAG(spare_flags[0]) = value;                                              \
    FLAG(spare_flags[1]) = value;                                              \
    FLAG(spare_flags[2]) = value;                                              \
    FLAG(system) = value;                                                      \
    FLAG(vm) = value

#pragma opt_propagation off
void init_graffiti_reader(GraffitiReader *reader)
{
    int i;
    char *base;
    int offset;

    start_cards();
    reader->state = GRAFFITI_READER_INIT;
    reader->ticks = 0;
    reader->drive = -1;
    reader->file_type = -1;
    reader->index = -1;
    reader->output = 0;
#ifdef NONMATCHING
    reader->size = 0;
    reader->done = 0;
    reader_failed = 0;
    reader_payload_size = 0;
#endif
    i = 0;
    if (i < GRAFFITI_PORTS) {
        base = (char *)reader + i * sizeof(GraffitiPort);
        offset = i;
        do {
            init_graffiti_list(&LIST(small));
            init_graffiti_list(&LIST(large));
            init_graffiti_list(&LIST(xlarge));
#ifdef NONMATCHING
            init_graffiti_list(&reader->ports[i].dreamkey);
            reader->ports[i].network = -1;
#endif
            SET_FLAGS(-1);
            i++;
            base += sizeof(GraffitiPort);
            offset += sizeof(GraffitiPort);
        } while (i < GRAFFITI_PORTS);
    }
}
#pragma opt_propagation reset

#define PORT_READY                                                             \
    GRAFFITI_PORT_FIELD(int, reader, ready,                                    \
                        graffiti_port_index(reader->drive) *                   \
                            sizeof(GraffitiPort))
#define LOAD(file)                                                             \
    buLoadFile(reader->drive, file, save_work.image, entry->info.blocks);      \
    reader->size = entry->info.blocks * VMU_BLOCK

#pragma opt_common_subs off
void update_graffiti_reader(GraffitiReader *reader)
{
    GraffitiEntry *entry;
    unsigned char *image;
    switch (reader->state) {
    case GRAFFITI_READER_INIT:
        poll_graffiti_ports(reader, CHECK_DRIVES);
        reader->state = GRAFFITI_READER_POLL;
        break;
    case GRAFFITI_READER_POLL:
        poll_graffiti_ports(reader, CHECK_DRIVES);
        break;
    case GRAFFITI_READER_SCAN:
#ifdef NONMATCHING
    {
        int slot = graffiti_port_index(reader->drive);
        poll_graffiti_ports(reader, CHECK_DRIVES);
        if (slot < 0 || !buIsReady(reader->drive)) {
            finish_reader_request(reader, 1);
            break;
        }
        if (reader->ports[slot].ready == 1 && !buStat(reader->drive)) {
            scan_graffiti_port(reader, slot);
            finish_reader_request(reader, 0);
        }
    }
#else
        if (PORT_READY == 1 && !buStat(reader->drive)) {
            scan_graffiti_port(reader, graffiti_port_index(reader->drive));
            reader->drive = -1;
            reader->done = 1;
            reader->state = GRAFFITI_READER_POLL;
        } else {
            poll_graffiti_ports(reader, CHECK_DRIVES);
        }
#endif
    break;
    case GRAFFITI_READER_LOAD:
#ifdef NONMATCHING
    {
        int slot = graffiti_port_index(reader->drive);
        poll_graffiti_ports(reader, CHECK_DRIVES);
        if (slot < 0 || !buIsReady(reader->drive)) {
            finish_reader_request(reader, 1);
            break;
        }
        if (reader->ports[slot].ready == 1 && !buStat(reader->drive)) {
            const char *filename = 0;
            entry = get_graffiti_entry(reader->drive, reader->file_type,
                                       reader->index);
            switch (reader->file_type) {
            case GRAFFITI_FILE_SMALL:
            case GRAFFITI_FILE_LARGE:
            case GRAFFITI_FILE_XLARGE:
            case GRAFFITI_FILE_DREAMKEY:
                if (entry) {
                    filename = entry->filename;
                }
                break;
            case GRAFFITI_CUSTOM_SMALL:
                if (entry && reader->ports[slot].custom_flags[0] == 1) {
                    filename = backup_filenames;
                }
                break;
            case GRAFFITI_CUSTOM_LARGE:
                if (entry && reader->ports[slot].custom_flags[1] == 1) {
                    filename = backup_filenames + VMU_NAME_BYTES;
                }
                break;
            case GRAFFITI_CUSTOM_XLARGE:
                if (entry && reader->ports[slot].custom_flags[2] == 1) {
                    filename = backup_filenames + 2 * VMU_NAME_BYTES;
                }
                break;
            }
            if (!entry || !filename || !reader->output ||
                entry->info.blocks < 2 ||
                (unsigned)entry->info.blocks >
                    sizeof(save_work.image) / VMU_BLOCK ||
                buLoadFile(reader->drive, filename, save_work.image,
                           (unsigned)entry->info.blocks) != 0) {
                finish_reader_request(reader, 1);
                break;
            }
            reader->size = (int)((unsigned)entry->info.blocks * VMU_BLOCK);
            reader->state = GRAFFITI_READER_COPY;
        }
    }
#else
        if (PORT_READY == 1 && !buStat(reader->drive)) {
            entry = get_graffiti_entry(reader->drive, reader->file_type,
                                       reader->index);
            switch (reader->file_type) {
            case GRAFFITI_FILE_SMALL:
            case GRAFFITI_FILE_LARGE:
            case GRAFFITI_FILE_XLARGE:
            case GRAFFITI_FILE_DREAMKEY:
                if (entry) {
                    LOAD(entry->filename);
                }
                break;
            case GRAFFITI_CUSTOM_SMALL:
                LOAD(backup_filenames);
                break;
            case GRAFFITI_CUSTOM_LARGE:
                LOAD(backup_filenames + VMU_NAME_BYTES);
                break;
            case GRAFFITI_CUSTOM_XLARGE:
                LOAD(backup_filenames + 2 * VMU_NAME_BYTES);
                break;
            }
            /* the original trusts the entry to exist. a list type without
             * one starts no load, and COPY copies by the last load's size */
            reader->state = GRAFFITI_READER_COPY;
        } else {
            poll_graffiti_ports(reader, CHECK_DRIVES);
        }
#endif
    break;
    case GRAFFITI_READER_COPY:
#ifdef NONMATCHING
        if (!buIsReady(reader->drive)) {
            finish_reader_request(reader, 1);
            break;
        }
        if (!buStat(reader->drive)) {
            unsigned copy_len;
            if (card_get_last_error(reader->drive) != 0 || !reader->output ||
                reader->size <= VMU_HEADER + ICON_BYTES ||
                (unsigned)reader->size > sizeof(save_work.image)) {
                finish_reader_request(reader, 1);
                break;
            }
            copy_len = (unsigned)reader->size - VMU_HEADER - ICON_BYTES;
            njMemCopy(reader->output, save_work.image + VMU_HEADER + ICON_BYTES,
                      (int)copy_len);
            reader_payload_size = copy_len;
            image = save_work.image;
            reader->visual_type = (unsigned)image[VISUAL_TYPE_AT] & 0xff;
            reader->icon_count = (unsigned)image[ICON_COUNT_AT] & 0xff;
            finish_reader_request(reader, 0);
        }
#else
        if (!buStat(reader->drive)) {
            njMemCopy(reader->output, save_work.image + VMU_HEADER + ICON_BYTES,
                      reader->size + (-VMU_HEADER - ICON_BYTES));
            image = save_work.image;
            reader->visual_type = (unsigned)image[VISUAL_TYPE_AT] & 0xff;
            reader->icon_count = (unsigned)image[ICON_COUNT_AT] & 0xff;
            reader->drive = -1;
            reader->file_type = -1;
            reader->index = -1;
            reader->output = 0;
            reader->done = 1;
            reader->state = GRAFFITI_READER_POLL;
        }
#endif
        break;
    case GRAFFITI_READER_STOP:
        delete_task(&reader->task);
        break;
    }
    reader->ticks++;
}

void draw_graffiti_reader(Task *task)
{
}

void destroy_graffiti_reader(Task *task)
{
    stop_cards();
    graffiti_reader = 0;
}

#define STATUS(field) GRAFFITI_PORT_FIELD(int, reader, field, offset)

void check_graffiti_port(GraffitiReader *reader, int slot)
{
    int ready = buIsReady(backup_ports[slot]);
    unsigned offset = slot * sizeof(GraffitiPort);
    STATUS(ready) = ready;
    if (STATUS(previous) != (ready = STATUS(ready))) {
        if (!ready) {
            char *base = (char *)reader + offset;
            reset_graffiti_list(&LIST(small));
            reset_graffiti_list(&LIST(large));
            reset_graffiti_list(&LIST(xlarge));
#ifdef NONMATCHING
            reset_graffiti_list(&reader->ports[slot].dreamkey);
            reader->ports[slot].network = -1;
#endif
            SET_FLAGS(-1);
        }
    }
    STATUS(previous) = STATUS(ready);
}
#pragma opt_common_subs reset

#pragma opt_strength_reduction off
#pragma opt_propagation off
void poll_graffiti_ports(GraffitiReader *reader, int mode)
{
    int i, offset;
    i = 0;
    if (i < GRAFFITI_PORTS) {
        offset = i;
        do {
            if (GRAFFITI_DRIVE(offset) != -1) {
                switch (mode) {
                case CHECK_DRIVES:
                    check_graffiti_port(reader, i);
                    break;
                case SCAN_DRIVES:
                    scan_graffiti_port(reader, i);
                    break;
                }
            }
            offset += sizeof(int);
            i++;
        } while (i < GRAFFITI_PORTS);
    }
}
#pragma opt_propagation reset
#pragma opt_strength_reduction reset

#define PORT_AT(offset)                                                        \
    ((GraffitiPort *)((char *)reader + (offset) +                              \
                      MEMBER_OFFSET(GraffitiReader, ports)))

#pragma opt_loop_invariants off
#pragma opt_common_subs off
void scan_graffiti_port(GraffitiReader *reader, int slot)
{
    char name[16];
    GraffitiPort *port;
    int result;
    unsigned offset = slot * sizeof(GraffitiPort);
    int drive_offset = slot << 2;

    STATUS(small.count) = 0;
    STATUS(large.count) = 0;
    STATUS(xlarge.count) = 0;
    STATUS(xlarge.count) = 0; /* the original stores this count twice */
    STATUS(dreamkey.count) = 0;
#ifdef NONMATCHING
    reader->ports[slot].network = 0;
#endif
    SET_FLAGS(0);
    result = buFindFirstFile(GRAFFITI_DRIVE(drive_offset), name);
    if (result == 0) {
        classify_graffiti_file(reader, PORT_AT(offset), name, slot);
    } else if (result == VMU_FILE_NOT_FOUND) {
        return;
    }
    if (buFindNextFile(GRAFFITI_DRIVE(drive_offset), name) == 0) {
        port = PORT_AT(offset);
        do {
            classify_graffiti_file(reader, port, name, slot);
        } while (buFindNextFile(GRAFFITI_DRIVE(drive_offset), name) == 0);
    }
}
#pragma opt_loop_invariants reset
#pragma opt_common_subs reset

void set_graffiti_entry(GraffitiEntry *entry, char *name, int type, int slot)
{
    entry->type = type;
    __strcpy(entry->filename, name);
#ifdef NONMATCHING
    card_get_file_info(backup_ports[slot], name, &entry->info);
#else
    buGetFileInfo(backup_ports[slot], name, &entry->info);
#endif
}

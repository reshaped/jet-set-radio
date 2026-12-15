#ifndef JGR_GRAFFITI_READER_H
#define JGR_GRAFFITI_READER_H

#include "task/scene.h"
#include "save/card.h"
#include "task/task.h"

/* VMU_NAME_BYTES and VMU_PREFIX_BYTES are the bytes a file name and a name
 * prefix take in backup_filenames, terminators included */
enum {
    GRAFFITI_PORTS = 8,
    GRAFFITI_LIST_CAPACITY = 32,
    GRAFFITI_SIZES = 3,
    VMU_NAME_BYTES = 13,
    VMU_PREFIX_BYTES = 11
};

/* a file's type. GRAFFITI_FILE_SMALL, LARGE and XLARGE are a size's saved
 * designs, and GRAFFITI_FILE_DREAMKEY is a DreamKey file. a port keeps a
 * list of each of the four. a custom type is its size's one custom design.
 * the rest are arguments only: TOTAL and NETWORK to count_graffiti_entries,
 * SYSTEM and VM to select_graffiti_entry */
enum {
    GRAFFITI_FILE_SMALL = 1,
    GRAFFITI_FILE_LARGE = 2,
    GRAFFITI_FILE_XLARGE = 3,
    GRAFFITI_CUSTOM_SMALL = 4,
    GRAFFITI_CUSTOM_LARGE = 5,
    GRAFFITI_CUSTOM_XLARGE = 6,
    GRAFFITI_FILE_TOTAL = 7,
    GRAFFITI_FILE_SYSTEM = 8,
    GRAFFITI_FILE_VM = 9,
    GRAFFITI_FILE_DREAMKEY = 13,
    GRAFFITI_FILE_NETWORK = 14
};

/* the reader's states. the reader's drive is GraffitiReader.drive */
enum {
    /* the reader checks every port, then goes to POLL */
    GRAFFITI_READER_INIT,
    /* the reader checks every port each update, and waits for a request */
    GRAFFITI_READER_POLL,
    /* the reader waits for the load's read to finish, copies the payload to
     * output, then goes to POLL */
    GRAFFITI_READER_COPY,
    /* the reader checks every port each update until its drive is ready and
     * idle. it then scans the drive's port and goes to POLL */
    GRAFFITI_READER_SCAN,
    /* the reader waits as in SCAN, then starts reading the file and goes to
     * COPY */
    GRAFFITI_READER_LOAD,
    /* the reader deletes its task */
    GRAFFITI_READER_STOP
};

typedef struct {
    int type;
    char filename[16];
    FileInfo info;
} GraffitiEntry;

typedef struct {
    int count;
    GraffitiEntry entries[GRAFFITI_LIST_CAPACITY];
} GraffitiFileList;

/* one drive's directory, as its port's last scan found it */
typedef struct {
    /* ready is buIsReady's answer at the port's last check. previous is its
     * copy, which the next check compares against */
    int ready, previous;
    /* each count is -1 before the port's first scan, and again once its drive
     * stops being ready. a scan counts each list from 0. the original leaves
     * dreamkey's count out of both resets to -1. the GCC port resets it with
     * the rest */
    GraffitiFileList small, large, xlarge, dreamkey;
    /* each flag is -1 while the counts are -1. otherwise it is 1 if the last
     * scan found its file, and 0 if it didn't */
    signed char custom_flags[GRAFFITI_SIZES];
    GraffitiEntry custom[GRAFFITI_SIZES];
    /* the spare flags are written with the custom flags. nothing reads
     * either spare array */
    signed char spare_flags[GRAFFITI_SIZES];
    GraffitiEntry spare_entries[GRAFFITI_SIZES];
    /* system, vm and network are flags as custom_flags are. the original never
     * sets network to -1 or 0. it sets network to 1 when a scan finds the
     * network file */
    signed char system, vm, network;
} GraffitiPort;

typedef struct {
    Task task;
    unsigned state;
    int ticks; /* updates since init */
    GraffitiPort ports[GRAFFITI_PORTS];
    /* drive is the request's drive, or -1 between requests. done turns 0
     * when a request starts and 1 when it ends. a load copies the payload of
     * the file that file_type and index name to output. once the load ends,
     * file_type and index are -1, and output is 0. select_graffiti_entry
     * sets file_type too */
    int drive, done, file_type, index;
    /* size is the bytes of the last file loaded. visual_type and icon_count
     * are the low bytes of that file header's visual_type and icon_num */
    int size, visual_type, icon_count;
    void *output;
} GraffitiReader;

#define READER ((GraffitiReader *)graffiti_reader)

/* the drive each port serves, or -1 for a port the reader skips */
extern int backup_ports[GRAFFITI_PORTS];
/* the names the reader matches, end to end: file names, then prefixes. the
 * three custom designs' names come first, small to xlarge */
extern char backup_filenames[];

/* GRAFFITI_PORT_FIELD is a field of the port that lies offset bytes into
 * ports. GRAFFITI_DRIVE is the entry offset bytes into backup_ports. the
 * original adds offset to an address in element 0, and the GCC port indexes
 * the array */
#ifdef __MWERKS__
#define GRAFFITI_PORT_FIELD(type, reader, field, offset)                       \
    (*(type *)((char *)&(reader)->ports[0].field + (offset)))
#define GRAFFITI_DRIVE(offset) (*(int *)((char *)backup_ports + (offset)))
#else
#define GRAFFITI_PORT_FIELD(type, reader, field, offset)                       \
    ((reader)->ports[(offset) / sizeof(GraffitiPort)].field)
#define GRAFFITI_DRIVE(offset) backup_ports[(offset) / sizeof(int)]
#endif

/* create the reader under parent, with ID TASK_GRAFFITI_READER, and point
 * graffiti_reader at it. it keeps updating while the task queue is disabled,
 * paused or busy. its init calls start_cards. its destructor calls
 * stop_cards and clears graffiti_reader */
Task *create_graffiti_reader(Task *parent);
/* each sets the list's count to -1 */
void init_graffiti_list(GraffitiFileList *list);
void reset_graffiti_list(GraffitiFileList *list);
#ifdef NONMATCHING
/* graffiti_port_index returns the index of the port that serves drive. if
 * no port does, the GCC port's returns -1 */
/* @bug if no port serves drive, the original's returns no value */
int graffiti_port_index(int drive);
/* graffiti_reader_failed is nonzero if the last request failed.
 * graffiti_reader_payload_size is the bytes the last load copied to its
 * buffer, or 0 once a request fails */
int graffiti_reader_failed(void);
unsigned graffiti_reader_payload_size(void);
#endif
/* record the file called name in port, by what its name matches. a system, VM,
 * network or custom file sets its flag to 1. a custom file also fills its
 * entry. a name with a list's prefix adds an entry to that list. any other name
 * is ignored. the Japanese release's JETRADIO_SYS is ignored too, though it has
 * the small prefix. slot is port's index in ports. reader goes unread */
/* @bug in the original, a list that holds GRAFFITI_LIST_CAPACITY files still
 * takes the next one, written past its entries. the GCC port drops it */
void classify_graffiti_file(GraffitiReader *reader, GraffitiPort *port,
                            char *name, int slot);
/* fill entry with type and a copy of name. its info is the FileInfo of the
 * file called name on drive backup_ports[slot] */
void set_graffiti_entry(GraffitiEntry *entry, char *name, int type, int slot);
/* a list type's count, a custom type's flag, or the network flag for
 * GRAFFITI_FILE_NETWORK. GRAFFITI_FILE_TOTAL adds the three size lists'
 * counts as they stand, which is -3 for a port never scanned. any other type
 * gives -1. the original requires a live reader and a drive that
 * backup_ports holds */
int count_graffiti_entries(int drive, int type);
/* ask the reader to load a file's payload into buffer. a list type loads its
 * entry at index, and a custom type its size's file, whatever index is.
 * read_graffiti_entry returns 1 once the reader holds the request, and 0 if
 * drive isn't ready. the GCC port also returns 0 without a reader or buffer,
 * or for a drive no port serves. it returns 0 too unless the reader is in
 * GRAFFITI_READER_POLL. the load owns buffer and save_work.image until the
 * reader's done turns 1. the whole file passes through save_work.image. the
 * payload is what follows the file's first VMU_HEADER + ICON_BYTES bytes.
 * buffer needs info.blocks * VMU_BLOCK - VMU_HEADER - ICON_BYTES bytes. the
 * original requires the file to be on the card, to be 2 blocks or more and to
 * fit save_work.image. the GCC port fails a load that breaks any of those, and
 * one whose drive leaves or whose read fails */
int read_graffiti_entry(int drive, int type, int index, void *buffer);
/* store type as the reader's file_type and return the blocks of the file it
 * names. a list or custom type returns -1 for no entry, or for an entry of 0
 * blocks. GRAFFITI_FILE_SYSTEM and GRAFFITI_FILE_VM return SYSTEM_BLOCKS or
 * PROGRAM_BLOCKS. any other type returns -1 in the GCC port */
/* @bug GRAFFITI_FILE_SYSTEM and GRAFFITI_FILE_VM test the port's system or vm
 * flag by writing 1 to it, so they never return -1. any other type has no
 * defined return in the original */
int select_graffiti_entry(int drive, int type, int index);
/* a list type's entry at index, or 0 if the list's count is index or less. a
 * custom type gives its size's entry, whatever index and the file's flag are.
 * any other type gives 0. the original requires an index of 0 or more. it also
 * requires drive and backup_ports[drive] to be from 0 to GRAFFITI_PORTS - 1 */
GraffitiEntry *get_graffiti_entry(int drive, int type, int index);

#endif

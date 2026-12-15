/* MPS, Sofdec's MPEG system stream parser: its handles and the headers it
 * reads */
#ifndef SOFDEC_MPS_H
#define SOFDEC_MPS_H

typedef void (*MpsErrorCallback)(void *object, long code);

typedef struct MpsErrorRecord {
    MpsErrorCallback callback;
    void *object;
    long code;
} MpsErrorRecord;

typedef struct MpsPackHeader {
    long is_mpeg1;
    long clock_reference;
    long mux_rate;
} MpsPackHeader;

typedef struct MpsSystemHeader {
    long header_length;
    long rate_bound;
    long audio_bound;
    long video_bound;
    long fixed_rate;
    long constrained;
    long audio_lock;
    long video_lock;
} MpsSystemHeader;

typedef struct MpsPacketHeader {
    long stream_id;
    long stream_class;
    long stream_number;
    long packet_length;
    long buffer_size;
    long presentation_time;
    long decoding_time;
    long payload_length;
} MpsPacketHeader;

enum { MPS_SYSTEM_HEADER_KINDS = 3 };

enum { MPS_HANDLE_FREE = 1, MPS_HANDLE_USED = 2 };

enum { MPS_MAX_HANDLES = 4 };

typedef struct MpsHandle {
    long state;
    MpsErrorRecord error;
    MpsPackHeader pack;
    MpsSystemHeader system;
    MpsSystemHeader systems[MPS_SYSTEM_HEADER_KINDS];
    MpsPacketHeader packet;
} MpsHandle;

typedef struct MpsLibraryWork {
    char version[32];
    char copyright[32];
    MpsErrorRecord error;
    long handle_count;
    MpsHandle handles[MPS_MAX_HANDLES];
} MpsLibraryWork;

long MPSLIB_SetErr(MpsHandle *handle, long error);
long MPSLIB_CheckHn(MpsHandle *handle);
long MPSDEL_CheckDelim(const unsigned char *bytes);

#endif

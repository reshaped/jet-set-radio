#ifndef JGR_SYSTEM_VERTEX_BUFFER_H
#define JGR_SYSTEM_VERTEX_BUFFER_H

/* Main and the selector pass this address and slot count to njInit3D. */
#define NINJA_VERTEX_ADDRESS 0x8ce00000U
#define NINJA_VERTEX_BUFFER ((void *)NINJA_VERTEX_ADDRESS)
enum { NINJA_VERTEX_CAPACITY = 0xd55, NINJA_SLOT_BYTES = 64 };

/* The ADX work areas follow vertex scratch. */
#define STREAM_WORK_ADDRESS 0x8ce50000U

#endif

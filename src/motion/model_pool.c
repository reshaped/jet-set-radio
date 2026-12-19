#include "motion/model_pool.h"
#ifdef NONMATCHING
#include <stdint.h>
#endif

void free_model(Model *model)
{
    if (model) {
        release_model_buffer(model);
    }
}

/* common subexpression elimination is off for vertex_bytes alone. the one
 * expression the original's loop repeats is *p */
#pragma opt_common_subs off
int vertex_bytes(int *vertices)
{
#ifdef NONMATCHING
    unsigned words = 0;
    while (words < MODEL_BUFFER_SIZE / sizeof(int)) {
        unsigned header = vertices[words++];
        /* Compiled meshes use the high half of the vertex terminator
         * for the linked draw program. The polygon end is still 16 bits. */
        if ((header & 0xffffU) == CHUNK_END) {
            return words * sizeof(int);
        }
        words += header >> VERTEX_LENGTH_SHIFT;
    }
    return 0;
#else
    int *p = vertices;
    while (*p != CHUNK_END) {
        p += (*p >> VERTEX_LENGTH_SHIFT) + 1;
    }
    return (p - vertices + 1) * sizeof(int);
#endif
}

#pragma opt_common_subs on
/* @bug a nonzero chunk with CHUNK_TEXTURE's bit in its first word counts as
 * two words, as a texture chunk does, and any other as two words and its
 * length. the volume chunks' types have that bit too, so a list that holds
 * one is sized wrong */
int polygon_bytes(short *polygons)
{
#ifdef NONMATCHING
    unsigned words = 0;
    while (words < MODEL_BUFFER_SIZE / sizeof(short)) {
        unsigned short header = polygons[words++];
        if (header == CHUNK_END) {
            return words * sizeof(short);
        }
        if (!header) {
            continue;
        }
        if (words >= MODEL_BUFFER_SIZE / sizeof(short)) {
            return 0;
        }
        if (!(header & CHUNK_TEXTURE)) {
            words += (unsigned short)polygons[words];
        }
        ++words;
    }
    return 0;
#else
    short *p = polygons;
    while (*p != CHUNK_END) {
        if (!*p) {
            ++p;
        } else if (*p & CHUNK_TEXTURE) {
            p += 2;
        } else {
            p += p[1] + 2;
        }
    }
    return (p - polygons + 1) * sizeof(short);
#endif
}

char *reserve_model_buffer(void)
{
    ModelBuffer *buffer = MODEL_BUFFERS;
    unsigned stride = MODEL_BUFFER_SIZE;
    unsigned i = 0;
    do {
        if (!buffer->used) {
            buffer->used = 1;
            return buffer->storage;
        }
        ++i;
        buffer = (ModelBuffer *)((char *)buffer + stride);
    } while (i < MODEL_BUFFER_COUNT);
#ifdef NONMATCHING
    return 0;
#else
    for (;;) {
    }
#endif
}

void release_model_buffer(void *buffer)
{
#ifdef NONMATCHING
    uintptr_t offset = (uintptr_t)buffer - (uintptr_t)MODEL_BUFFERS;
    if (offset < MODEL_BUFFER_COUNT * MODEL_BUFFER_SIZE &&
        offset % MODEL_BUFFER_SIZE == MODEL_ALIGNMENT) {
        MODEL_BUFFERS[offset / MODEL_BUFFER_SIZE].used = 0;
    }
#else
    ((unsigned *)buffer)[-(int)(MODEL_ALIGNMENT / sizeof(unsigned))] = 0;
#endif
}

/* copy propagation is off for advance_model_buffer, the file's last function.
 * its one copy is current, of *cursor */
#pragma opt_propagation off
void advance_model_buffer(char **cursor, unsigned bytes)
{
    char *current = *cursor;
#ifdef NONMATCHING
    unsigned offset =
        ((uintptr_t)current - (uintptr_t)MODEL_BUFFERS) % MODEL_BUFFER_SIZE;
    if (!current || !bytes || bytes >= MODEL_BUFFER_SIZE) {
        *cursor = 0;
        return;
    }
    bytes = (bytes + MODEL_ALIGNMENT) & -MODEL_ALIGNMENT;
    if (bytes >= MODEL_BUFFER_SIZE - offset) {
        *cursor = 0;
        return;
    }
#else
    unsigned offset = (unsigned long)current & (MODEL_BUFFER_SIZE - 1);
    bytes = (bytes + MODEL_ALIGNMENT) & -MODEL_ALIGNMENT;
    if (offset + bytes >= MODEL_BUFFER_SIZE) {
        for (;;) {
        }
    }
#endif
    *cursor = current + bytes;
}

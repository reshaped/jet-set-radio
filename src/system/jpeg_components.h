#ifndef JGR_JPEG_COMPONENTS_H
#define JGR_JPEG_COMPONENTS_H

#include "system/jpeg.h"

/* JPEG_COMPONENT(sampling, first, transform) runs transform(i) on each block
 * i that sampling selects of the four from first. JPEG_420 selects all four,
 * JPEG_422 the top row, JPEG_440 the left column and JPEG_444 the first */
#ifdef NONMATCHING
#define JPEG_COMPONENT(sampling, first, transform)                             \
    {                                                                          \
        int jpeg_comp_first = (first);                                         \
        switch (sampling) {                                                    \
        case JPEG_420: {                                                       \
            int jpeg_comp_i;                                                   \
            for (jpeg_comp_i = jpeg_comp_first;                                \
                 jpeg_comp_i <= jpeg_comp_first + 3; ++jpeg_comp_i) {          \
                transform(jpeg_comp_i);                                        \
            }                                                                  \
            break;                                                             \
        }                                                                      \
        case JPEG_422:                                                         \
            transform(jpeg_comp_first);                                        \
            transform(jpeg_comp_first + 1);                                    \
            break;                                                             \
        case JPEG_440:                                                         \
            transform(jpeg_comp_first);                                        \
            transform(jpeg_comp_first + 2);                                    \
            break;                                                             \
        case JPEG_444:                                                         \
            transform(jpeg_comp_first);                                        \
            break;                                                             \
        }                                                                      \
    }
#else
#define JPEG_COMPONENT(sampling, first, transform)                             \
    switch (sampling) {                                                        \
    case JPEG_420: {                                                           \
        int i;                                                                 \
        for (i = (first); i <= (first) + 3; ++i) {                             \
            volatile int index = i;                                            \
            transform(index);                                                  \
        }                                                                      \
        break;                                                                 \
    }                                                                          \
    case JPEG_422:                                                             \
        transform(first);                                                      \
        transform((first) + 1);                                                \
        break;                                                                 \
    case JPEG_440:                                                             \
        transform(first);                                                      \
        transform((first) + 2);                                                \
        break;                                                                 \
    case JPEG_444:                                                             \
        transform(first);                                                      \
        break;                                                                 \
    }
#endif

#endif

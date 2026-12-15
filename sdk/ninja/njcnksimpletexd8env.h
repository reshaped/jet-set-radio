#ifndef NJCNKSIMPLETEXD8ENV_H
#define NJCNKSIMPLETEXD8ENV_H

/* EMIT_ENV for a D8 strip. diffuse and specular carry the vertex's packed ARGB
 * colors. they go out as they came, with no ambient added */
#define EMIT_D8_ENV(vertex, command)                                           \
    pos = &(vertex)->x;                                                        \
    x = *pos++;                                                                \
    y = *pos++;                                                                \
    ooz = *pos++;                                                              \
    diffuse = *pos++;                                                          \
    specular = *pos++;                                                         \
    u = *pos++ * 0.5F + offset_u;                                              \
    v = *pos * 0.5F + offset_v;                                                \
    sq += 8;                                                                   \
    *(Float *)--sq = specular;                                                 \
    *(Float *)--sq = diffuse;                                                  \
    *(Float *)--sq = v;                                                        \
    *(Float *)--sq = u;                                                        \
    *(Float *)--sq = ooz;                                                      \
    *(Float *)--sq = y;                                                        \
    *(Float *)--sq = x;                                                        \
    *--sq = (command);                                                         \
    prefetch(sq);                                                              \
    sq += 8

#endif

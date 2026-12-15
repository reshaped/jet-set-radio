/* the body of one of chunkstrips.h's draws, which the including source names
 * with DRAW_STRIP. TEXTURED makes it a texture draw, LIT a lit draw and
 * NEAR_CLIP a clipped draw */
#ifdef TEXTURED
#define READ_UV(u, v)                                                          \
    (u) = *list++ * scale;                                                     \
    (v) = *list++ * scale
#define WRITE_UV(u, v)                                                         \
    *(Float *)--sq = (v);                                                      \
    *(Float *)--sq = (u)
#else
#define READ_UV(u, v)
#define WRITE_UV(u, v) sq -= 2
#endif

#ifdef LIT
#define WRITE_COLOR(p)                                                         \
    color = chunk_colors[(p)->lit];                                            \
    sq += 7;                                                                   \
    *--sq = color
#else
#define WRITE_COLOR(p)                                                         \
    sq += 7;                                                                   \
    *--sq = chunk_colors[1]
#endif

#ifdef DREAMCAST
/* the port copies sx, sy and ooz as Uint32s, which MOV.L loads at a
 * displacement from p. FMOV.S has no displacement form */
#define WRITE_VERTEX(p, u, v, command)                                         \
    WRITE_COLOR(p);                                                            \
    WRITE_UV(u, v);                                                            \
    *--sq = SHZ_CONVERT(Uint32, (p)->ooz);                                     \
    *--sq = SHZ_CONVERT(Uint32, (p)->sy);                                      \
    *--sq = SHZ_CONVERT(Uint32, (p)->sx);                                      \
    *--sq = (command);                                                         \
    prefetch(sq);                                                              \
    sq += 8
#else
#define WRITE_VERTEX(p, u, v, command)                                         \
    pos = &(p)->sx;                                                            \
    x = *pos++;                                                                \
    y = *pos++;                                                                \
    z = *pos;                                                                  \
    WRITE_COLOR(p);                                                            \
    WRITE_UV(u, v);                                                            \
    *(Float *)--sq = z;                                                        \
    *(Float *)--sq = y;                                                        \
    *(Float *)--sq = x;                                                        \
    *--sq = (command);                                                         \
    prefetch(sq);                                                              \
    sq += 8
#endif

Uint32 *DRAW_STRIP(Sint16 *list, ChunkVertex *vertices, Int count, Uint32 *sq
#ifdef TEXTURED
                   ,
                   Float scale
#endif
)
{
    register ChunkVertex *a, *b, *c;
#ifdef DREAMCAST
    register Float winding;
#else
    register Float *pos;
    register Float x, y, z, winding;
#endif
    register Int n, emitted;
#ifdef LIT
    register Uint32 color;
    register Int sum;
#endif
#ifdef TEXTURED
    register Float u0, v0, u1, v1, u2, v2;
#endif

    do {
        n = *list++;
        a = &vertices[*list++];
        prefetch(a);
        winding = 1.0F;
        if (n < 0) {
            n = -n;
            winding = -1.0F;
        }
        n -= 2;
        emitted = 0;
        READ_UV(u0, v0);
        b = &vertices[*list++];
        prefetch(b);
        READ_UV(u1, v1);
        do {
            c = &vertices[*list++];
            prefetch(c);
            READ_UV(u2, v2);
            if (
#ifdef NEAR_CLIP
                a->z > 1.0F && b->z > 1.0F && c->z > 1.0F &&
#endif
                ((a->sy - b->sy) * (c->sx - b->sx) -
                 (a->sx - b->sx) * (c->sy - b->sy)) *
                        winding <
                    0.0F) {
#ifdef LIT
                sum = a->lit + b->lit + c->lit;
                if (sum == 0 || sum == 3)
#endif
                {
                    if (!emitted) {
                        WRITE_VERTEX(a, u0, v0, KM_VERTEXPARAM_NORMAL);
                        emitted++;
                    }
                    WRITE_VERTEX(b, u1, v1, KM_VERTEXPARAM_NORMAL);
                    emitted++;
                }
#ifdef LIT
                else {
                    /* a triangle with lit and dark vertices ends the strip
                     * so far. split_triangle draws its two parts as strips of
                     * their own */
                    if (emitted) {
                        WRITE_VERTEX(b, u1, v1, KM_VERTEXPARAM_ENDOFSTRIP);
                        emitted = 0;
                    }
                    sq = split_triangle(a, b, c, sq
#ifdef TEXTURED
                                        ,
                                        u0, v0, u1, v1, u2, v2
#endif
                    );
                }
#endif
            } else if (emitted) {
                WRITE_VERTEX(b, u1, v1, KM_VERTEXPARAM_ENDOFSTRIP);
                emitted = 0;
            }
            prefetch(list + 3);
            winding = -winding;
            a = b;
            b = c;
#ifdef TEXTURED
            u0 = u1;
            v0 = v1;
            u1 = u2;
            v1 = v2;
#endif
        } while (--n);
        if (emitted) {
            WRITE_VERTEX(c, u2, v2, KM_VERTEXPARAM_ENDOFSTRIP);
        }
    } while (--count);
    return sq;
}

#undef WRITE_VERTEX
#undef WRITE_COLOR
#undef WRITE_UV
#undef READ_UV

/* the body of split_triangle, which a lit draw calls for a triangle with both
 * lit and dark vertices. it cuts the triangle where intensity crosses 0 on two
 * of its edges. it draws the two parts as two strips, each in its own color of
 * chunk_colors. it returns the address after the last vertex written.
 * TEXTURED gives each vertex a u and a v */
#ifdef TEXTURED
#define POINT_WORDS 6
#define COPY_UV()                                                              \
    *(Float *)--sq = *src++;                                                   \
    *(Float *)--sq = *src++
#else
#define POINT_WORDS 4
#define COPY_UV() sq -= 2
#endif

#ifdef DREAMCAST
#define SEND_POINT(p, command)                                                 \
    do {                                                                       \
        const shz_alias_uint32_t *words =                                      \
            (const shz_alias_uint32_t *)(p).data;                              \
        sq[6] = words[0];                                                      \
        if (POINT_WORDS == 6) {                                                \
            sq[5] = words[1];                                                  \
            sq[4] = words[2];                                                  \
        }                                                                      \
        sq[3] = words[POINT_WORDS - 3];                                        \
        sq[2] = words[POINT_WORDS - 2];                                        \
        sq[1] = words[POINT_WORDS - 1];                                        \
        sq[0] = (command);                                                     \
        prefetch(sq);                                                          \
        sq += 8;                                                               \
    } while (0)
#else
#define SEND_POINT(p, command)                                                 \
    src = (Float *)&(p);                                                       \
    sq += 7;                                                                   \
    *(Float *)--sq = *src++;                                                   \
    COPY_UV();                                                                 \
    *(Float *)--sq = *src++;                                                   \
    *(Float *)--sq = *src++;                                                   \
    *(Float *)--sq = *src;                                                     \
    *--sq = (command);                                                         \
    prefetch(sq);                                                              \
    sq += 8
#endif

static Uint32 *split_triangle(ChunkVertex *a, ChunkVertex *b, ChunkVertex *c,
                              Uint32 *sq
#ifdef TEXTURED
                              ,
                              Float u0, Float v0, Float u1, Float v1, Float u2,
                              Float v2
#endif
)
{
    typedef struct {
        ChunkVertex *vertex;
#ifdef TEXTURED
        Float u, v;
#endif
    } Point;
    /* a point of either part: the Kamui vertex words SEND_POINT sends for it,
     * last first. they are the color, then v and u if textured, then 1 / z, y
     * and x */
    typedef struct {
        Float data[POINT_WORDS];
    } SplitPoint;
    Point p[3];
    SplitPoint light[4], dark[4];
    register Point *cur, *prev;
    register Int n;
    register Int after, before;
    register Int nlight, ndark;
    register Float *to, *to_dark, *src;
    register Float t, x, y, ooz;
#ifdef TEXTURED
    register Float u, v;
#endif

    p[0].vertex = a;
#ifdef TEXTURED
    p[0].u = u0;
    p[0].v = v0;
#endif
    p[1].vertex = b;
#ifdef TEXTURED
    p[1].u = u1;
    p[1].v = v1;
#endif
    p[2].vertex = c;
#ifdef TEXTURED
    p[2].u = u2;
    p[2].v = v2;
#endif
    nlight = 0;
    ndark = 0;
    prev = &p[2];
    cur = &p[0];
    before = prev->vertex->lit;
    n = 3;
    do {
        after = cur->vertex->lit;
        if (before ^ after) {
            t = prev->vertex->intensity /
                (prev->vertex->intensity - cur->vertex->intensity);
            to = (Float *)&light[nlight];
            to_dark = (Float *)&dark[ndark];
            to += POINT_WORDS;
            to_dark += POINT_WORDS;
            ooz = 1.0F /
                  (t * (cur->vertex->z - prev->vertex->z) + prev->vertex->z);
#ifdef TEXTURED
            u = t * (cur->u - prev->u) + prev->u;
            v = t * (cur->v - prev->v) + prev->v;
            ndark++;
            nlight++;
#endif
            x = (t * (cur->vertex->x - prev->vertex->x) + prev->vertex->x) *
                    chunk_light.scale_x * ooz +
                chunk_light.cx;
            y = (t * (cur->vertex->y - prev->vertex->y) + prev->vertex->y) *
                    chunk_light.scale_y * ooz +
                chunk_light.cy;
            *--to = x;
            *--to = y;
            *--to = ooz;
#ifdef TEXTURED
            *--to = u;
            *--to = v;
#endif
            *--to_dark = x;
            *--to_dark = y;
            *--to_dark = ooz;
#ifdef TEXTURED
            *--to_dark = u;
            *--to_dark = v;
#endif
            if (before) {
                *(Uint32 *)--to = chunk_colors[before];
                *(Uint32 *)--to_dark = chunk_colors[after];
            } else {
                *(Uint32 *)--to = chunk_colors[after];
                *(Uint32 *)--to_dark = chunk_colors[before];
            }
#ifndef TEXTURED
            nlight++;
            ndark++;
#endif
        }
        src = &cur->vertex->sx;
        if (after) {
            to = (Float *)&light[nlight] + POINT_WORDS;
            nlight++;
        } else {
            to = (Float *)&dark[ndark] + POINT_WORDS;
            ndark++;
        }
        *--to = *src++;
        *--to = *src++;
        *--to = *src;
#ifdef TEXTURED
        *--to = cur->u;
        *--to = cur->v;
#endif
        *(Uint32 *)--to = chunk_colors[after];
        before = after;
        prev = cur;
        cur++;
    } while (--n);

    /* one part is a triangle and the other a quad, and each part's points run
     * around it. a strip takes a quad's in the order 0, 1, 3, 2 */
    SEND_POINT(light[0], KM_VERTEXPARAM_NORMAL);
    SEND_POINT(light[1], KM_VERTEXPARAM_NORMAL);
    if (nlight != 3) {
        SEND_POINT(light[3], KM_VERTEXPARAM_NORMAL);
    }
    SEND_POINT(light[2], KM_VERTEXPARAM_ENDOFSTRIP);

    SEND_POINT(dark[0], KM_VERTEXPARAM_NORMAL);
    SEND_POINT(dark[1], KM_VERTEXPARAM_NORMAL);
    if (ndark != 3) {
        SEND_POINT(dark[3], KM_VERTEXPARAM_NORMAL);
    }
    SEND_POINT(dark[2], KM_VERTEXPARAM_ENDOFSTRIP);
    return sq;
}

#undef SEND_POINT
#undef COPY_UV
#undef POINT_WORDS

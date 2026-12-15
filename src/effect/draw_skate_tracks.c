#pragma opt_common_subs off
#include "draw/rectangle.h"
#include "effect/skate_tracks.h"

#ifdef __MWERKS__
void draw_skate_tracks(SkateTracks *skates)
{
#else
void draw_skate_tracks(Task *task)
{
    SkateTracks *skates = (SkateTracks *)task;
#endif
    TrackPolygon polygon;
    unsigned colors[TRACK_VERTICES];
    unsigned i, j;
    if (sphere_visible(&skates->corners[0][0], 25, 500)) {
        njControl3D(0);
        for (i = 0; i < 2; ++i) {
            if (skates->count[i]) {
                colors[0] = 0xff000000;
                colors[1] = 0xff000000;
                colors[2] = 0xff000000;
                colors[3] = 0xff000000;
                polygon.colors = colors;
                polygon.uv = 0;
                polygon.count = 4;
                polygon.positions = skates->corners[i];
                njDrawPolygon3D(&polygon, 4, NJD_TRANSPARENT | NJD_FILL);
            }
            if (skates->count[i] > 1) {
                for (j = 0; j < skates->count[i] * 2; ++j) {
                    colors[j] = skates->alpha[i][j] << 24;
                }
                polygon.colors = colors;
                polygon.uv = 0;
                polygon.count = skates->count[i] * 2;
                polygon.positions = skates->positions[i];
                njDrawPolygon3D(&polygon, skates->count[i] * 2,
                                NJD_TRANSPARENT | NJD_FILL);
            }
        }
    }
}

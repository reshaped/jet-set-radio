#ifndef DC_RENDER_H
#define DC_RENDER_H

/* whether a modifier volume whose vertex list is vertices can cover part of
 * a 640 by 480 screen. XMTRX transforms a box around its positions. scale_x
 * and scale_y take x and y over depth to pixels from the screen's center. it
 * returns 0 only when every corner lies behind the eye, or past the same
 * screen edge. a corner at depth 0.01 or less counts as past no screen edge.
 * so does one over 32000 pixels off center on either axis. it returns 1 for a
 * null list, or for one it can't box. a list keeps its box until
 * reset_scenery_bounds, and must not change while it has one */
int scenery_modifier_visible(const int *vertices, float scale_x, float scale_y);

#endif

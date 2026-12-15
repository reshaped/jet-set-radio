/* the port's widescreen. a 16:9 display stretches the 640x480 raster 4/3
 * wider than a 4:3 display. the port squeezes x by WIDE_X to undo the
 * stretch. port.h declares the stand-ins that squeeze: port_camera for 3D,
 * and port_quad, port_polygon and port_sprite for 2D */
#ifndef DC_WIDE_H
#define DC_WIDE_H

/* 4:3 over 16:9 */
#define WIDE_X 0.75F
/* the anchors, in pixels: the screen's middle and its edges. a squeeze
 * about an anchor leaves the anchor in place. a HUD element squeezed about
 * WIDE_LEFT or WIDE_RIGHT stays as near that edge as at 4:3 */
#define WIDE_MIDDLE 320.0F
#define WIDE_LEFT 0.0F
#define WIDE_RIGHT 640.0F

/* nonzero while draw_picture, in engine/dc/pace.c, draws a 16:9 picture to
 * the screen. it is 0 at 4:3, outside draw_picture, and while the game
 * renders into a texture. while it is set, port_camera leaves Ninja's x
 * aspect at WIDE_X. so whatever clears it must set the aspect back to 1
 * first, as draw_picture does */
extern int wide_draw;
/* the anchor port_screen_x squeezes about. draw_picture sets it to
 * WIDE_MIDDLE before and after each picture. a draw that moves it must put
 * back the anchor it found */
extern float wide_anchor;

/* return x squeezed by WIDE_X about wide_anchor while wide_draw is set, or x
 * otherwise. x is a 2D screen x as the game lays it out for 4:3. a projected
 * x mustn't come here: the x aspect port_camera sets has squeezed it
 * already */
float port_screen_x(float x);

#endif

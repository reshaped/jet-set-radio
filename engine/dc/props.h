#ifndef JGR_DC_PROPS_H
#define JGR_DC_PROPS_H

struct Model;

/* The prop's matrix already includes its sway. Only its first child
 * uses that matrix. The anchor draws the siblings and root separately. */
void draw_prop_child(struct Model *model);
void draw_prop_base(struct Model *model);
int port_easy_motion_model(void *model);

#endif

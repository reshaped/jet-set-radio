#ifndef DC_SCENERY_H
#define DC_SCENERY_H

/* forget every box, as a new stage's vertex lists can take the old ones'
 * addresses. reset_stage_cells calls it as each stage starts */
void reset_scenery_bounds(void);
/* whether a mesh with these vertices can show, by a box around them that
 * XMTRX transforms. simple picks the projection of Ninja's simple draw over
 * its easy one's. a list with no box, or another screen, counts as visible */
int scenery_visible(const int *vertices, int simple);
/* run the texture and material commands of a mesh scenery_visible rejects,
 * but draw nothing. the next mesh can take its material */
void scenery_materials(short *polygons, int simple);

#endif

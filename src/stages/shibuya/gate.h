#ifndef JGR_STAGE1_GATE_H
#define JGR_STAGE1_GATE_H

#include "stages/shibuya/hit_prop.h"

extern KeyMotion *stage1_gate_second_track, *stage1_gate_first_track;

void init_stage1_gate(Stage1Swing *prop, StageObjectPlacement *placement);
void destroy_stage1_gate(Stage1Swing *prop);
/* a hit at rest plays first or second once. the gate then rests at that
 * track's first frame */
void update_stage1_gate(Stage1Swing *prop);
void draw_stage1_gate(Stage1Swing *prop);
void prepare_stage1_gate(Stage1Swing *prop);
void init_stage1_gate_command(Stage1Swing *prop, Stage1SwingCommand *cmd);
void destroy_stage1_gate_command(Stage1SwingCommand *cmd);
void draw_stage1_gate_command(Stage1SwingCommand *cmd);

#endif

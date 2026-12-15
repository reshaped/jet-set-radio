#ifndef JGR_EFFECT_IDS_H
#define JGR_EFFECT_IDS_H

/* allocate_effect_id takes the first free task ID from 669 to 1180, and with
 * all taken never returns. free_effect_id ignores an ID outside the range */
int allocate_effect_id(void);
void free_effect_id(unsigned id);
/* every ID must be free: reset_effect_ids never returns while one is taken */
void reset_effect_ids(void);

#endif

/* nothing reads stage1_indices or stage1_return_reserved */
#pragma aligndata8(stage1_indices)
int stage1_indices[16] = {0, 1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11, 12, 13, 14, 15};

/* the RETURN section places this word right after draw_stage1_cells's
 * {1, 2, 23} in the image */
#pragma section RETURN
int stage1_return_reserved = 0;

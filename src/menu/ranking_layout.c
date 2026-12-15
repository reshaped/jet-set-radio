#include "menu/records_layout.h"

/* where a records page puts each row and its text. RECORD_STORY pages use
 * the alternate_ tables, with one offset and scale for all five rows */
const RecordPoint ranking_rows[5] = {
    {86, 126}, {90, 184}, {90, 238}, {90, 296}, {90, 354}};
const RecordPoint alternate_rows[5] = {
    {90, 125}, {90, 180}, {90, 236}, {90, 295}, {90, 354}};
const RecordPoint ranking_value_offsets[5] = {
    {36, 22}, {66, 20}, {66, 20}, {66, 20}, {66, 20}};
const RecordPoint alternate_value_offset = {66, 25};
const RecordPoint ranking_units_offsets[5] = {
    {204, 27}, {200, 22}, {200, 22}, {200, 22}, {200, 22}};
const RecordPoint alternate_units_offset = {200, 27};
const RecordPoint ranking_name_offsets[5] = {
    {195, -2}, {193, -2}, {193, -2}, {193, -2}, {193, -2}};
const RecordPoint alternate_name_offset = {195, 0};
const int ranking_value_widths[5] = {168, 134, 134, 134, 134};
const TextScale ranking_text_scales[5] = {{0.75F, 0.75F, 1.0F, 1.0F},
                                          {0.7F, 0.7F, 0.8F, 0.8F},
                                          {0.7F, 0.7F, 0.8F, 0.8F},
                                          {0.7F, 0.7F, 0.8F, 0.8F},
                                          {0.7F, 0.7F, 0.8F, 0.8F}};
const TextScale alternate_text_scale = {0.8F, 0.7F, 0.8F, 0.8F};

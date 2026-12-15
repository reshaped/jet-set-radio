/* Bantam Street's scenery and prop lists. group N's scenery models take
 * near lists from stage5_groupN_textures and lod lists from
 * stage5_groupN_lod_textures (stages/bantam/models.c). a model drawn beyond
 * its lod distance takes its lod list. no two scenery models share a list */
#include "textures/lists.h"
#include "textures/archives.h"
#include "textures/stage5.h"

#define IMAGE(offset) (demo_buffer + (offset))

/* group 0's lod lists */
DEFINE_LIST(stage5_01_set_000, 7) = {
    IMAGE(0x000000), IMAGE(0x005d80), IMAGE(0x00bb00), IMAGE(0x00d880),
    IMAGE(0x00f600), IMAGE(0x011380), IMAGE(0x017100),
};
DEFINE_LIST(stage5_01_set_001, 1) = {IMAGE(0x018e80)};
DEFINE_LIST(stage5_01_set_002, 1) = {IMAGE(0x018e80)};
DEFINE_LIST(stage5_01_set_003, 1) = {IMAGE(0x018e80)};
DEFINE_LIST(stage5_01_set_004, 1) = {IMAGE(0x01ec00)};
DEFINE_LIST(stage5_01_set_005, 3) = {IMAGE(0x01ec00), IMAGE(0x024980),
                                     IMAGE(0x01ec00)};
DEFINE_LIST(stage5_01_set_006, 3) = {IMAGE(0x01ec00), IMAGE(0x024980),
                                     IMAGE(0x01ec00)};
DEFINE_LIST(stage5_01_set_007, 1) = {IMAGE(0x01ec00)};
DEFINE_LIST(stage5_01_set_008, 1) = {IMAGE(0x026700)};
DEFINE_LIST(stage5_01_set_009, 1) = {IMAGE(0x026700)};
DEFINE_LIST(stage5_01_set_010, 1) = {IMAGE(0x02c480)};
DEFINE_LIST(stage5_01_set_011, 1) = {IMAGE(0x02c480)};
DEFINE_LIST(stage5_01_set_012, 1) = {IMAGE(0x032200)};
DEFINE_LIST(stage5_01_set_013, 1) = {IMAGE(0x032200)};
DEFINE_LIST(stage5_01_set_014, 1) = {IMAGE(0x037f80)};
DEFINE_LIST(stage5_01_set_015, 2) = {IMAGE(0x037f80), IMAGE(0x024980)};
DEFINE_LIST(stage5_01_set_016, 2) = {IMAGE(0x037f80), IMAGE(0x024980)};
DEFINE_LIST(stage5_01_set_017, 1) = {IMAGE(0x037f80)};
DEFINE_LIST(stage5_01_set_018, 1) = {IMAGE(0x03dd00)};
DEFINE_LIST(stage5_01_set_019, 2) = {IMAGE(0x03dd00), IMAGE(0x024980)};
DEFINE_LIST(stage5_01_set_020, 2) = {IMAGE(0x03dd00), IMAGE(0x024980)};
DEFINE_LIST(stage5_01_set_021, 1) = {IMAGE(0x03dd00)};
DEFINE_LIST(stage5_01_set_022, 1) = {IMAGE(0x043a80)};
DEFINE_LIST(stage5_01_set_023, 1) = {IMAGE(0x043a80)};
DEFINE_LIST(stage5_01_set_024, 1) = {IMAGE(0x043a80)};
DEFINE_LIST(stage5_01_set_025, 2) = {IMAGE(0x043a80), IMAGE(0x024980)};
DEFINE_LIST(stage5_01_set_026, 2) = {IMAGE(0x043a80), IMAGE(0x024980)};
DEFINE_LIST(stage5_01_set_027, 1) = {IMAGE(0x043a80)};
DEFINE_LIST(stage5_01_set_028, 1) = {IMAGE(0x059800)};
DEFINE_LIST(stage5_01_set_029, 1) = {IMAGE(0x059800)};
DEFINE_LIST(stage5_01_set_030, 12) = {
    IMAGE(0x06f580), IMAGE(0x075300), IMAGE(0x07b080), IMAGE(0x080e00),
    IMAGE(0x082b80), IMAGE(0x084900), IMAGE(0x086680), IMAGE(0x088400),
    IMAGE(0x08e180), IMAGE(0x093f00), IMAGE(0x095c80), IMAGE(0x09ba00),
};
DEFINE_LIST(stage5_01_set_031, 4) = {
    IMAGE(0x0a1780),
    IMAGE(0x0a3500),
    IMAGE(0x0a9280),
    IMAGE(0x0ab000),
};
DEFINE_LIST(stage5_01_set_032, 3) = {IMAGE(0x0a1780), IMAGE(0x0a3500),
                                     IMAGE(0x0a9280)};
DEFINE_LIST(stage5_01_set_033, 5) = {
    IMAGE(0x0b0d80), IMAGE(0x0b2b00), IMAGE(0x0b4880),
    IMAGE(0x0b6600), IMAGE(0x0b8380),
};
DEFINE_LIST(stage5_01_set_034, 5) = {
    IMAGE(0x0b0d80), IMAGE(0x0b2b00), IMAGE(0x0b4880),
    IMAGE(0x0b6600), IMAGE(0x0b8380),
};
DEFINE_LIST(stage5_01_set_035, 4) = {
    IMAGE(0x0a3500),
    IMAGE(0x0be100),
    IMAGE(0x0bfe80),
    IMAGE(0x0c1c00),
};
DEFINE_LIST(stage5_01_set_036, 4) = {
    IMAGE(0x0a3500),
    IMAGE(0x0be100),
    IMAGE(0x0bfe80),
    IMAGE(0x0c1c00),
};
DEFINE_LIST(stage5_01_set_037, 3) = {IMAGE(0x0c3980), IMAGE(0x0c9700),
                                     IMAGE(0x0b2b00)};
DEFINE_LIST(stage5_01_set_038, 4) = {
    IMAGE(0x0cf480),
    IMAGE(0x0d0200),
    IMAGE(0x0d0f80),
    IMAGE(0x0d1d00),
};
DEFINE_LIST(stage5_01_set_039, 6) = {
    IMAGE(0x0d2a80), IMAGE(0x0d4800), IMAGE(0x0d5580),
    IMAGE(0x0db300), IMAGE(0x0e1080), IMAGE(0x0e6e00),
};
DEFINE_LIST(stage5_01_set_040, 7) = {
    IMAGE(0x0ecb80), IMAGE(0x0ee900), IMAGE(0x0f0680), IMAGE(0x075300),
    IMAGE(0x0ecb80), IMAGE(0x0f6400), IMAGE(0x0f8180),
};
DEFINE_LIST(stage5_01_set_041, 4) = {
    IMAGE(0x0f9f00),
    IMAGE(0x0ffc80),
    IMAGE(0x105a00),
    IMAGE(0x10b780),
};
DEFINE_LIST(stage5_01_set_042, 3) = {IMAGE(0x10b780), IMAGE(0x10d500),
                                     IMAGE(0x10f280)};
DEFINE_LIST(stage5_01_set_043, 4) = {
    IMAGE(0x0f0680),
    IMAGE(0x0f8180),
    IMAGE(0x111000),
    IMAGE(0x112d80),
};
DEFINE_LIST(stage5_01_set_044, 5) = {
    IMAGE(0x0f9f00), IMAGE(0x0ffc80), IMAGE(0x114b00),
    IMAGE(0x116880), IMAGE(0x118600),
};
DEFINE_LIST(stage5_01_set_045, 4) = {
    IMAGE(0x10b780),
    IMAGE(0x111000),
    IMAGE(0x112d80),
    IMAGE(0x11a380),
};
DEFINE_LIST(stage5_01_set_046, 2) = {IMAGE(0x10b780), IMAGE(0x11a380)};
DEFINE_LIST(stage5_01_set_047, 1) = {IMAGE(0x11c100)};
DEFINE_LIST(stage5_01_set_048, 1) = {IMAGE(0x11c100)};
DEFINE_LIST(stage5_01_set_049, 12) = {
    IMAGE(0x0a1780), IMAGE(0x131e80), IMAGE(0x133c00), IMAGE(0x149980),
    IMAGE(0x14b700), IMAGE(0x14d480), IMAGE(0x14f200), IMAGE(0x150f80),
    IMAGE(0x152d00), IMAGE(0x154a80), IMAGE(0x15a800), IMAGE(0x160580),
};
DEFINE_LIST(stage5_01_set_050, 8) = {
    IMAGE(0x166300), IMAGE(0x16c080), IMAGE(0x171e00), IMAGE(0x177b80),
    IMAGE(0x14b700), IMAGE(0x026700), IMAGE(0x16c080), IMAGE(0x178900),
};
DEFINE_LIST(stage5_01_set_051, 12) = {
    IMAGE(0x166300), IMAGE(0x178c80), IMAGE(0x17aa00), IMAGE(0x180780),
    IMAGE(0x133c00), IMAGE(0x17aa00), IMAGE(0x186500), IMAGE(0x188280),
    IMAGE(0x18a000), IMAGE(0x18a380), IMAGE(0x178900), IMAGE(0x18c100),
};
DEFINE_LIST(stage5_01_set_052, 9) = {
    IMAGE(0x180780), IMAGE(0x16c080), IMAGE(0x178c80),
    IMAGE(0x17aa00), IMAGE(0x186500), IMAGE(0x180780),
    IMAGE(0x188280), IMAGE(0x18a380), IMAGE(0x178900),
};
DEFINE_LIST(stage5_01_set_053, 6) = {
    IMAGE(0x180780), IMAGE(0x16c080), IMAGE(0x178c80),
    IMAGE(0x17aa00), IMAGE(0x186500), IMAGE(0x188280),
};
DEFINE_LIST(stage5_01_set_054, 4) = {
    IMAGE(0x0cf480),
    IMAGE(0x0d0200),
    IMAGE(0x0d0f80),
    IMAGE(0x0d1d00),
};
DEFINE_LIST(stage5_01_set_055, 4) = {
    IMAGE(0x0cf480),
    IMAGE(0x0d0200),
    IMAGE(0x0d0f80),
    IMAGE(0x0d1d00),
};

/* group 0's near lists */
DEFINE_LIST(stage5_01_set_056, 8) = {
    IMAGE(0x000000), IMAGE(0x005d80), IMAGE(0x00bb00), IMAGE(0x00d880),
    IMAGE(0x00f600), IMAGE(0x011380), IMAGE(0x017100), IMAGE(0x18de80),
};
DEFINE_LIST(stage5_01_set_057, 1) = {IMAGE(0x018e80)};
DEFINE_LIST(stage5_01_set_058, 1) = {IMAGE(0x018e80)};
DEFINE_LIST(stage5_01_set_059, 1) = {IMAGE(0x018e80)};
DEFINE_LIST(stage5_01_set_060, 1) = {IMAGE(0x01ec00)};
DEFINE_LIST(stage5_01_set_061, 4) = {
    IMAGE(0x01ec00),
    IMAGE(0x024980),
    IMAGE(0x01ec00),
    IMAGE(0x18ec00),
};
DEFINE_LIST(stage5_01_set_062, 4) = {
    IMAGE(0x01ec00),
    IMAGE(0x024980),
    IMAGE(0x01ec00),
    IMAGE(0x18ec00),
};
DEFINE_LIST(stage5_01_set_063, 1) = {IMAGE(0x01ec00)};
DEFINE_LIST(stage5_01_set_064, 1) = {IMAGE(0x026700)};
DEFINE_LIST(stage5_01_set_065, 1) = {IMAGE(0x026700)};
DEFINE_LIST(stage5_01_set_066, 1) = {IMAGE(0x02c480)};
DEFINE_LIST(stage5_01_set_067, 1) = {IMAGE(0x02c480)};
DEFINE_LIST(stage5_01_set_068, 1) = {IMAGE(0x032200)};
DEFINE_LIST(stage5_01_set_069, 1) = {IMAGE(0x032200)};
DEFINE_LIST(stage5_01_set_070, 1) = {IMAGE(0x037f80)};
DEFINE_LIST(stage5_01_set_071, 3) = {IMAGE(0x037f80), IMAGE(0x024980),
                                     IMAGE(0x18ec00)};
DEFINE_LIST(stage5_01_set_072, 3) = {IMAGE(0x037f80), IMAGE(0x024980),
                                     IMAGE(0x18ec00)};
DEFINE_LIST(stage5_01_set_073, 1) = {IMAGE(0x037f80)};
DEFINE_LIST(stage5_01_set_074, 1) = {IMAGE(0x03dd00)};
DEFINE_LIST(stage5_01_set_075, 3) = {IMAGE(0x03dd00), IMAGE(0x024980),
                                     IMAGE(0x18ec00)};
DEFINE_LIST(stage5_01_set_076, 3) = {IMAGE(0x03dd00), IMAGE(0x024980),
                                     IMAGE(0x18ec00)};
DEFINE_LIST(stage5_01_set_077, 1) = {IMAGE(0x03dd00)};
DEFINE_LIST(stage5_01_set_078, 1) = {IMAGE(0x043a80)};
DEFINE_LIST(stage5_01_set_079, 1) = {IMAGE(0x043a80)};
DEFINE_LIST(stage5_01_set_080, 1) = {IMAGE(0x043a80)};
DEFINE_LIST(stage5_01_set_081, 3) = {IMAGE(0x043a80), IMAGE(0x024980),
                                     IMAGE(0x18ec00)};
DEFINE_LIST(stage5_01_set_082, 3) = {IMAGE(0x043a80), IMAGE(0x024980),
                                     IMAGE(0x18ec00)};
DEFINE_LIST(stage5_01_set_083, 1) = {IMAGE(0x043a80)};
DEFINE_LIST(stage5_01_set_084, 1) = {IMAGE(0x059800)};
DEFINE_LIST(stage5_01_set_085, 1) = {IMAGE(0x059800)};
DEFINE_LIST(stage5_01_set_086, 17) = {
    IMAGE(0x06f580), IMAGE(0x075300), IMAGE(0x07b080), IMAGE(0x080e00),
    IMAGE(0x190980), IMAGE(0x082b80), IMAGE(0x0c9700), IMAGE(0x084900),
    IMAGE(0x086680), IMAGE(0x088400), IMAGE(0x08e180), IMAGE(0x192700),
    IMAGE(0x0b2b00), IMAGE(0x093f00), IMAGE(0x095c80), IMAGE(0x09ba00),
    IMAGE(0x198480),
};
DEFINE_LIST(stage5_01_set_087, 4) = {
    IMAGE(0x0a1780),
    IMAGE(0x0a3500),
    IMAGE(0x0a9280),
    IMAGE(0x0ab000),
};
DEFINE_LIST(stage5_01_set_088, 4) = {
    IMAGE(0x0a1780),
    IMAGE(0x0a3500),
    IMAGE(0x0a9280),
    IMAGE(0x0ab000),
};
DEFINE_LIST(stage5_01_set_089, 5) = {
    IMAGE(0x0b0d80), IMAGE(0x0b2b00), IMAGE(0x0b4880),
    IMAGE(0x0b6600), IMAGE(0x0b8380),
};
DEFINE_LIST(stage5_01_set_090, 5) = {
    IMAGE(0x0b0d80), IMAGE(0x0b2b00), IMAGE(0x0b4880),
    IMAGE(0x0b6600), IMAGE(0x0b8380),
};
DEFINE_LIST(stage5_01_set_091, 6) = {
    IMAGE(0x0a3500), IMAGE(0x0be100), IMAGE(0x19a200),
    IMAGE(0x0bfe80), IMAGE(0x0c1c00), IMAGE(0x198480),
};
DEFINE_LIST(stage5_01_set_092, 6) = {
    IMAGE(0x0a3500), IMAGE(0x0be100), IMAGE(0x19a200),
    IMAGE(0x0bfe80), IMAGE(0x0c1c00), IMAGE(0x198480),
};
DEFINE_LIST(stage5_01_set_093, 3) = {IMAGE(0x0c3980), IMAGE(0x0c9700),
                                     IMAGE(0x0b2b00)};
DEFINE_LIST(stage5_01_set_094, 4) = {
    IMAGE(0x0cf480),
    IMAGE(0x0d0200),
    IMAGE(0x0d0f80),
    IMAGE(0x0d1d00),
};
DEFINE_LIST(stage5_01_set_095, 6) = {
    IMAGE(0x0d2a80), IMAGE(0x0d4800), IMAGE(0x0d5580),
    IMAGE(0x0db300), IMAGE(0x0e1080), IMAGE(0x0e6e00),
};
DEFINE_LIST(stage5_01_set_096, 7) = {
    IMAGE(0x0ecb80), IMAGE(0x0ee900), IMAGE(0x0f0680), IMAGE(0x075300),
    IMAGE(0x0ecb80), IMAGE(0x0f6400), IMAGE(0x0f8180),
};
DEFINE_LIST(stage5_01_set_097, 4) = {
    IMAGE(0x0f9f00),
    IMAGE(0x0ffc80),
    IMAGE(0x105a00),
    IMAGE(0x10b780),
};
DEFINE_LIST(stage5_01_set_098, 3) = {IMAGE(0x10b780), IMAGE(0x10d500),
                                     IMAGE(0x10f280)};
DEFINE_LIST(stage5_01_set_099, 4) = {
    IMAGE(0x0f0680),
    IMAGE(0x0f8180),
    IMAGE(0x111000),
    IMAGE(0x112d80),
};
DEFINE_LIST(stage5_01_set_100, 5) = {
    IMAGE(0x0f9f00), IMAGE(0x0ffc80), IMAGE(0x114b00),
    IMAGE(0x116880), IMAGE(0x118600),
};
DEFINE_LIST(stage5_01_set_101, 4) = {
    IMAGE(0x10b780),
    IMAGE(0x111000),
    IMAGE(0x112d80),
    IMAGE(0x11a380),
};
DEFINE_LIST(stage5_01_set_102, 2) = {IMAGE(0x10b780), IMAGE(0x11a380)};
DEFINE_LIST(stage5_01_set_103, 1) = {IMAGE(0x11c100)};
DEFINE_LIST(stage5_01_set_104, 1) = {IMAGE(0x11c100)};
DEFINE_LIST(stage5_01_set_105, 13) = {
    IMAGE(0x0a1780), IMAGE(0x131e80), IMAGE(0x133c00), IMAGE(0x149980),
    IMAGE(0x14b700), IMAGE(0x14d480), IMAGE(0x14f200), IMAGE(0x19bf80),
    IMAGE(0x150f80), IMAGE(0x152d00), IMAGE(0x154a80), IMAGE(0x15a800),
    IMAGE(0x160580),
};
DEFINE_LIST(stage5_01_set_106, 8) = {
    IMAGE(0x133c00), IMAGE(0x166300), IMAGE(0x16c080), IMAGE(0x171e00),
    IMAGE(0x177b80), IMAGE(0x14b700), IMAGE(0x026700), IMAGE(0x16c080),
};
DEFINE_LIST(stage5_01_set_107, 11) = {
    IMAGE(0x166300), IMAGE(0x178c80), IMAGE(0x17aa00), IMAGE(0x180780),
    IMAGE(0x133c00), IMAGE(0x17aa00), IMAGE(0x186500), IMAGE(0x188280),
    IMAGE(0x18a000), IMAGE(0x18a380), IMAGE(0x18c100),
};
DEFINE_LIST(stage5_01_set_108, 11) = {
    IMAGE(0x180780), IMAGE(0x133c00), IMAGE(0x16c080), IMAGE(0x178c80),
    IMAGE(0x17aa00), IMAGE(0x186500), IMAGE(0x180780), IMAGE(0x188280),
    IMAGE(0x18a000), IMAGE(0x18a380), IMAGE(0x18c100),
};
DEFINE_LIST(stage5_01_set_109, 6) = {
    IMAGE(0x180780), IMAGE(0x16c080), IMAGE(0x178c80),
    IMAGE(0x17aa00), IMAGE(0x186500), IMAGE(0x188280),
};
DEFINE_LIST(stage5_01_set_110, 4) = {
    IMAGE(0x0cf480),
    IMAGE(0x0d0200),
    IMAGE(0x0d0f80),
    IMAGE(0x0d1d00),
};
DEFINE_LIST(stage5_01_set_111, 4) = {
    IMAGE(0x0cf480),
    IMAGE(0x0d0200),
    IMAGE(0x0d0f80),
    IMAGE(0x0d1d00),
};

/* bind_stage5_objects makes sets 112, 113 and 114 stage_object_texture_a,
 * stage_object_texture_b and stage_object_texture_d */
DEFINE_LIST(stage5_01_set_112, 1) = {IMAGE(0x19dd00)};
DEFINE_LIST(stage5_01_set_113, 1) = {IMAGE(0x19dd00)};

/* each list counts 1 of its eight images, so process_transition loads only
 * the first. a prop item draws with set 114 and cycles its texture number
 * through all eight (object/prop_item_draw.c) */
DEFINE_PARTIAL_LIST(stage5_01_set_114, 8, 1) = {
    IMAGE(0x19dda0), IMAGE(0x19e5c0), IMAGE(0x19ede0), IMAGE(0x19f600),
    IMAGE(0x19fe20), IMAGE(0x1a0640), IMAGE(0x1a0e60), IMAGE(0x1a1680),
};
DEFINE_PARTIAL_LIST(stage5_01_set_115, 8, 1) = {
    IMAGE(0x19dda0), IMAGE(0x19e5c0), IMAGE(0x19ede0), IMAGE(0x19f600),
    IMAGE(0x19fe20), IMAGE(0x1a0640), IMAGE(0x1a0e60), IMAGE(0x1a1680),
};

DEFINE_LIST(stage5_01_set_116, 1) = {IMAGE(0x1a1ea0)};

/* the tables of groups 5 and 6 in stages/bantam/object_textures.c point
 * into these lists */
DEFINE_LIST(stage5_01_set_117, 1) = {IMAGE(0x1a26c0)};
DEFINE_LIST(stage5_01_set_118, 1) = {IMAGE(0x1a6ee0)};
DEFINE_LIST(stage5_01_set_119, 1) = {IMAGE(0x1a6ee0)};
DEFINE_LIST(stage5_01_set_120, 1) = {IMAGE(0x1a6ee0)};
DEFINE_LIST(stage5_01_set_121, 1) = {IMAGE(0x1a6ee0)};
DEFINE_LIST(stage5_01_set_122, 1) = {IMAGE(0x1ab700)};
DEFINE_LIST(stage5_01_set_123, 1) = {IMAGE(0x1ab700)};
DEFINE_LIST(stage5_01_set_124, 2) = {IMAGE(0x1aff20), IMAGE(0x1b1ca0)};
DEFINE_LIST(stage5_01_set_125, 2) = {IMAGE(0x1aff20), IMAGE(0x1b1ca0)};
DEFINE_LIST(stage5_01_set_126, 1) = {IMAGE(0x1b3a20)};
DEFINE_LIST(stage5_01_set_127, 1) = {IMAGE(0x1b3a20)};
DEFINE_LIST(stage5_01_set_128, 1) = {IMAGE(0x1b3a20)};
DEFINE_LIST(stage5_01_set_129, 1) = {IMAGE(0x1b3a20)};
DEFINE_LIST(stage5_01_set_130, 1) = {IMAGE(0x1b8240)};
DEFINE_LIST(stage5_01_set_131, 1) = {IMAGE(0x1b8240)};
DEFINE_LIST(stage5_01_set_132, 1) = {IMAGE(0x1b8240)};
DEFINE_LIST(stage5_01_set_133, 1) = {IMAGE(0x1b8240)};
DEFINE_LIST(stage5_01_set_134, 1) = {IMAGE(0x1bca60)};
DEFINE_LIST(stage5_01_set_135, 1) = {IMAGE(0x1bca60)};
DEFINE_LIST(stage5_01_set_136, 1) = {IMAGE(0x1c1280)};
DEFINE_LIST(stage5_01_set_137, 1) = {IMAGE(0x1c1280)};
DEFINE_LIST(stage5_01_set_138, 1) = {IMAGE(0x1c1280)};
DEFINE_LIST(stage5_01_set_139, 1) = {IMAGE(0x1c1280)};
DEFINE_LIST(stage5_01_set_140, 1) = {IMAGE(0x1c5aa0)};
DEFINE_LIST(stage5_01_set_141, 1) = {IMAGE(0x1c5aa0)};
DEFINE_LIST(stage5_01_set_142, 1) = {IMAGE(0x1c5aa0)};
DEFINE_LIST(stage5_01_set_143, 1) = {IMAGE(0x1c5aa0)};
DEFINE_LIST(stage5_01_set_144, 1) = {IMAGE(0x1ca2c0)};
DEFINE_LIST(stage5_01_set_145, 1) = {IMAGE(0x1ca2c0)};
DEFINE_LIST(stage5_01_set_146, 1) = {IMAGE(0x1ca2c0)};
DEFINE_LIST(stage5_01_set_147, 1) = {IMAGE(0x1ca2c0)};
DEFINE_LIST(stage5_01_set_148, 1) = {IMAGE(0x1ceae0)};
DEFINE_LIST(stage5_01_set_149, 1) = {IMAGE(0x1ceae0)};
DEFINE_LIST(stage5_01_set_150, 1) = {IMAGE(0x1d3300)};
DEFINE_LIST(stage5_01_set_151, 1) = {IMAGE(0x1d3300)};
DEFINE_LIST(stage5_01_set_152, 1) = {IMAGE(0x1d3300)};
DEFINE_LIST(stage5_01_set_153, 1) = {IMAGE(0x1d3300)};
DEFINE_LIST(stage5_01_set_154, 2) = {IMAGE(0x1d3300), IMAGE(0x1d7b20)};
DEFINE_LIST(stage5_01_set_155, 2) = {IMAGE(0x1d3300), IMAGE(0x1d7b20)};
DEFINE_LIST(stage5_01_set_156, 2) = {IMAGE(0x1d3300), IMAGE(0x1d7b20)};
DEFINE_LIST(stage5_01_set_157, 2) = {IMAGE(0x1d3300), IMAGE(0x1d7b20)};
DEFINE_LIST(stage5_01_set_158, 2) = {IMAGE(0x1d3300), IMAGE(0x1d7b20)};
DEFINE_LIST(stage5_01_set_159, 2) = {IMAGE(0x1d3300), IMAGE(0x1d7b20)};
DEFINE_LIST(stage5_01_set_160, 2) = {IMAGE(0x1d3300), IMAGE(0x1d7b20)};
DEFINE_LIST(stage5_01_set_161, 2) = {IMAGE(0x1d3300), IMAGE(0x1d7b20)};
DEFINE_LIST(stage5_01_set_162, 2) = {IMAGE(0x1d3300), IMAGE(0x1d7b20)};
DEFINE_LIST(stage5_01_set_163, 2) = {IMAGE(0x1d3300), IMAGE(0x1d7b20)};
DEFINE_LIST(stage5_01_set_164, 2) = {IMAGE(0x1d3300), IMAGE(0x1d7b20)};
DEFINE_LIST(stage5_01_set_165, 2) = {IMAGE(0x1d3300), IMAGE(0x1d7b20)};
DEFINE_LIST(stage5_01_set_166, 2) = {IMAGE(0x1d3300), IMAGE(0x1d7b20)};
DEFINE_LIST(stage5_01_set_167, 2) = {IMAGE(0x1d3300), IMAGE(0x1d7b20)};
DEFINE_LIST(stage5_01_set_168, 2) = {IMAGE(0x1d3300), IMAGE(0x1d7b20)};
DEFINE_LIST(stage5_01_set_169, 2) = {IMAGE(0x1d3300), IMAGE(0x1d7b20)};
DEFINE_LIST(stage5_01_set_170, 2) = {IMAGE(0x1d9340), IMAGE(0x1ceae0)};
DEFINE_LIST(stage5_01_set_171, 2) = {IMAGE(0x1d9340), IMAGE(0x1ceae0)};
DEFINE_LIST(stage5_01_set_172, 1) = {IMAGE(0x1dab60)};
DEFINE_LIST(stage5_01_set_173, 1) = {IMAGE(0x1dab60)};
DEFINE_LIST(stage5_01_set_174, 1) = {IMAGE(0x1dab60)};
DEFINE_LIST(stage5_01_set_175, 1) = {IMAGE(0x1dab60)};
DEFINE_LIST(stage5_01_set_176, 1) = {IMAGE(0x1df380)};
DEFINE_LIST(stage5_01_set_177, 1) = {IMAGE(0x1df380)};
DEFINE_LIST(stage5_01_set_178, 1) = {IMAGE(0x1e3ba0)};
DEFINE_LIST(stage5_01_set_179, 1) = {IMAGE(0x1e3ba0)};
DEFINE_LIST(stage5_01_set_180, 1) = {IMAGE(0x1e3ba0)};
DEFINE_LIST(stage5_01_set_181, 1) = {IMAGE(0x1e3ba0)};
DEFINE_LIST(stage5_01_set_182, 1) = {IMAGE(0x1e83c0)};
DEFINE_LIST(stage5_01_set_183, 1) = {IMAGE(0x1e83c0)};
DEFINE_LIST(stage5_01_set_184, 1) = {IMAGE(0x1ecbe0)};
DEFINE_LIST(stage5_01_set_185, 1) = {IMAGE(0x1ecbe0)};
DEFINE_LIST(stage5_01_set_186, 1) = {IMAGE(0x1ecbe0)};
DEFINE_LIST(stage5_01_set_187, 1) = {IMAGE(0x1ecbe0)};
DEFINE_LIST(stage5_01_set_188, 1) = {IMAGE(0x1f1400)};
DEFINE_LIST(stage5_01_set_189, 1) = {IMAGE(0x1f1400)};
DEFINE_LIST(stage5_01_set_190, 1) = {IMAGE(0x1f1400)};
DEFINE_LIST(stage5_01_set_191, 1) = {IMAGE(0x1f1400)};

/* group 2's lod lists, then from set 227 its near lists */
DEFINE_LIST(stage5_01_set_192, 2) = {IMAGE(0x1f5c20), IMAGE(0x1f5c20)};
DEFINE_LIST(stage5_01_set_193, 2) = {IMAGE(0x1f5c20), IMAGE(0x1f5c20)};
DEFINE_LIST(stage5_01_set_194, 1) = {IMAGE(0x1f79a0)};
DEFINE_LIST(stage5_01_set_195, 2) = {IMAGE(0x20d720), IMAGE(0x20e4a0)};
DEFINE_LIST(stage5_01_set_196, 2) = {IMAGE(0x214220), IMAGE(0x215fa0)};
DEFINE_LIST(stage5_01_set_197, 4) = {
    IMAGE(0x217d20),
    IMAGE(0x215fa0),
    IMAGE(0x219aa0),
    IMAGE(0x217d20),
};
DEFINE_LIST(stage5_01_set_198, 4) = {
    IMAGE(0x21b820),
    IMAGE(0x215fa0),
    IMAGE(0x219aa0),
    IMAGE(0x217d20),
};
DEFINE_LIST(stage5_01_set_199, 2) = {IMAGE(0x1f5c20), IMAGE(0x18ec00)};
DEFINE_LIST(stage5_01_set_200, 1) = {IMAGE(0x217d20)};
DEFINE_LIST(stage5_01_set_201, 3) = {IMAGE(0x1f5c20), IMAGE(0x215fa0),
                                     IMAGE(0x21d5a0)};
DEFINE_LIST(stage5_01_set_202, 3) = {IMAGE(0x1f5c20), IMAGE(0x215fa0),
                                     IMAGE(0x223320)};
DEFINE_LIST(stage5_01_set_203, 3) = {IMAGE(0x1f5c20), IMAGE(0x215fa0),
                                     IMAGE(0x2290a0)};
DEFINE_LIST(stage5_01_set_204, 3) = {IMAGE(0x1f5c20), IMAGE(0x215fa0),
                                     IMAGE(0x2290a0)};
DEFINE_LIST(stage5_01_set_205, 3) = {IMAGE(0x1f5c20), IMAGE(0x215fa0),
                                     IMAGE(0x223320)};
DEFINE_LIST(stage5_01_set_206, 3) = {IMAGE(0x1f5c20), IMAGE(0x217d20),
                                     IMAGE(0x215fa0)};
DEFINE_LIST(stage5_01_set_207, 3) = {IMAGE(0x059800), IMAGE(0x217d20),
                                     IMAGE(0x215fa0)};
DEFINE_LIST(stage5_01_set_208, 5) = {
    IMAGE(0x059800), IMAGE(0x1f5c20), IMAGE(0x19bf80),
    IMAGE(0x22ee20), IMAGE(0x22fba0),
};
DEFINE_LIST(stage5_01_set_209, 1) = {IMAGE(0x20e4a0)};
DEFINE_LIST(stage5_01_set_210, 2) = {IMAGE(0x231920), IMAGE(0x219aa0)};
DEFINE_LIST(stage5_01_set_211, 3) = {IMAGE(0x231920), IMAGE(0x2376a0),
                                     IMAGE(0x23d420)};
DEFINE_LIST(stage5_01_set_212, 2) = {IMAGE(0x231920), IMAGE(0x219aa0)};
DEFINE_LIST(stage5_01_set_213, 3) = {IMAGE(0x231920), IMAGE(0x2376a0),
                                     IMAGE(0x23d420)};
DEFINE_LIST(stage5_01_set_214, 1) = {IMAGE(0x231920)};
DEFINE_LIST(stage5_01_set_215, 4) = {
    IMAGE(0x231920),
    IMAGE(0x2376a0),
    IMAGE(0x2431a0),
    IMAGE(0x23d420),
};
DEFINE_LIST(stage5_01_set_216, 1) = {IMAGE(0x231920)};
DEFINE_LIST(stage5_01_set_217, 4) = {
    IMAGE(0x231920),
    IMAGE(0x2376a0),
    IMAGE(0x2431a0),
    IMAGE(0x23d420),
};
DEFINE_LIST(stage5_01_set_218, 1) = {IMAGE(0x231920)};
DEFINE_LIST(stage5_01_set_219, 3) = {IMAGE(0x231920), IMAGE(0x2376a0),
                                     IMAGE(0x23d420)};
DEFINE_LIST(stage5_01_set_220, 3) = {IMAGE(0x231920), IMAGE(0x2376a0),
                                     IMAGE(0x23d420)};
DEFINE_LIST(stage5_01_set_221, 1) = {IMAGE(0x243f20)};
DEFINE_LIST(stage5_01_set_222, 2) = {IMAGE(0x243f20), IMAGE(0x245ca0)};
DEFINE_LIST(stage5_01_set_223, 1) = {IMAGE(0x243f20)};
DEFINE_LIST(stage5_01_set_224, 1) = {IMAGE(0x243f20)};
DEFINE_LIST(stage5_01_set_225, 1) = {IMAGE(0x246020)};
DEFINE_LIST(stage5_01_set_226, 1) = {IMAGE(0x247da0)};
DEFINE_LIST(stage5_01_set_227, 2) = {IMAGE(0x1f5c20), IMAGE(0x1f5c20)};
DEFINE_LIST(stage5_01_set_228, 2) = {IMAGE(0x1f5c20), IMAGE(0x1f5c20)};
DEFINE_LIST(stage5_01_set_229, 1) = {IMAGE(0x1f79a0)};
DEFINE_LIST(stage5_01_set_230, 2) = {IMAGE(0x20d720), IMAGE(0x20e4a0)};
DEFINE_LIST(stage5_01_set_231, 2) = {IMAGE(0x214220), IMAGE(0x215fa0)};
DEFINE_LIST(stage5_01_set_232, 4) = {
    IMAGE(0x217d20),
    IMAGE(0x215fa0),
    IMAGE(0x219aa0),
    IMAGE(0x217d20),
};
DEFINE_LIST(stage5_01_set_233, 4) = {
    IMAGE(0x21b820),
    IMAGE(0x215fa0),
    IMAGE(0x219aa0),
    IMAGE(0x217d20),
};
DEFINE_LIST(stage5_01_set_234, 2) = {IMAGE(0x1f5c20), IMAGE(0x18ec00)};
DEFINE_LIST(stage5_01_set_235, 1) = {IMAGE(0x217d20)};
DEFINE_LIST(stage5_01_set_236, 3) = {IMAGE(0x1f5c20), IMAGE(0x215fa0),
                                     IMAGE(0x21d5a0)};
DEFINE_LIST(stage5_01_set_237, 3) = {IMAGE(0x1f5c20), IMAGE(0x215fa0),
                                     IMAGE(0x223320)};
DEFINE_LIST(stage5_01_set_238, 3) = {IMAGE(0x1f5c20), IMAGE(0x215fa0),
                                     IMAGE(0x2290a0)};
DEFINE_LIST(stage5_01_set_239, 3) = {IMAGE(0x1f5c20), IMAGE(0x215fa0),
                                     IMAGE(0x2290a0)};
DEFINE_LIST(stage5_01_set_240, 3) = {IMAGE(0x1f5c20), IMAGE(0x215fa0),
                                     IMAGE(0x223320)};
DEFINE_LIST(stage5_01_set_241, 3) = {IMAGE(0x1f5c20), IMAGE(0x217d20),
                                     IMAGE(0x215fa0)};
DEFINE_LIST(stage5_01_set_242, 3) = {IMAGE(0x059800), IMAGE(0x217d20),
                                     IMAGE(0x215fa0)};
DEFINE_LIST(stage5_01_set_243, 5) = {
    IMAGE(0x059800), IMAGE(0x1f5c20), IMAGE(0x19bf80),
    IMAGE(0x22ee20), IMAGE(0x22fba0),
};
DEFINE_LIST(stage5_01_set_244, 1) = {IMAGE(0x20e4a0)};
DEFINE_LIST(stage5_01_set_245, 2) = {IMAGE(0x231920), IMAGE(0x219aa0)};
DEFINE_LIST(stage5_01_set_246, 4) = {
    IMAGE(0x231920),
    IMAGE(0x2376a0),
    IMAGE(0x2431a0),
    IMAGE(0x23d420),
};
DEFINE_LIST(stage5_01_set_247, 2) = {IMAGE(0x231920), IMAGE(0x219aa0)};
DEFINE_LIST(stage5_01_set_248, 4) = {
    IMAGE(0x231920),
    IMAGE(0x2376a0),
    IMAGE(0x2431a0),
    IMAGE(0x23d420),
};
DEFINE_LIST(stage5_01_set_249, 1) = {IMAGE(0x231920)};
DEFINE_LIST(stage5_01_set_250, 4) = {
    IMAGE(0x231920),
    IMAGE(0x2376a0),
    IMAGE(0x2431a0),
    IMAGE(0x23d420),
};
DEFINE_LIST(stage5_01_set_251, 1) = {IMAGE(0x231920)};
DEFINE_LIST(stage5_01_set_252, 4) = {
    IMAGE(0x231920),
    IMAGE(0x2376a0),
    IMAGE(0x2431a0),
    IMAGE(0x23d420),
};
DEFINE_LIST(stage5_01_set_253, 1) = {IMAGE(0x231920)};
DEFINE_LIST(stage5_01_set_254, 4) = {
    IMAGE(0x231920),
    IMAGE(0x2376a0),
    IMAGE(0x2431a0),
    IMAGE(0x23d420),
};
DEFINE_LIST(stage5_01_set_255, 4) = {
    IMAGE(0x231920),
    IMAGE(0x2376a0),
    IMAGE(0x2431a0),
    IMAGE(0x23d420),
};
DEFINE_LIST(stage5_01_set_256, 2) = {IMAGE(0x243f20), IMAGE(0x249b20)};
DEFINE_LIST(stage5_01_set_257, 3) = {IMAGE(0x243f20), IMAGE(0x249b20),
                                     IMAGE(0x245ca0)};
DEFINE_LIST(stage5_01_set_258, 3) = {IMAGE(0x243f20), IMAGE(0x249b20),
                                     IMAGE(0x245ca0)};
DEFINE_LIST(stage5_01_set_259, 2) = {IMAGE(0x243f20), IMAGE(0x249b20)};
DEFINE_LIST(stage5_01_set_260, 1) = {IMAGE(0x246020)};
DEFINE_LIST(stage5_01_set_261, 1) = {IMAGE(0x247da0)};

/* group 3's lod lists, then from set 280 its near lists */
DEFINE_LIST(stage5_01_set_262, 1) = {IMAGE(0x24a8a0)};
DEFINE_LIST(stage5_01_set_263, 3) = {IMAGE(0x011380), IMAGE(0x171e00),
                                     IMAGE(0x180780)};
DEFINE_LIST(stage5_01_set_264, 1) = {IMAGE(0x24ac20)};
DEFINE_LIST(stage5_01_set_265, 1) = {IMAGE(0x2509a0)};
DEFINE_LIST(stage5_01_set_266, 1) = {IMAGE(0x21d5a0)};
DEFINE_LIST(stage5_01_set_267, 1) = {IMAGE(0x166300)};
DEFINE_LIST(stage5_01_set_268, 1) = {IMAGE(0x2509a0)};
DEFINE_LIST(stage5_01_set_269, 1) = {IMAGE(0x2509a0)};
DEFINE_LIST(stage5_01_set_270, 1) = {IMAGE(0x2509a0)};
DEFINE_LIST(stage5_01_set_271, 1) = {IMAGE(0x24ac20)};
DEFINE_LIST(stage5_01_set_272, 1) = {IMAGE(0x24ac20)};
DEFINE_LIST(stage5_01_set_273, 1) = {IMAGE(0x24ac20)};
DEFINE_LIST(stage5_01_set_274, 3) = {IMAGE(0x20d720), IMAGE(0x1f79a0),
                                     IMAGE(0x2431a0)};
DEFINE_LIST(stage5_01_set_275, 3) = {IMAGE(0x20d720), IMAGE(0x1f79a0),
                                     IMAGE(0x2431a0)};
DEFINE_LIST(stage5_01_set_276, 1) = {IMAGE(0x2509a0)};
DEFINE_LIST(stage5_01_set_277, 1) = {IMAGE(0x21d5a0)};
DEFINE_LIST(stage5_01_set_278, 1) = {IMAGE(0x24ac20)};
DEFINE_LIST(stage5_01_set_279, 1) = {IMAGE(0x256720)};
DEFINE_LIST(stage5_01_set_280, 1) = {IMAGE(0x24a8a0)};
DEFINE_LIST(stage5_01_set_281, 3) = {IMAGE(0x011380), IMAGE(0x171e00),
                                     IMAGE(0x180780)};
DEFINE_LIST(stage5_01_set_282, 1) = {IMAGE(0x24ac20)};
DEFINE_LIST(stage5_01_set_283, 1) = {IMAGE(0x2509a0)};
DEFINE_LIST(stage5_01_set_284, 1) = {IMAGE(0x21d5a0)};
DEFINE_LIST(stage5_01_set_285, 1) = {IMAGE(0x166300)};
DEFINE_LIST(stage5_01_set_286, 1) = {IMAGE(0x2509a0)};
DEFINE_LIST(stage5_01_set_287, 1) = {IMAGE(0x2509a0)};
DEFINE_LIST(stage5_01_set_288, 1) = {IMAGE(0x2509a0)};
DEFINE_LIST(stage5_01_set_289, 1) = {IMAGE(0x24ac20)};
DEFINE_LIST(stage5_01_set_290, 1) = {IMAGE(0x24ac20)};
DEFINE_LIST(stage5_01_set_291, 1) = {IMAGE(0x24ac20)};
DEFINE_LIST(stage5_01_set_292, 3) = {IMAGE(0x20d720), IMAGE(0x1f79a0),
                                     IMAGE(0x2431a0)};
DEFINE_LIST(stage5_01_set_293, 3) = {IMAGE(0x20d720), IMAGE(0x1f79a0),
                                     IMAGE(0x2431a0)};
DEFINE_LIST(stage5_01_set_294, 1) = {IMAGE(0x2509a0)};
DEFINE_LIST(stage5_01_set_295, 1) = {IMAGE(0x21d5a0)};
DEFINE_LIST(stage5_01_set_296, 1) = {IMAGE(0x24ac20)};
DEFINE_LIST(stage5_01_set_297, 1) = {IMAGE(0x256720)};

/* group 1's lod lists, then from set 380 its near lists */
DEFINE_LIST(stage5_01_set_298, 3) = {IMAGE(0x256aa0), IMAGE(0x149980),
                                     IMAGE(0x258820)};
DEFINE_LIST(stage5_01_set_299, 5) = {
    IMAGE(0x256aa0), IMAGE(0x149980), IMAGE(0x25e5a0),
    IMAGE(0x258820), IMAGE(0x264320),
};
DEFINE_LIST(stage5_01_set_300, 3) = {IMAGE(0x149980), IMAGE(0x264320),
                                     IMAGE(0x26a0a0)};
DEFINE_LIST(stage5_01_set_301, 2) = {IMAGE(0x149980), IMAGE(0x258820)};
DEFINE_LIST(stage5_01_set_302, 4) = {
    IMAGE(0x149980),
    IMAGE(0x25e5a0),
    IMAGE(0x258820),
    IMAGE(0x264320),
};
DEFINE_LIST(stage5_01_set_303, 2) = {IMAGE(0x26a0a0), IMAGE(0x26fe20)};
DEFINE_LIST(stage5_01_set_304, 2) = {IMAGE(0x275ba0), IMAGE(0x27b920)};
DEFINE_LIST(stage5_01_set_305, 5) = {
    IMAGE(0x256aa0), IMAGE(0x149980), IMAGE(0x25e5a0),
    IMAGE(0x258820), IMAGE(0x264320),
};
DEFINE_LIST(stage5_01_set_306, 2) = {IMAGE(0x264320), IMAGE(0x26fe20)};
DEFINE_LIST(stage5_01_set_307, 3) = {IMAGE(0x256aa0), IMAGE(0x149980),
                                     IMAGE(0x258820)};
DEFINE_LIST(stage5_01_set_308, 2) = {IMAGE(0x27d6a0), IMAGE(0x27b920)};
DEFINE_LIST(stage5_01_set_309, 2) = {IMAGE(0x283420), IMAGE(0x27b920)};
DEFINE_LIST(stage5_01_set_310, 2) = {IMAGE(0x283420), IMAGE(0x27b920)};
DEFINE_LIST(stage5_01_set_311, 3) = {IMAGE(0x264320), IMAGE(0x26a0a0),
                                     IMAGE(0x26fe20)};
DEFINE_LIST(stage5_01_set_312, 3) = {IMAGE(0x264320), IMAGE(0x26a0a0),
                                     IMAGE(0x2891a0)};
DEFINE_LIST(stage5_01_set_313, 2) = {IMAGE(0x27d6a0), IMAGE(0x27b920)};
DEFINE_LIST(stage5_01_set_314, 2) = {IMAGE(0x27d6a0), IMAGE(0x27b920)};
DEFINE_LIST(stage5_01_set_315, 3) = {IMAGE(0x26a0a0), IMAGE(0x26fe20),
                                     IMAGE(0x2891a0)};
DEFINE_LIST(stage5_01_set_316, 4) = {
    IMAGE(0x28ef20),
    IMAGE(0x264320),
    IMAGE(0x26a0a0),
    IMAGE(0x2891a0),
};
DEFINE_LIST(stage5_01_set_317, 2) = {IMAGE(0x26a0a0), IMAGE(0x26fe20)};
DEFINE_LIST(stage5_01_set_318, 3) = {IMAGE(0x27d6a0), IMAGE(0x275ba0),
                                     IMAGE(0x27b920)};
DEFINE_LIST(stage5_01_set_319, 2) = {IMAGE(0x27d6a0), IMAGE(0x27b920)};
DEFINE_LIST(stage5_01_set_320, 2) = {IMAGE(0x264320), IMAGE(0x26fe20)};
DEFINE_LIST(stage5_01_set_321, 2) = {IMAGE(0x26a0a0), IMAGE(0x26fe20)};
DEFINE_LIST(stage5_01_set_322, 1) = {IMAGE(0x294ca0)};
DEFINE_LIST(stage5_01_set_323, 1) = {IMAGE(0x29aa20)};
DEFINE_LIST(stage5_01_set_324, 1) = {IMAGE(0x29c7a0)};
DEFINE_LIST(stage5_01_set_325, 1) = {IMAGE(0x294ca0)};
DEFINE_LIST(stage5_01_set_326, 1) = {IMAGE(0x245ca0)};
DEFINE_LIST(stage5_01_set_327, 1) = {IMAGE(0x245ca0)};
DEFINE_LIST(stage5_01_set_328, 1) = {IMAGE(0x245ca0)};
DEFINE_LIST(stage5_01_set_329, 1) = {IMAGE(0x294ca0)};
DEFINE_LIST(stage5_01_set_330, 2) = {IMAGE(0x243f20), IMAGE(0x294ca0)};
DEFINE_LIST(stage5_01_set_331, 2) = {IMAGE(0x243f20), IMAGE(0x294ca0)};
DEFINE_LIST(stage5_01_set_332, 2) = {IMAGE(0x243f20), IMAGE(0x294ca0)};
DEFINE_LIST(stage5_01_set_333, 3) = {IMAGE(0x14b700), IMAGE(0x2a2520),
                                     IMAGE(0x294ca0)};
DEFINE_LIST(stage5_01_set_334, 1) = {IMAGE(0x2a2520)};
DEFINE_LIST(stage5_01_set_335, 8) = {
    IMAGE(0x2a32a0), IMAGE(0x2a5020), IMAGE(0x1f79a0), IMAGE(0x2a6da0),
    IMAGE(0x2a8b20), IMAGE(0x2ae8a0), IMAGE(0x2af620), IMAGE(0x249b20),
};
DEFINE_LIST(stage5_01_set_336, 3) = {IMAGE(0x256aa0), IMAGE(0x149980),
                                     IMAGE(0x258820)};
DEFINE_LIST(stage5_01_set_337, 8) = {
    IMAGE(0x2a32a0), IMAGE(0x2a5020), IMAGE(0x1f79a0), IMAGE(0x2a6da0),
    IMAGE(0x2a8b20), IMAGE(0x2ae8a0), IMAGE(0x2af620), IMAGE(0x249b20),
};
DEFINE_LIST(stage5_01_set_338, 3) = {IMAGE(0x256aa0), IMAGE(0x149980),
                                     IMAGE(0x258820)};
DEFINE_LIST(stage5_01_set_339, 2) = {IMAGE(0x1f5c20), IMAGE(0x21d5a0)};
DEFINE_LIST(stage5_01_set_340, 2) = {IMAGE(0x1f5c20), IMAGE(0x21d5a0)};
DEFINE_LIST(stage5_01_set_341, 2) = {IMAGE(0x1f5c20), IMAGE(0x21d5a0)};
DEFINE_LIST(stage5_01_set_342, 2) = {IMAGE(0x1f5c20), IMAGE(0x21d5a0)};
DEFINE_LIST(stage5_01_set_343, 2) = {IMAGE(0x1f5c20), IMAGE(0x21d5a0)};
DEFINE_LIST(stage5_01_set_344, 1) = {IMAGE(0x2b03a0)};
DEFINE_LIST(stage5_01_set_345, 1) = {IMAGE(0x2b03a0)};
DEFINE_LIST(stage5_01_set_346, 2) = {IMAGE(0x093f00), IMAGE(0x2b1120)};
DEFINE_LIST(stage5_01_set_347, 2) = {IMAGE(0x093f00), IMAGE(0x2b1120)};
DEFINE_LIST(stage5_01_set_348, 2) = {IMAGE(0x2b6ea0), IMAGE(0x256aa0)};
DEFINE_LIST(stage5_01_set_349, 2) = {IMAGE(0x2b6ea0), IMAGE(0x256aa0)};
DEFINE_LIST(stage5_01_set_350, 2) = {IMAGE(0x2b6ea0), IMAGE(0x256aa0)};
DEFINE_LIST(stage5_01_set_351, 2) = {IMAGE(0x2b6ea0), IMAGE(0x256aa0)};
DEFINE_LIST(stage5_01_set_352, 2) = {IMAGE(0x2b6ea0), IMAGE(0x256aa0)};
DEFINE_LIST(stage5_01_set_353, 3) = {IMAGE(0x2b8c20), IMAGE(0x1f79a0),
                                     IMAGE(0x2ba9a0)};
DEFINE_LIST(stage5_01_set_354, 3) = {IMAGE(0x2b8c20), IMAGE(0x1f79a0),
                                     IMAGE(0x2ba9a0)};
DEFINE_LIST(stage5_01_set_355, 3) = {IMAGE(0x2b8c20), IMAGE(0x1f79a0),
                                     IMAGE(0x2ba9a0)};
DEFINE_LIST(stage5_01_set_356, 3) = {IMAGE(0x2b8c20), IMAGE(0x1f79a0),
                                     IMAGE(0x2ba9a0)};
DEFINE_LIST(stage5_01_set_357, 1) = {IMAGE(0x2bb720)};
DEFINE_LIST(stage5_01_set_358, 1) = {IMAGE(0x2bb720)};
DEFINE_LIST(stage5_01_set_359, 1) = {IMAGE(0x2bb720)};
DEFINE_LIST(stage5_01_set_360, 1) = {IMAGE(0x2bb720)};
DEFINE_LIST(stage5_01_set_361, 1) = {IMAGE(0x2d14a0)};
DEFINE_LIST(stage5_01_set_362, 1) = {IMAGE(0x2d7220)};
DEFINE_LIST(stage5_01_set_363, 1) = {IMAGE(0x2d14a0)};
DEFINE_LIST(stage5_01_set_364, 1) = {IMAGE(0x2d14a0)};
DEFINE_LIST(stage5_01_set_365, 1) = {IMAGE(0x2d7220)};
DEFINE_LIST(stage5_01_set_366, 8) = {
    IMAGE(0x2a32a0), IMAGE(0x2a5020), IMAGE(0x1f79a0), IMAGE(0x2a6da0),
    IMAGE(0x2a8b20), IMAGE(0x2ae8a0), IMAGE(0x2af620), IMAGE(0x249b20),
};
DEFINE_LIST(stage5_01_set_367, 1) = {IMAGE(0x2dcfa0)};
DEFINE_LIST(stage5_01_set_368, 1) = {IMAGE(0x2ded20)};
DEFINE_LIST(stage5_01_set_369, 1) = {IMAGE(0x2ded20)};
DEFINE_LIST(stage5_01_set_370, 1) = {IMAGE(0x2e0aa0)};
DEFINE_LIST(stage5_01_set_371, 1) = {IMAGE(0x2e2820)};
DEFINE_LIST(stage5_01_set_372, 1) = {IMAGE(0x2e45a0)};
DEFINE_LIST(stage5_01_set_373, 1) = {IMAGE(0x2e45a0)};
DEFINE_LIST(stage5_01_set_374, 1) = {IMAGE(0x2e5dc0)};
DEFINE_LIST(stage5_01_set_375, 1) = {IMAGE(0x2ea5e0)};
DEFINE_LIST(stage5_01_set_376, 2) = {IMAGE(0x243f20), IMAGE(0x245ca0)};
DEFINE_LIST(stage5_01_set_377, 2) = {IMAGE(0x243f20), IMAGE(0x245ca0)};
DEFINE_LIST(stage5_01_set_378, 2) = {IMAGE(0x243f20), IMAGE(0x245ca0)};
DEFINE_LIST(stage5_01_set_379, 1) = {IMAGE(0x14b700)};
DEFINE_LIST(stage5_01_set_380, 3) = {IMAGE(0x256aa0), IMAGE(0x149980),
                                     IMAGE(0x258820)};
DEFINE_LIST(stage5_01_set_381, 5) = {
    IMAGE(0x256aa0), IMAGE(0x149980), IMAGE(0x25e5a0),
    IMAGE(0x258820), IMAGE(0x264320),
};
DEFINE_LIST(stage5_01_set_382, 3) = {IMAGE(0x149980), IMAGE(0x264320),
                                     IMAGE(0x26a0a0)};
DEFINE_LIST(stage5_01_set_383, 2) = {IMAGE(0x149980), IMAGE(0x258820)};
DEFINE_LIST(stage5_01_set_384, 4) = {
    IMAGE(0x149980),
    IMAGE(0x25e5a0),
    IMAGE(0x258820),
    IMAGE(0x264320),
};
DEFINE_LIST(stage5_01_set_385, 2) = {IMAGE(0x26a0a0), IMAGE(0x26fe20)};
DEFINE_LIST(stage5_01_set_386, 2) = {IMAGE(0x275ba0), IMAGE(0x27b920)};
DEFINE_LIST(stage5_01_set_387, 5) = {
    IMAGE(0x256aa0), IMAGE(0x149980), IMAGE(0x25e5a0),
    IMAGE(0x258820), IMAGE(0x264320),
};
DEFINE_LIST(stage5_01_set_388, 2) = {IMAGE(0x264320), IMAGE(0x26fe20)};
DEFINE_LIST(stage5_01_set_389, 3) = {IMAGE(0x256aa0), IMAGE(0x149980),
                                     IMAGE(0x258820)};
DEFINE_LIST(stage5_01_set_390, 2) = {IMAGE(0x27d6a0), IMAGE(0x27b920)};
DEFINE_LIST(stage5_01_set_391, 2) = {IMAGE(0x283420), IMAGE(0x27b920)};
DEFINE_LIST(stage5_01_set_392, 2) = {IMAGE(0x283420), IMAGE(0x27b920)};
DEFINE_LIST(stage5_01_set_393, 3) = {IMAGE(0x264320), IMAGE(0x26a0a0),
                                     IMAGE(0x26fe20)};
DEFINE_LIST(stage5_01_set_394, 3) = {IMAGE(0x264320), IMAGE(0x26a0a0),
                                     IMAGE(0x2891a0)};
DEFINE_LIST(stage5_01_set_395, 2) = {IMAGE(0x27d6a0), IMAGE(0x27b920)};
DEFINE_LIST(stage5_01_set_396, 2) = {IMAGE(0x27d6a0), IMAGE(0x27b920)};
DEFINE_LIST(stage5_01_set_397, 3) = {IMAGE(0x26a0a0), IMAGE(0x26fe20),
                                     IMAGE(0x2891a0)};
DEFINE_LIST(stage5_01_set_398, 4) = {
    IMAGE(0x28ef20),
    IMAGE(0x264320),
    IMAGE(0x26a0a0),
    IMAGE(0x2891a0),
};
DEFINE_LIST(stage5_01_set_399, 2) = {IMAGE(0x26a0a0), IMAGE(0x26fe20)};
DEFINE_LIST(stage5_01_set_400, 3) = {IMAGE(0x27d6a0), IMAGE(0x275ba0),
                                     IMAGE(0x27b920)};
DEFINE_LIST(stage5_01_set_401, 2) = {IMAGE(0x27d6a0), IMAGE(0x27b920)};
DEFINE_LIST(stage5_01_set_402, 2) = {IMAGE(0x264320), IMAGE(0x26fe20)};
DEFINE_LIST(stage5_01_set_403, 2) = {IMAGE(0x26a0a0), IMAGE(0x26fe20)};
DEFINE_LIST(stage5_01_set_404, 1) = {IMAGE(0x294ca0)};
DEFINE_LIST(stage5_01_set_405, 1) = {IMAGE(0x29aa20)};
DEFINE_LIST(stage5_01_set_406, 1) = {IMAGE(0x29c7a0)};
DEFINE_LIST(stage5_01_set_407, 1) = {IMAGE(0x294ca0)};
DEFINE_LIST(stage5_01_set_408, 1) = {IMAGE(0x245ca0)};
DEFINE_LIST(stage5_01_set_409, 1) = {IMAGE(0x245ca0)};
DEFINE_LIST(stage5_01_set_410, 1) = {IMAGE(0x245ca0)};
DEFINE_LIST(stage5_01_set_411, 1) = {IMAGE(0x294ca0)};
DEFINE_LIST(stage5_01_set_412, 3) = {IMAGE(0x243f20), IMAGE(0x245ca0),
                                     IMAGE(0x294ca0)};
DEFINE_LIST(stage5_01_set_413, 3) = {IMAGE(0x243f20), IMAGE(0x245ca0),
                                     IMAGE(0x294ca0)};
DEFINE_LIST(stage5_01_set_414, 3) = {IMAGE(0x243f20), IMAGE(0x245ca0),
                                     IMAGE(0x294ca0)};
DEFINE_LIST(stage5_01_set_415, 3) = {IMAGE(0x14b700), IMAGE(0x2a2520),
                                     IMAGE(0x294ca0)};
DEFINE_LIST(stage5_01_set_416, 1) = {IMAGE(0x2a2520)};
DEFINE_LIST(stage5_01_set_417, 8) = {
    IMAGE(0x2a32a0), IMAGE(0x2a5020), IMAGE(0x1f79a0), IMAGE(0x2a6da0),
    IMAGE(0x2a8b20), IMAGE(0x2ae8a0), IMAGE(0x2af620), IMAGE(0x249b20),
};
DEFINE_LIST(stage5_01_set_418, 3) = {IMAGE(0x256aa0), IMAGE(0x149980),
                                     IMAGE(0x258820)};
DEFINE_LIST(stage5_01_set_419, 8) = {
    IMAGE(0x2a32a0), IMAGE(0x2a5020), IMAGE(0x1f79a0), IMAGE(0x2a6da0),
    IMAGE(0x2a8b20), IMAGE(0x2ae8a0), IMAGE(0x2af620), IMAGE(0x249b20),
};
DEFINE_LIST(stage5_01_set_420, 3) = {IMAGE(0x256aa0), IMAGE(0x149980),
                                     IMAGE(0x258820)};
DEFINE_LIST(stage5_01_set_421, 2) = {IMAGE(0x1f5c20), IMAGE(0x21d5a0)};
DEFINE_LIST(stage5_01_set_422, 2) = {IMAGE(0x1f5c20), IMAGE(0x21d5a0)};
DEFINE_LIST(stage5_01_set_423, 2) = {IMAGE(0x1f5c20), IMAGE(0x21d5a0)};
DEFINE_LIST(stage5_01_set_424, 2) = {IMAGE(0x1f5c20), IMAGE(0x21d5a0)};
DEFINE_LIST(stage5_01_set_425, 2) = {IMAGE(0x1f5c20), IMAGE(0x21d5a0)};
DEFINE_LIST(stage5_01_set_426, 1) = {IMAGE(0x2b03a0)};
DEFINE_LIST(stage5_01_set_427, 1) = {IMAGE(0x2b03a0)};
DEFINE_LIST(stage5_01_set_428, 2) = {IMAGE(0x093f00), IMAGE(0x2b1120)};
DEFINE_LIST(stage5_01_set_429, 2) = {IMAGE(0x093f00), IMAGE(0x2b1120)};
DEFINE_LIST(stage5_01_set_430, 2) = {IMAGE(0x2b6ea0), IMAGE(0x256aa0)};
DEFINE_LIST(stage5_01_set_431, 2) = {IMAGE(0x2b6ea0), IMAGE(0x256aa0)};
DEFINE_LIST(stage5_01_set_432, 2) = {IMAGE(0x2b6ea0), IMAGE(0x256aa0)};
DEFINE_LIST(stage5_01_set_433, 2) = {IMAGE(0x2b6ea0), IMAGE(0x256aa0)};
DEFINE_LIST(stage5_01_set_434, 2) = {IMAGE(0x2b6ea0), IMAGE(0x256aa0)};
DEFINE_LIST(stage5_01_set_435, 3) = {IMAGE(0x1f79a0), IMAGE(0x2b8c20),
                                     IMAGE(0x2ba9a0)};
DEFINE_LIST(stage5_01_set_436, 3) = {IMAGE(0x1f79a0), IMAGE(0x2b8c20),
                                     IMAGE(0x2ba9a0)};
DEFINE_LIST(stage5_01_set_437, 3) = {IMAGE(0x1f79a0), IMAGE(0x2b8c20),
                                     IMAGE(0x2ba9a0)};
DEFINE_LIST(stage5_01_set_438, 3) = {IMAGE(0x1f79a0), IMAGE(0x2b8c20),
                                     IMAGE(0x2ba9a0)};
DEFINE_LIST(stage5_01_set_439, 1) = {IMAGE(0x2bb720)};
DEFINE_LIST(stage5_01_set_440, 1) = {IMAGE(0x2bb720)};
DEFINE_LIST(stage5_01_set_441, 1) = {IMAGE(0x2bb720)};
DEFINE_LIST(stage5_01_set_442, 1) = {IMAGE(0x2bb720)};
DEFINE_LIST(stage5_01_set_443, 1) = {IMAGE(0x2d14a0)};
DEFINE_LIST(stage5_01_set_444, 1) = {IMAGE(0x2d7220)};
DEFINE_LIST(stage5_01_set_445, 1) = {IMAGE(0x2d14a0)};
DEFINE_LIST(stage5_01_set_446, 1) = {IMAGE(0x2d14a0)};
DEFINE_LIST(stage5_01_set_447, 1) = {IMAGE(0x2d7220)};
DEFINE_LIST(stage5_01_set_448, 8) = {
    IMAGE(0x2a32a0), IMAGE(0x2a5020), IMAGE(0x1f79a0), IMAGE(0x2a6da0),
    IMAGE(0x2a8b20), IMAGE(0x2ae8a0), IMAGE(0x2af620), IMAGE(0x249b20),
};
DEFINE_LIST(stage5_01_set_449, 1) = {IMAGE(0x2dcfa0)};
DEFINE_LIST(stage5_01_set_450, 1) = {IMAGE(0x2ded20)};
DEFINE_LIST(stage5_01_set_451, 1) = {IMAGE(0x2ded20)};
DEFINE_LIST(stage5_01_set_452, 1) = {IMAGE(0x2e0aa0)};
DEFINE_LIST(stage5_01_set_453, 1) = {IMAGE(0x2e2820)};
DEFINE_LIST(stage5_01_set_454, 1) = {IMAGE(0x2e45a0)};
DEFINE_LIST(stage5_01_set_455, 1) = {IMAGE(0x2e45a0)};
DEFINE_LIST(stage5_01_set_456, 1) = {IMAGE(0x2e5dc0)};
DEFINE_LIST(stage5_01_set_457, 1) = {IMAGE(0x2ea5e0)};
DEFINE_LIST(stage5_01_set_458, 3) = {IMAGE(0x243f20), IMAGE(0x249b20),
                                     IMAGE(0x245ca0)};
DEFINE_LIST(stage5_01_set_459, 3) = {IMAGE(0x243f20), IMAGE(0x249b20),
                                     IMAGE(0x245ca0)};
DEFINE_LIST(stage5_01_set_460, 3) = {IMAGE(0x243f20), IMAGE(0x249b20),
                                     IMAGE(0x245ca0)};
DEFINE_LIST(stage5_01_set_461, 1) = {IMAGE(0x14b700)};
/* the trains' list (stages/bantam/motion.c) */
DEFINE_LIST(stage5_01_set_462, 2) = {IMAGE(0x2f0360), IMAGE(0x2f60e0)};

#define BIND(id) BIND_LIST(stage5_01_set_##id)

TextureBinding stage5_01_textures[] = {
    BIND(000), BIND(001), BIND(002), BIND(003), BIND(004), BIND(005), BIND(006),
    BIND(007), BIND(008), BIND(009), BIND(010), BIND(011), BIND(012), BIND(013),
    BIND(014), BIND(015), BIND(016), BIND(017), BIND(018), BIND(019), BIND(020),
    BIND(021), BIND(022), BIND(023), BIND(024), BIND(025), BIND(026), BIND(027),
    BIND(028), BIND(029), BIND(030), BIND(031), BIND(032), BIND(033), BIND(034),
    BIND(035), BIND(036), BIND(037), BIND(038), BIND(039), BIND(040), BIND(041),
    BIND(042), BIND(043), BIND(044), BIND(045), BIND(046), BIND(047), BIND(048),
    BIND(049), BIND(050), BIND(051), BIND(052), BIND(053), BIND(054), BIND(055),
    BIND(056), BIND(057), BIND(058), BIND(059), BIND(060), BIND(061), BIND(062),
    BIND(063), BIND(064), BIND(065), BIND(066), BIND(067), BIND(068), BIND(069),
    BIND(070), BIND(071), BIND(072), BIND(073), BIND(074), BIND(075), BIND(076),
    BIND(077), BIND(078), BIND(079), BIND(080), BIND(081), BIND(082), BIND(083),
    BIND(084), BIND(085), BIND(086), BIND(087), BIND(088), BIND(089), BIND(090),
    BIND(091), BIND(092), BIND(093), BIND(094), BIND(095), BIND(096), BIND(097),
    BIND(098), BIND(099), BIND(100), BIND(101), BIND(102), BIND(103), BIND(104),
    BIND(105), BIND(106), BIND(107), BIND(108), BIND(109), BIND(110), BIND(111),
    BIND(112), BIND(113), BIND(114), BIND(115), BIND(116), BIND(117), BIND(118),
    BIND(119), BIND(120), BIND(121), BIND(122), BIND(123), BIND(124), BIND(125),
    BIND(126), BIND(127), BIND(128), BIND(129), BIND(130), BIND(131), BIND(132),
    BIND(133), BIND(134), BIND(135), BIND(136), BIND(137), BIND(138), BIND(139),
    BIND(140), BIND(141), BIND(142), BIND(143), BIND(144), BIND(145), BIND(146),
    BIND(147), BIND(148), BIND(149), BIND(150), BIND(151), BIND(152), BIND(153),
    BIND(154), BIND(155), BIND(156), BIND(157), BIND(158), BIND(159), BIND(160),
    BIND(161), BIND(162), BIND(163), BIND(164), BIND(165), BIND(166), BIND(167),
    BIND(168), BIND(169), BIND(170), BIND(171), BIND(172), BIND(173), BIND(174),
    BIND(175), BIND(176), BIND(177), BIND(178), BIND(179), BIND(180), BIND(181),
    BIND(182), BIND(183), BIND(184), BIND(185), BIND(186), BIND(187), BIND(188),
    BIND(189), BIND(190), BIND(191), BIND(192), BIND(193), BIND(194), BIND(195),
    BIND(196), BIND(197), BIND(198), BIND(199), BIND(200), BIND(201), BIND(202),
    BIND(203), BIND(204), BIND(205), BIND(206), BIND(207), BIND(208), BIND(209),
    BIND(210), BIND(211), BIND(212), BIND(213), BIND(214), BIND(215), BIND(216),
    BIND(217), BIND(218), BIND(219), BIND(220), BIND(221), BIND(222), BIND(223),
    BIND(224), BIND(225), BIND(226), BIND(227), BIND(228), BIND(229), BIND(230),
    BIND(231), BIND(232), BIND(233), BIND(234), BIND(235), BIND(236), BIND(237),
    BIND(238), BIND(239), BIND(240), BIND(241), BIND(242), BIND(243), BIND(244),
    BIND(245), BIND(246), BIND(247), BIND(248), BIND(249), BIND(250), BIND(251),
    BIND(252), BIND(253), BIND(254), BIND(255), BIND(256), BIND(257), BIND(258),
    BIND(259), BIND(260), BIND(261), BIND(262), BIND(263), BIND(264), BIND(265),
    BIND(266), BIND(267), BIND(268), BIND(269), BIND(270), BIND(271), BIND(272),
    BIND(273), BIND(274), BIND(275), BIND(276), BIND(277), BIND(278), BIND(279),
    BIND(280), BIND(281), BIND(282), BIND(283), BIND(284), BIND(285), BIND(286),
    BIND(287), BIND(288), BIND(289), BIND(290), BIND(291), BIND(292), BIND(293),
    BIND(294), BIND(295), BIND(296), BIND(297), BIND(298), BIND(299), BIND(300),
    BIND(301), BIND(302), BIND(303), BIND(304), BIND(305), BIND(306), BIND(307),
    BIND(308), BIND(309), BIND(310), BIND(311), BIND(312), BIND(313), BIND(314),
    BIND(315), BIND(316), BIND(317), BIND(318), BIND(319), BIND(320), BIND(321),
    BIND(322), BIND(323), BIND(324), BIND(325), BIND(326), BIND(327), BIND(328),
    BIND(329), BIND(330), BIND(331), BIND(332), BIND(333), BIND(334), BIND(335),
    BIND(336), BIND(337), BIND(338), BIND(339), BIND(340), BIND(341), BIND(342),
    BIND(343), BIND(344), BIND(345), BIND(346), BIND(347), BIND(348), BIND(349),
    BIND(350), BIND(351), BIND(352), BIND(353), BIND(354), BIND(355), BIND(356),
    BIND(357), BIND(358), BIND(359), BIND(360), BIND(361), BIND(362), BIND(363),
    BIND(364), BIND(365), BIND(366), BIND(367), BIND(368), BIND(369), BIND(370),
    BIND(371), BIND(372), BIND(373), BIND(374), BIND(375), BIND(376), BIND(377),
    BIND(378), BIND(379), BIND(380), BIND(381), BIND(382), BIND(383), BIND(384),
    BIND(385), BIND(386), BIND(387), BIND(388), BIND(389), BIND(390), BIND(391),
    BIND(392), BIND(393), BIND(394), BIND(395), BIND(396), BIND(397), BIND(398),
    BIND(399), BIND(400), BIND(401), BIND(402), BIND(403), BIND(404), BIND(405),
    BIND(406), BIND(407), BIND(408), BIND(409), BIND(410), BIND(411), BIND(412),
    BIND(413), BIND(414), BIND(415), BIND(416), BIND(417), BIND(418), BIND(419),
    BIND(420), BIND(421), BIND(422), BIND(423), BIND(424), BIND(425), BIND(426),
    BIND(427), BIND(428), BIND(429), BIND(430), BIND(431), BIND(432), BIND(433),
    BIND(434), BIND(435), BIND(436), BIND(437), BIND(438), BIND(439), BIND(440),
    BIND(441), BIND(442), BIND(443), BIND(444), BIND(445), BIND(446), BIND(447),
    BIND(448), BIND(449), BIND(450), BIND(451), BIND(452), BIND(453), BIND(454),
    BIND(455), BIND(456), BIND(457), BIND(458), BIND(459), BIND(460), BIND(461),
    BIND(462), {0, 0}};

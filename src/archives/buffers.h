#ifndef JGR_ARCHIVES_BUFFERS_H
#define JGR_ARCHIVES_BUFFERS_H

/* all but config_buffer are areas of RAM at fixed addresses, which the symbol
 * tables give. each starts at or above HEAP_LIMIT (system/init.c). none
 * has a declared size, and event_buffer and markedit_buffer are one address.
 * archive members are read straight into most of them and used there.
 * config_buffer is an array the program defines */
extern unsigned char stage_buffer[], option_buffer[], save_buffer[];
extern unsigned char enemy_buffer[], markedit_buffer[], demo_buffer[];
extern unsigned char enemy_shared_buffer[], player_effect_buffer[];
extern unsigned char game_buffer[], tutorial_buffer[], config_buffer[];
extern unsigned char event_buffer[], vmu_program[];

/* stage_buffer's address */
#define STAGE_BUFFER_ADDRESS 0x8cb00000U

/* the four skater slots, which PLAYER_PAIR (read_list.h) reads into. a slot
 * holds a PlayerTextureFile at its start, and a PlayerFile PLAYER_MODEL_OFFSET
 * bytes in. PLAYER_EFFECT_TEXTURES is the address of the EffectTextureFile,
 * 0x1000 below player_effect_buffer */
#define PLAYER_SLOT_0 demo_buffer
#define PLAYER_SLOT_1 enemy_buffer
#define PLAYER_SLOT_2 ((unsigned char *)0x8cbe0000)
#define PLAYER_SLOT_3 ((unsigned char *)0x8cce0000)
#define PLAYER_MODEL_OFFSET 0x1000
#define PLAYER_EFFECT_TEXTURES 0x8c8e0000

#define STAGE_ENEMY_BUFFER 0x8cad0000
#define ZONE_TEXTURE_BUFFER 0x8cda0000
#define MISSION_DATA_BUFFER 0x8cde0000
#define MISSION_SET_BUFFER 0x8cde6000
#define LOADING_BUFFER 0x8cf70000

/* the pixels of the textures of capture lists C, B and A. prepare_transition
 * makes each list of a square, or of a strip and the tile that the strips
 * share. reads of GRF members fill them (requests.c) */
#define CAPTURE_SQUARE_C option_buffer
#define CAPTURE_SQUARE_B 0x8cf20000
#define CAPTURE_SQUARE_A 0x8cf40000
#define CAPTURE_RECT_C 0x8cf80000
#define CAPTURE_RECT_B 0x8cfa0000
#define CAPTURE_RECT_A 0x8cfb0000
#define CAPTURE_TILE_BUFFER 0x8cfb8000

#endif

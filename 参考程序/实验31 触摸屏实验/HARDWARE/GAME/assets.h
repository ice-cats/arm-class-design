#ifndef __ASSETS_H
#define __ASSETS_H

#include "sys.h"

#define SPRITE_TRANSPARENT  0xF81F
#define TILE_SIZE           16
#define SPR_W               16
#define SPR_H               16
#define FLAG_W              16
#define FLAG_H              32

extern const u16 spr_mario_stand_r[SPR_W * SPR_H];
extern const u16 spr_mario_walk_r1[SPR_W * SPR_H];
extern const u16 spr_mario_walk_r2[SPR_W * SPR_H];
extern const u16 spr_mario_jump_r[SPR_W * SPR_H];
extern const u16 spr_mario_stand_l[SPR_W * SPR_H];
extern const u16 spr_mario_walk_l1[SPR_W * SPR_H];
extern const u16 spr_mario_walk_l2[SPR_W * SPR_H];
extern const u16 spr_mario_jump_l[SPR_W * SPR_H];
extern const u16 spr_ground[TILE_SIZE * TILE_SIZE];
extern const u16 spr_brick[TILE_SIZE * TILE_SIZE];
extern const u16 spr_qblock[TILE_SIZE * TILE_SIZE];
extern const u16 spr_used_block[TILE_SIZE * TILE_SIZE];
extern const u16 spr_sky[TILE_SIZE * TILE_SIZE];
extern const u16 spr_coin_1[TILE_SIZE * TILE_SIZE];
extern const u16 spr_coin_2[TILE_SIZE * TILE_SIZE];
extern const u16 spr_coin_3[TILE_SIZE * TILE_SIZE];
extern const u16 spr_flag[FLAG_W * FLAG_H];

#endif

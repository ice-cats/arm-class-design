#ifndef __MAP_H
#define __MAP_H

#include "sys.h"

#define MAP_WIDTH_PX   1200
#define MAP_HEIGHT_PX  480
#define MAP_COLS       75
#define MAP_ROWS       30

#define TILE_EMPTY     0
#define TILE_GROUND    1
#define TILE_BRICK     2
#define TILE_QBLOCK    3
#define TILE_USED      4
#define MAX_COINS      30
#define GOAL_X         (MAP_WIDTH_PX - 128)

typedef struct {
    s16 x;
    s16 y;
    u8 active;
    u8 frame;
} CoinObj;

typedef struct {
    s16 x;
    s16 y;
    u8 active;
    u8 timer;
} PopupCoin;

u8 Map_GetTile(u16 col, u16 row);
void Map_SetLevel(u8 level);
u8 Map_GetLevel(void);
CoinObj* Map_GetCoins(void);
PopupCoin* Map_GetPopupCoin(void);
u16 Map_GetCoinCount(void);
void Map_Reset(void);
void Map_UpdateCoins(void);
u8 Map_BumpBlock(u16 col, u16 row);
u8 Map_GetBlockCoinTotal(void);

#endif

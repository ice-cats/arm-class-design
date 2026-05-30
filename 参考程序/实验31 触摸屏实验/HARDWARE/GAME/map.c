#include "map.h"
#include "assets.h"

typedef struct {
    u16 col;
    u16 row;
    u16 width;
} PlatformDef;

typedef struct {
    u16 col;
    u16 row;
    u8 type;
    u8 used;
} BlockObj;

#define LEVEL_COUNT      2
#define PLATFORM_COUNT   10
#define BLOCK_COUNT      16
#define COIN_COUNT       14

static const PlatformDef level_platforms[LEVEL_COUNT][PLATFORM_COUNT] = {
    {
        {20, 21, 1}, {22, 21, 1}, {24, 21, 1},
        {36, 22, 4}, {48, 21, 6}, {62, 22, 4},
        {0, 0, 0}, {0, 0, 0}, {0, 0, 0}, {0, 0, 0}
    },
    {
        {14, 21, 4}, {28, 20, 3}, {40, 21, 5},
        {52, 19, 4}, {62, 21, 3}, {67, 20, 3},
        {0, 0, 0}, {0, 0, 0}, {0, 0, 0}, {0, 0, 0}
    }
};

static const BlockObj level_blocks_init[LEVEL_COUNT][BLOCK_COUNT] = {
    {
        {20, 21, TILE_QBLOCK, 0}, {22, 21, TILE_BRICK, 0},
        {23, 18, TILE_QBLOCK, 0}, {24, 21, TILE_QBLOCK, 0},
        {48, 21, TILE_BRICK, 0},  {49, 21, TILE_QBLOCK, 0},
        {50, 21, TILE_BRICK, 0},  {51, 21, TILE_BRICK, 0},
        {52, 21, TILE_QBLOCK, 0}, {53, 21, TILE_BRICK, 0},
        {0, 0, 0, 0}, {0, 0, 0, 0}, {0, 0, 0, 0},
        {0, 0, 0, 0}, {0, 0, 0, 0}, {0, 0, 0, 0}
    },
    {
        {15, 17, TILE_QBLOCK, 0}, {16, 21, TILE_BRICK, 0},
        {17, 21, TILE_QBLOCK, 0}, {29, 20, TILE_QBLOCK, 0},
        {41, 21, TILE_BRICK, 0},  {42, 21, TILE_QBLOCK, 0},
        {43, 21, TILE_BRICK, 0},  {53, 19, TILE_QBLOCK, 0},
        {63, 21, TILE_BRICK, 0},  {68, 20, TILE_QBLOCK, 0},
        {0, 0, 0, 0}, {0, 0, 0, 0}, {0, 0, 0, 0},
        {0, 0, 0, 0}, {0, 0, 0, 0}, {0, 0, 0, 0}
    }
};

static const s16 level_coin_x[LEVEL_COUNT][COIN_COUNT] = {
    {96, 160, 224, 288, 368, 432, 576, 640, 704, 808, 872, 944, 1016, 1088},
    {80, 144, 240, 336, 456, 520, 616, 696, 760, 824, 888, 952, 1016, 1080}
};

static const s16 level_coin_y[LEVEL_COUNT][COIN_COUNT] = {
    {320, 320, 320, 320, 304, 304, 288, 288, 304, 320, 304, 304, 320, 320},
    {320, 304, 288, 304, 288, 288, 272, 288, 304, 288, 304, 288, 320, 320}
};

static CoinObj coins[MAX_COINS];
static PopupCoin popup_coin;
static BlockObj blocks[BLOCK_COUNT];
static u16 anim_counter;
static u8 current_level = 0;

static u8 is_gap_col(u16 col)
{
    if (current_level == 0)
    {
        return ((col >= 25 && col <= 26) ||
                (col >= 56 && col <= 58)) ? 1 : 0;
    }
    return ((col >= 22 && col <= 24) ||
            (col >= 47 && col <= 49)) ? 1 : 0;
}

void Map_SetLevel(u8 level)
{
    if (level >= LEVEL_COUNT)
    {
        level = 0;
    }
    current_level = level;
    Map_Reset();
}

u8 Map_GetLevel(void)
{
    return current_level;
}

u8 Map_GetTile(u16 col, u16 row)
{
    u8 i;
    const PlatformDef* platforms;

    if (col >= MAP_COLS || row >= MAP_ROWS)
    {
        return TILE_EMPTY;
    }

    for (i = 0; i < BLOCK_COUNT; i++)
    {
        if (blocks[i].type == 0)
        {
            continue;
        }
        if (row == blocks[i].row && col == blocks[i].col)
        {
            if (blocks[i].type == TILE_QBLOCK && blocks[i].used)
            {
                return TILE_USED;
            }
            return blocks[i].type;
        }
    }

    platforms = level_platforms[current_level];
    for (i = 0; i < PLATFORM_COUNT; i++)
    {
        if (platforms[i].width == 0)
        {
            continue;
        }
        if (row == platforms[i].row &&
            col >= platforms[i].col &&
            col < platforms[i].col + platforms[i].width)
        {
            return TILE_GROUND;
        }
    }

    if (row >= 24 && !is_gap_col(col))
    {
        return TILE_GROUND;
    }

    return TILE_EMPTY;
}

CoinObj* Map_GetCoins(void)
{
    return coins;
}

PopupCoin* Map_GetPopupCoin(void)
{
    return &popup_coin;
}

u16 Map_GetCoinCount(void)
{
    return COIN_COUNT;
}

void Map_Reset(void)
{
    u16 i;

    for (i = 0; i < COIN_COUNT; i++)
    {
        coins[i].x = level_coin_x[current_level][i];
        coins[i].y = level_coin_y[current_level][i];
        coins[i].active = 1;
        coins[i].frame = 0;
    }

    for (i = 0; i < BLOCK_COUNT; i++)
    {
        blocks[i] = level_blocks_init[current_level][i];
    }

    popup_coin.active = 0;
    popup_coin.timer = 0;
    popup_coin.x = 0;
    popup_coin.y = 0;

    anim_counter = 0;
}

void Map_UpdateCoins(void)
{
    u16 i;

    anim_counter++;
    if (anim_counter >= 10)
    {
        anim_counter = 0;
        for (i = 0; i < COIN_COUNT; i++)
        {
            if (coins[i].active)
            {
                coins[i].frame++;
                if (coins[i].frame >= 3)
                {
                    coins[i].frame = 0;
                }
            }
        }
    }

    if (popup_coin.active)
    {
        popup_coin.timer++;
        if (popup_coin.timer < 12)
        {
            popup_coin.y -= 2;
        }
        else if (popup_coin.timer < 48)
        {
            popup_coin.y += 1;
        }
        else
        {
            popup_coin.active = 0;
        }
    }
}

u8 Map_BumpBlock(u16 col, u16 row)
{
    u16 i;

    for (i = 0; i < BLOCK_COUNT; i++)
    {
        if (blocks[i].type == 0)
        {
            continue;
        }
        if (blocks[i].col == col && blocks[i].row == row)
        {
            if (blocks[i].type == TILE_QBLOCK && !blocks[i].used)
            {
                blocks[i].used = 1;
                popup_coin.x = (s16)(col * TILE_SIZE);
                popup_coin.y = (s16)((row - 2) * TILE_SIZE);
                popup_coin.timer = 0;
                popup_coin.active = 1;
                return 1;
            }
            return 0;
        }
    }

    return 0;
}

u8 Map_GetBlockCoinTotal(void)
{
    return 10;
}

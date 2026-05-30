/**
 * map.h — 地图数据模块
 *
 * 定义游戏地图的 tile 二维数组，管理金币对象数组，
 * 提供地图查询接口。
 *
 * 地图布局：150 列 x 30 行 (2400x480 像素, 16px/tile)
 *   - 底部 2 行为地面（有缺口形成坑）
 *   - 中部有浮空平台
 *   - 金币分布在平台上方和跳跃路径上
 *   - 终点旗帜在最右侧
 */

#ifndef __MAP_H
#define __MAP_H

#include "sys.h"

/* 地图像素尺寸 */
#define MAP_WIDTH_PX   2400   /* 3 屏宽 */
#define MAP_HEIGHT_PX  480    /* 屏幕高度 */
#define MAP_COLS       150    /* 2400/16 */
#define MAP_ROWS       30     /* 480/16 */

/* Tile 类型 */
#define TILE_EMPTY  0
#define TILE_GROUND 1

/* 最大金币数 */
#define MAX_COINS   30

/* 金币对象 */
typedef struct {
    s16 x;     /* 世界坐标 x（像素） */
    s16 y;     /* 世界坐标 y（像素） */
    u8  active; /* 1=存在, 0=已收集 */
    u8  frame;  /* 动画帧 0/1/2 */
} CoinObj;

/* 终点 X */
#define GOAL_X  (MAP_WIDTH_PX - 48)

/**
 * Map_GetTile — 获取指定 tile 坐标处的 tile 类型
 * col: 列号 [0, MAP_COLS-1]
 * row: 行号 [0, MAP_ROWS-1]
 * 返回: TILE_EMPTY 或 TILE_GROUND
 */
u8 Map_GetTile(u16 col, u16 row);

/**
 * Map_GetCoins — 获取金币数组指针
 * 返回: 指向 coins 数组的指针
 */
CoinObj* Map_GetCoins(void);

/**
 * Map_GetCoinCount — 获取金币总数
 * 返回: MAX_COINS
 */
u16 Map_GetCoinCount(void);

/**
 * Map_Reset — 重置地图状态
 * 将所有金币恢复为 active 状态并重新初始化动画帧。
 * 游戏重新开始时调用。
 */
void Map_Reset(void);

/**
 * Map_UpdateCoins — 更新金币动画帧
 * 用简单计数器切换动画帧 (0->1->2->0...)。
 * 每帧调用一次。
 */
void Map_UpdateCoins(void);

#endif

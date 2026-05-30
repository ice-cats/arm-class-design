/**
 * render.h — 渲染模块接口
 *
 * 负责所有屏幕绘制操作，包括 sprite 绘制（带透明色）、
 * 地图 tile 绘制、UI 文字绘制、虚拟按键绘制。
 *
 * 依赖：assets.h（sprite 数据）、map.h（地图/金币数据）、physics.h（角色状态）
 *
 * 编译器兼容性：Keil ARMCC V5
 */

#ifndef __RENDER_H
#define __RENDER_H

#include "sys.h"
#include "physics.h"

/* ============================================================
 * 摄像机
 * ============================================================ */
typedef struct {
    s16 x;        /* 世界 x 坐标（像素） */
    s16 y;        /* 固定为 0（不做纵向滚动） */
    u16 view_w;   /* 视口宽度 = 800 */
    u16 view_h;   /* 视口高度 = 480 */
} Camera;

/* ============================================================
 * 渲染接口
 * ============================================================ */

/** 初始化摄像机 */
void Render_InitCamera(Camera* cam);

/** 更新摄像机位置，使其跟随角色（仅横向，居中角色） */
void Render_UpdateCamera(Camera* cam, Player* p);

/** 清屏（用天蓝色 0x87FF 填充整个帧缓冲） */
void Render_Clear(void);

/** 绘制可见范围内的地图 tile */
void Render_Map(Camera* cam);

/** 绘制金币（带动画帧切换） */
void Render_Coins(Camera* cam);

/** 绘制终点旗帜 */
void Render_Flag(Camera* cam);

/** 绘制角色 sprite（根据状态和朝向选择对应 sprite） */
void Render_Player(Camera* cam, Player* p);

/** 绘制虚拟按键（固定在屏幕底部） */
void Render_VirtualButtons(void);

/** 绘制 HUD：金币计数 */
void Render_HUD(u16 coins, u16 total);

/** 绘制开始界面 */
void Render_StartScreen(void);

/** 绘制胜利界面 */
void Render_WinScreen(u16 coins, u16 total);

/** 绘制失败界面 */
void Render_GameOverScreen(void);

/* ============================================================
 * 核心绘制函数
 * ============================================================ */

/**
 * Render_DrawSprite — 绘制带透明色的 sprite
 * dx, dy: 屏幕左上角坐标
 * w, h: sprite 宽高
 * src: RGB565 像素数据
 */
void Render_DrawSprite(s16 dx, s16 dy, u16 w, u16 h, const u16* src);

/**
 * Render_DrawSpriteFlipH — 绘制水平翻转的 sprite
 * dx, dy: 屏幕左上角坐标
 * w, h: sprite 宽高
 * src: RGB565 像素数据（原图，绘制时逐行水平镜像）
 */
void Render_DrawSpriteFlipH(s16 dx, s16 dy, u16 w, u16 h, const u16* src);

#endif /* __RENDER_H */

/**
 * render.c — 渲染模块实现
 *
 * 负责所有屏幕绘制操作：
 *   - Sprite 绘制（带透明色裁剪）
 *   - 地图 tile 绘制（摄像机视口裁剪）
 *   - 金币、旗帜、角色绘制
 *   - 虚拟按键、HUD 文字
 *   - 开始/胜利/失败界面
 *
 * 帧缓冲：RGB565 @ 0xC0000000，800x480
 * 编译器兼容性：Keil ARMCC V5（不使用 C99 循环内变量声明）
 */

#include "render.h"
#include "assets.h"
#include "map.h"
#include "lcd.h"

/* ============================================================
 * 帧缓冲定义
 * ============================================================ */
#define SCREEN_W  800
#define SCREEN_H  480
#define FB  ((volatile u16*)0xC0000000)

/* 天蓝色 RGB565: R=0x43, G=0xFF, B=0xFF -> 0x87FF */
#define SKY_COLOR  0x87FF

/* HUD 颜色 */
#define HUD_COLOR  WHITE
#define HUD_BG     BLACK

/* ============================================================
 * Render_InitCamera
 * ============================================================ */
void Render_InitCamera(Camera* cam)
{
    cam->x      = 0;
    cam->y      = 0;
    cam->view_w = SCREEN_W;
    cam->view_h = SCREEN_H;
}

/* ============================================================
 * Render_UpdateCamera
 *
 * 使摄像机水平居中跟随角色，限制在地图范围内。
 * 角色像素坐标 = player.x >> FP_SHIFT
 * ============================================================ */
void Render_UpdateCamera(Camera* cam, Player* p)
{
    s16 px;    /* 角色像素 x */
    s16 half;  /* 视口半宽 */

    px   = (s16)(p->x >> FP_SHIFT);
    half = (s16)(SCREEN_W / 2);

    cam->x = px - half;

    /* 限制摄像机在地图范围内 */
    if (cam->x < 0)
    {
        cam->x = 0;
    }
    if (cam->x > (s16)(MAP_WIDTH_PX - SCREEN_W))
    {
        cam->x = (s16)(MAP_WIDTH_PX - SCREEN_W);
    }
}

/* ============================================================
 * Render_Clear
 *
 * 用天蓝色填充整个帧缓冲
 * ============================================================ */
void Render_Clear(void)
{
    u16 row, col;

    for (row = 0; row < SCREEN_H; row++)
    {
        for (col = 0; col < SCREEN_W; col++)
        {
            FB[(u32)row * SCREEN_W + col] = SKY_COLOR;
        }
    }
}

/* ============================================================
 * Render_Map
 *
 * 绘制摄像机视口范围内的 tile。
 * 计算可见 tile 列/行范围，逐个绘制。
 * ============================================================ */
void Render_Map(Camera* cam)
{
    s16 start_col, end_col;
    s16 start_row, end_row;
    s16 col, row;
    s16 screen_x, screen_y;
    u8  tile;
    const u16* spr;

    /* 可见列范围 */
    start_col = cam->x / TILE_SIZE;
    end_col   = (cam->x + SCREEN_W) / TILE_SIZE;
    if (end_col >= MAP_COLS) end_col = MAP_COLS - 1;

    /* 可见行范围（固定 0 ~ MAP_ROWS-1） */
    start_row = 0;
    end_row   = MAP_ROWS - 1;

    for (row = start_row; row <= end_row; row++)
    {
        for (col = start_col; col <= end_col; col++)
        {
            screen_x = col * TILE_SIZE - cam->x;
            screen_y = row * TILE_SIZE;

            tile = Map_GetTile((u16)col, (u16)row);

            if (tile == TILE_GROUND)
            {
                spr = spr_ground;
            }
            else
            {
                spr = spr_sky;
            }

            Render_DrawSprite(screen_x, screen_y, TILE_SIZE, TILE_SIZE, spr);
        }
    }
}

/* ============================================================
 * Render_Coins
 *
 * 绘制 active 的金币，根据 frame 选择动画帧 sprite。
 * ============================================================ */
void Render_Coins(Camera* cam)
{
    CoinObj* coins;
    u16 count;
    u16 i;
    s16 screen_x, screen_y;
    const u16* spr;

    coins = Map_GetCoins();
    count = Map_GetCoinCount();

    for (i = 0; i < count; i++)
    {
        if (!coins[i].active) continue;

        screen_x = coins[i].x - cam->x;
        screen_y = coins[i].y;

        /* 选择动画帧 */
        if (coins[i].frame == 0)
            spr = spr_coin_1;
        else if (coins[i].frame == 1)
            spr = spr_coin_2;
        else
            spr = spr_coin_3;

        Render_DrawSprite(screen_x, screen_y, TILE_SIZE, TILE_SIZE, spr);
    }
}

/* ============================================================
 * Render_Flag
 *
 * 在 GOAL_X 位置绘制终点旗帜。
 * 旗帜底部对齐地面（row 27 顶部 = y=432，row 28 顶部 = y=448）
 * 旗帜 16x32，放在 y=416（顶部在 row 26 区域）
 * ============================================================ */
void Render_Flag(Camera* cam)
{
    s16 screen_x, screen_y;

    screen_x = GOAL_X - cam->x;
    screen_y = 480 - FLAG_H - TILE_SIZE;  /* 480 - 32 - 16 = 432 */

    Render_DrawSprite(screen_x, screen_y, FLAG_W, FLAG_H, spr_flag);
}

/* ============================================================
 * Render_Player
 *
 * 根据角色状态和朝向选择对应 sprite 绘制。
 *
 * sprite 选择逻辑：
 *   facing == FACING_LEFT  -> 使用 _l 系列 sprite
 *   facing == FACING_RIGHT -> 使用 _r 系列 sprite
 *
 *   state == STATE_JUMP/STATE_FALL -> jump sprite
 *   state == STATE_WALK            -> walk1/walk2 交替
 *   state == STATE_IDLE            -> stand sprite
 * ============================================================ */
void Render_Player(Camera* cam, Player* p)
{
    s16 screen_x, screen_y;
    s16 px, py;
    const u16* spr;

    /* 角色像素坐标 */
    px = (s16)(p->x >> FP_SHIFT);
    py = (s16)(p->y >> FP_SHIFT);

    /* 屏幕坐标 = 世界坐标 - 摄像机偏移 */
    screen_x = px - cam->x;
    screen_y = py;

    /* 选择 sprite */
    if (p->facing == FACING_LEFT)
    {
        /* 面朝左：使用预制的翻转 sprite */
        switch (p->state)
        {
        case STATE_JUMP:
        case STATE_FALL:
            spr = spr_mario_jump_l;
            break;
        case STATE_WALK:
            if (p->walk_frame == 0)
                spr = spr_mario_walk_l1;
            else
                spr = spr_mario_walk_l2;
            break;
        default: /* STATE_IDLE */
            spr = spr_mario_stand_l;
            break;
        }

        Render_DrawSprite(screen_x, screen_y, SPR_W, SPR_H, spr);
    }
    else
    {
        /* 面朝右：使用原始 sprite */
        switch (p->state)
        {
        case STATE_JUMP:
        case STATE_FALL:
            spr = spr_mario_jump_r;
            break;
        case STATE_WALK:
            if (p->walk_frame == 0)
                spr = spr_mario_walk_r1;
            else
                spr = spr_mario_walk_r2;
            break;
        default: /* STATE_IDLE */
            spr = spr_mario_stand_r;
            break;
        }

        Render_DrawSprite(screen_x, screen_y, SPR_W, SPR_H, spr);
    }
}

/* ============================================================
 * Render_VirtualButtons
 *
 * 在屏幕底部绘制三个半透明矩形虚拟按键。
 * 使用 LCD_Fill 绘制。
 *
 * 布局（与 input.h 定义一致）：
 *   左移: (20, 380) - (100, 460)  蓝色
 *   右移: (120, 380) - (200, 460) 绿色
 *   跳跃: (680, 380) - (780, 460) 红色
 * ============================================================ */
void Render_VirtualButtons(void)
{
    /* 左移按钮 — 蓝色 */
    LCD_Fill(20, 380, 100, 460, BLUE);

    /* 右移按钮 — 绿色 */
    LCD_Fill(120, 380, 200, 460, GREEN);

    /* 跳跃按钮 — 红色 */
    LCD_Fill(680, 380, 780, 460, RED);

    /* 按钮文字标签 */
    POINT_COLOR = WHITE;
    BACK_COLOR  = BLUE;
    LCD_ShowString(35, 410, 60, 24, 16, (u8*)"LEFT");

    BACK_COLOR  = GREEN;
    LCD_ShowString(135, 410, 60, 24, 16, (u8*)"RIGHT");

    BACK_COLOR  = RED;
    LCD_ShowString(700, 410, 60, 24, 16, (u8*)"JUMP");
}

/* ============================================================
 * Render_HUD
 *
 * 在左上角显示金币计数。
 * ============================================================ */
void Render_HUD(u16 coins, u16 total)
{
    POINT_COLOR = HUD_COLOR;
    BACK_COLOR  = HUD_BG;

    LCD_ShowString(10, 10, 200, 24, 16, (u8*)"COINS:");
    LCD_ShowNum(80, 10, coins, 3, 16);
    LCD_ShowString(110, 10, 20, 24, 16, (u8*)"/");
    LCD_ShowNum(125, 10, total, 3, 16);
}

/* ============================================================
 * Render_StartScreen
 *
 * 天蓝色背景 + 居中标题 + "TOUCH TO START"
 * ============================================================ */
void Render_StartScreen(void)
{
    /* 天蓝色背景 */
    LCD_Clear(SKY_COLOR);

    /* 标题 "MARIO LITE" — 大字体居中 */
    POINT_COLOR = RED;
    BACK_COLOR  = SKY_COLOR;
    LCD_ShowString(240, 150, 320, 40, 24, (u8*)"MARIO LITE");

    /* 副标题 "TOUCH TO START" */
    POINT_COLOR = WHITE;
    BACK_COLOR  = SKY_COLOR;
    LCD_ShowString(280, 250, 240, 24, 16, (u8*)"TOUCH TO START");
}

/* ============================================================
 * Render_WinScreen
 *
 * 绿色背景 + "YOU WIN!" + 金币统计
 * ============================================================ */
void Render_WinScreen(u16 coins, u16 total)
{
    /* 绿色背景 */
    LCD_Clear(GREEN);

    /* "YOU WIN!" */
    POINT_COLOR = WHITE;
    BACK_COLOR  = GREEN;
    LCD_ShowString(280, 150, 240, 40, 24, (u8*)"YOU WIN!");

    /* 金币统计 */
    POINT_COLOR = YELLOW;
    BACK_COLOR  = GREEN;
    LCD_ShowString(260, 230, 280, 24, 16, (u8*)"COINS COLLECTED:");
    LCD_ShowNum(430, 230, coins, 3, 16);
    LCD_ShowString(460, 230, 20, 24, 16, (u8*)"/");
    LCD_ShowNum(475, 230, total, 3, 16);

    /* 重新开始提示 */
    POINT_COLOR = WHITE;
    BACK_COLOR  = GREEN;
    LCD_ShowString(280, 320, 240, 24, 16, (u8*)"TOUCH TO RESTART");
}

/* ============================================================
 * Render_GameOverScreen
 *
 * 红色背景 + "GAME OVER" + "TOUCH TO RESTART"
 * ============================================================ */
void Render_GameOverScreen(void)
{
    /* 红色背景 */
    LCD_Clear(RED);

    /* "GAME OVER" */
    POINT_COLOR = WHITE;
    BACK_COLOR  = RED;
    LCD_ShowString(280, 180, 240, 40, 24, (u8*)"GAME OVER");

    /* 重新开始提示 */
    POINT_COLOR = YELLOW;
    BACK_COLOR  = RED;
    LCD_ShowString(260, 280, 280, 24, 16, (u8*)"TOUCH TO RESTART");
}

/* ============================================================
 * Render_DrawSprite
 *
 * 核心 sprite 绘制函数。
 * 将 src 像素数据绘制到帧缓冲 (dx, dy) 位置，
 * 跳过 SPRITE_TRANSPARENT 像素（透明色）。
 * 支持屏幕裁剪（负坐标或超出屏幕的像素跳过）。
 *
 * dx, dy: 屏幕左上角坐标（可为负数）
 * w, h: sprite 尺寸
 * src: RGB565 像素数据，行优先存储
 * ============================================================ */
void Render_DrawSprite(s16 dx, s16 dy, u16 w, u16 h, const u16* src)
{
    s16 row, col;
    s16 sx, sy;
    u16 pixel;

    for (row = 0; row < (s16)h; row++)
    {
        sy = dy + row;
        if (sy < 0 || sy >= SCREEN_H) continue;

        for (col = 0; col < (s16)w; col++)
        {
            sx = dx + col;
            if (sx < 0 || sx >= SCREEN_W) continue;

            pixel = src[row * w + col];
            if (pixel != SPRITE_TRANSPARENT)
            {
                FB[(u32)sy * SCREEN_W + sx] = pixel;
            }
        }
    }
}

/* ============================================================
 * Render_DrawSpriteFlipH
 *
 * 绘制水平翻转的 sprite。
 * 与 Render_DrawSprite 相同，但列索引反向：
 *   src[row * w + (w - 1 - col)]
 * ============================================================ */
void Render_DrawSpriteFlipH(s16 dx, s16 dy, u16 w, u16 h, const u16* src)
{
    s16 row, col;
    s16 sx, sy;
    u16 pixel;

    for (row = 0; row < (s16)h; row++)
    {
        sy = dy + row;
        if (sy < 0 || sy >= SCREEN_H) continue;

        for (col = 0; col < (s16)w; col++)
        {
            sx = dx + col;
            if (sx < 0 || sx >= SCREEN_W) continue;

            pixel = src[row * w + (w - 1 - col)];
            if (pixel != SPRITE_TRANSPARENT)
            {
                FB[(u32)sy * SCREEN_W + sx] = pixel;
            }
        }
    }
}

#include "render.h"
#include "assets.h"
#include "map.h"
#include "lcd.h"
#include "ltdc.h"
#include "font_fixedsys.h"

#define SCREEN_W      800
#define SCREEN_H      480
#define SKY_COLOR     0x87FF
#define CLOUD_COLOR   0xFFFF
#define HILL_COLOR    0x07E0
#define HILL_DARK     0x05A0
#define BUSH_COLOR    0x47E0
#define BUSH_DARK     0x2580
#define GAME_FB0      0xC0000000
#define GAME_FB1      0xC0200000

static u8 s_draw_fb;
static u8 s_front_fb;
static u8 s_buffer_ready;

static u32 fb_addr(u8 index)
{
    return (index == 0) ? GAME_FB0 : GAME_FB1;
}

static void set_layer_address_vblank(u32 addr)
{
    LTDC_Layer_TypeDef *layer;

    layer = (lcdltdc.activelayer == 0) ? LTDC_Layer1 : LTDC_Layer2;
    layer->CFBAR = addr;
    HAL_LTDC_Reload(&LTDC_Handler, LTDC_RELOAD_VERTICAL_BLANKING);
}

static void safe_fill(s16 x1, s16 y1, s16 x2, s16 y2, u16 color)
{
    if (x2 < 0 || y2 < 0 || x1 >= SCREEN_W || y1 >= SCREEN_H)
    {
        return;
    }
    if (x1 < 0) x1 = 0;
    if (y1 < 0) y1 = 0;
    if (x2 >= SCREEN_W) x2 = SCREEN_W - 1;
    if (y2 >= SCREEN_H) y2 = SCREEN_H - 1;
    LCD_Fill((u16)x1, (u16)y1, (u16)x2, (u16)y2, color);
}

static u16 blend565(u16 fg, u16 bg)
{
    u16 r;
    u16 g;
    u16 b;

    r = (u16)((((fg >> 11) & 0x1F) + ((bg >> 11) & 0x1F) * 3) >> 2);
    g = (u16)((((fg >> 5) & 0x3F) + ((bg >> 5) & 0x3F) * 3) >> 2);
    b = (u16)(((fg & 0x1F) + (bg & 0x1F) * 3) >> 2);
    return (u16)((r << 11) | (g << 5) | b);
}

static void translucent_fill(s16 x1, s16 y1, s16 x2, s16 y2, u16 color)
{
    safe_fill(x1, y1, x2, y2, blend565(color, SKY_COLOR));
}

static void show_shadow_string(u16 x, u16 y, u16 w, u16 h, u8 size, u8* text, u16 color)
{
    (void)w;
    (void)h;
    (void)size;
    Render_DrawTextScale((s16)x + 3, (s16)y + 3, (const char*)text, WHITE, SKY_COLOR, 2);
    Render_DrawTextScale((s16)x, (s16)y, (const char*)text, color, SKY_COLOR, 2);
}

void Render_DrawChar(s16 x, s16 y, char ch, u16 color, u16 bg)
{
    u16 row;
    u16 col;
    u8 bits;
    u16 idx;

    if (ch < FONT_FIXEDSYS_FIRST || ch > FONT_FIXEDSYS_LAST)
    {
        ch = '?';
    }
    idx = (u16)((ch - FONT_FIXEDSYS_FIRST) * FONT_FIXEDSYS_H);

    for (row = 0; row < FONT_FIXEDSYS_H; row++)
    {
        bits = font_fixedsys[idx + row];
        for (col = 0; col < FONT_FIXEDSYS_W; col++)
        {
            safe_fill(x + (s16)col, y + (s16)row,
                      x + (s16)col, y + (s16)row,
                      (bits & (1 << (7 - col))) ? color : bg);
        }
    }
}

void Render_DrawText(s16 x, s16 y, const char* text, u16 color, u16 bg)
{
    while (*text)
    {
        Render_DrawChar(x, y, *text, color, bg);
        x += FONT_FIXEDSYS_W;
        text++;
    }
}

void Render_DrawCharScale(s16 x, s16 y, char ch, u16 color, u16 bg, u8 scale)
{
    u16 row;
    u16 col;
    u8 bits;
    u16 idx;

    if (scale <= 1)
    {
        Render_DrawChar(x, y, ch, color, bg);
        return;
    }

    if (ch < FONT_FIXEDSYS_FIRST || ch > FONT_FIXEDSYS_LAST)
    {
        ch = '?';
    }
    idx = (u16)((ch - FONT_FIXEDSYS_FIRST) * FONT_FIXEDSYS_H);

    for (row = 0; row < FONT_FIXEDSYS_H; row++)
    {
        bits = font_fixedsys[idx + row];
        for (col = 0; col < FONT_FIXEDSYS_W; col++)
        {
            safe_fill(x + (s16)(col * scale),
                      y + (s16)(row * scale),
                      x + (s16)(col * scale + scale - 1),
                      y + (s16)(row * scale + scale - 1),
                      (bits & (1 << (7 - col))) ? color : bg);
        }
    }
}

void Render_DrawTextScale(s16 x, s16 y, const char* text, u16 color, u16 bg, u8 scale)
{
    while (*text)
    {
        Render_DrawCharScale(x, y, *text, color, bg, scale);
        x += (s16)(FONT_FIXEDSYS_W * scale);
        text++;
    }
}

void Render_DrawNum(s16 x, s16 y, u16 num, u8 digits, u16 color, u16 bg)
{
    char buf[6];
    s8 i;

    if (digits >= sizeof(buf))
    {
        digits = sizeof(buf) - 1;
    }
    buf[digits] = 0;
    for (i = (s8)digits - 1; i >= 0; i--)
    {
        buf[i] = (char)('0' + (num % 10));
        num /= 10;
    }
    Render_DrawText(x, y, buf, color, bg);
}

void Render_DrawNumScale(s16 x, s16 y, u16 num, u8 digits, u16 color, u16 bg, u8 scale)
{
    char buf[6];
    s8 i;

    if (digits >= sizeof(buf))
    {
        digits = sizeof(buf) - 1;
    }
    buf[digits] = 0;
    for (i = (s8)digits - 1; i >= 0; i--)
    {
        buf[i] = (char)('0' + (num % 10));
        num /= 10;
    }
    Render_DrawTextScale(x, y, buf, color, bg, scale);
}

void Render_InitCamera(Camera* cam)
{
    cam->x = 0;
    cam->y = 0;
    cam->view_w = SCREEN_W;
    cam->view_h = SCREEN_H;
    s_front_fb = 0;
    s_draw_fb = 1;
    s_buffer_ready = 1;
}

void Render_UpdateCamera(Camera* cam, Player* p)
{
    s16 px;

    px = (s16)(p->x >> FP_SHIFT);
    cam->x = px - (s16)(SCREEN_W / 2);
    if (cam->x < 0) cam->x = 0;
    if (cam->x > (s16)(MAP_WIDTH_PX - SCREEN_W))
    {
        cam->x = (s16)(MAP_WIDTH_PX - SCREEN_W);
    }
}

void Render_BeginFrame(void)
{
    if (s_buffer_ready)
    {
        ltdc_framebuf[lcdltdc.activelayer] = (u32*)fb_addr(s_draw_fb);
    }
}

void Render_EndFrame(void)
{
    u8 old_front;

    if (!s_buffer_ready)
    {
        return;
    }

    old_front = s_front_fb;
    s_front_fb = s_draw_fb;
    s_draw_fb = old_front;

    set_layer_address_vblank(fb_addr(s_front_fb));
    ltdc_framebuf[lcdltdc.activelayer] = (u32*)fb_addr(s_draw_fb);
}

void Render_Clear(void)
{
    LCD_Clear(SKY_COLOR);
}

static void draw_cloud(s16 x, s16 y)
{
    safe_fill(x + 8, y + 12, x + 58, y + 23, CLOUD_COLOR);
    safe_fill(x + 18, y + 4, x + 36, y + 23, CLOUD_COLOR);
    safe_fill(x + 34, y + 8, x + 48, y + 23, CLOUD_COLOR);
    safe_fill(x + 11, y + 20, x + 55, y + 25, 0xDFFF);
}

static void draw_bush(s16 x, s16 y)
{
    safe_fill(x + 0, y + 18, x + 90, y + 30, BUSH_COLOR);
    safe_fill(x + 10, y + 8, x + 32, y + 30, BUSH_COLOR);
    safe_fill(x + 28, y + 2, x + 58, y + 30, BUSH_COLOR);
    safe_fill(x + 56, y + 10, x + 78, y + 30, BUSH_COLOR);
    safe_fill(x + 4, y + 27, x + 88, y + 30, BUSH_DARK);
}

static void draw_hill(s16 x, s16 y, u16 w, u16 h)
{
    s16 row;
    s16 half;
    s16 cx;

    cx = x + (s16)(w / 2);
    for (row = 0; row < (s16)h; row++)
    {
        half = (s16)(((s32)row * (s32)w) / ((s32)h * 2));
        safe_fill(cx - half, y + row, cx + half, y + row, HILL_COLOR);
    }
    safe_fill(cx - 6, y + 12, cx + 6, y + 20, 0xFFFF);
    safe_fill(cx - 3, y + 15, cx + 3, y + 20, HILL_DARK);
}

void Render_Background(Camera* cam)
{
    s16 cloud_off;
    s16 hill_off;
    s16 ground_y;

    cloud_off = (s16)((cam->x / 5) % 360);
    hill_off = (s16)((cam->x / 3) % 420);
    ground_y = 384;

    draw_cloud(70 - cloud_off, 52);
    draw_cloud(430 - cloud_off, 88);
    draw_cloud(790 - cloud_off, 48);
    draw_cloud(1150 - cloud_off, 80);

    draw_hill(90 - hill_off, ground_y - 78, 160, 78);
    draw_hill(510 - hill_off, ground_y - 62, 120, 62);
    draw_hill(930 - hill_off, ground_y - 84, 180, 84);

    draw_bush(260 - hill_off, ground_y - 30);
    draw_bush(690 - hill_off, ground_y - 30);
    draw_bush(1080 - hill_off, ground_y - 30);
}

void Render_Map(Camera* cam)
{
    s16 start_col;
    s16 end_col;
    s16 col;
    s16 row;
    s16 sx;
    s16 sy;
    u8 tile;

    start_col = cam->x / TILE_SIZE;
    end_col = (cam->x + SCREEN_W) / TILE_SIZE;
    if (end_col >= MAP_COLS) end_col = MAP_COLS - 1;

    for (row = 0; row < MAP_ROWS; row++)
    {
        for (col = start_col; col <= end_col; col++)
        {
            tile = Map_GetTile((u16)col, (u16)row);
            if (tile == TILE_EMPTY)
            {
                continue;
            }
            sx = col * TILE_SIZE - cam->x;
            sy = row * TILE_SIZE;
            if (tile == TILE_QBLOCK)
            {
                Render_DrawSprite(sx, sy, TILE_SIZE, TILE_SIZE, spr_qblock);
            }
            else if (tile == TILE_USED)
            {
                Render_DrawSprite(sx, sy, TILE_SIZE, TILE_SIZE, spr_used_block);
            }
            else if (tile == TILE_BRICK)
            {
                Render_DrawSprite(sx, sy, TILE_SIZE, TILE_SIZE, spr_brick);
            }
            else
            {
                Render_DrawSprite(sx, sy, TILE_SIZE, TILE_SIZE, spr_ground);
            }
        }
    }
}

void Render_Coins(Camera* cam)
{
    CoinObj* coins;
    PopupCoin* popup;
    u16 count;
    u16 i;
    s16 sx;
    s16 sy;

    coins = Map_GetCoins();
    popup = Map_GetPopupCoin();
    count = Map_GetCoinCount();

    for (i = 0; i < count; i++)
    {
        if (!coins[i].active) continue;
        sx = coins[i].x - cam->x;
        sy = coins[i].y;
        if (sx < -16 || sx > SCREEN_W) continue;
        if (coins[i].frame == 0)
        {
            Render_DrawSprite(sx, sy, TILE_SIZE, TILE_SIZE, spr_coin_1);
        }
        else if (coins[i].frame == 1)
        {
            Render_DrawSprite(sx, sy, TILE_SIZE, TILE_SIZE, spr_coin_2);
        }
        else
        {
            Render_DrawSprite(sx, sy, TILE_SIZE, TILE_SIZE, spr_coin_3);
        }
    }

    if (popup->active)
    {
        sx = popup->x - cam->x;
        sy = popup->y;
        if (sx > -16 && sx < SCREEN_W)
        {
            Render_DrawSprite(sx, sy, TILE_SIZE, TILE_SIZE, spr_coin_1);
        }
    }
}

void Render_Flag(Camera* cam)
{
    Render_FlagClear(cam, 0);
}

void Render_FlagClear(Camera* cam, u16 timer)
{
    s16 sx;
    s16 sy;
    s16 flag_y;
    s16 castle_x;
    u16 drop;

    sx = (s16)GOAL_X - cam->x;
    sy = 260;
    drop = (timer < 48) ? (u16)(timer * 2) : 96;
    flag_y = sy + 8 + (s16)drop;
    safe_fill(sx + 7, sy, sx + 10, 384, 0xFFFF);
    safe_fill(sx + 5, 384, sx + 12, 399, 0xE200);
    Render_DrawSprite(sx - 4, flag_y, FLAG_W, FLAG_H, spr_flag);

    castle_x = sx + 64;
    safe_fill(castle_x, 304, castle_x + 88, 383, 0x8A22);
    safe_fill(castle_x + 8, 280, castle_x + 28, 383, 0x8A22);
    safe_fill(castle_x + 60, 280, castle_x + 80, 383, 0x8A22);
    safe_fill(castle_x + 14, 292, castle_x + 22, 304, 0x0000);
    safe_fill(castle_x + 66, 292, castle_x + 74, 304, 0x0000);
    safe_fill(castle_x + 36, 344, castle_x + 52, 383, 0x0000);
    safe_fill(castle_x - 4, 384, castle_x + 92, 399, 0xE200);
}

void Render_ClearBanner(void)
{
    Render_DrawTextScale(284, 64, "COURSE CLEAR", WHITE, SKY_COLOR, 2);
    Render_DrawTextScale(280, 60, "COURSE CLEAR", 0xFBE0, SKY_COLOR, 2);
}

void Render_Player(Camera* cam, Player* p)
{
    s16 sx;
    s16 sy;
    const u16* sprite;

    sx = (s16)(p->x >> FP_SHIFT) - cam->x;
    sy = (s16)(p->y >> FP_SHIFT);

    if (p->state == STATE_JUMP || p->state == STATE_FALL)
    {
        sprite = (p->facing == FACING_LEFT) ? spr_mario_jump_l : spr_mario_jump_r;
    }
    else if (p->state == STATE_WALK)
    {
        if (p->facing == FACING_LEFT)
        {
            sprite = (p->walk_frame == 0) ? spr_mario_walk_l1 : spr_mario_walk_l2;
        }
        else
        {
            sprite = (p->walk_frame == 0) ? spr_mario_walk_r1 : spr_mario_walk_r2;
        }
    }
    else
    {
        sprite = (p->facing == FACING_LEFT) ? spr_mario_stand_l : spr_mario_stand_r;
    }

    Render_DrawSprite(sx, sy, SPR_W, SPR_H, sprite);
}

void Render_VirtualButtons(void)
{
    translucent_fill(20, 388, 100, 460, 0x001F);
    translucent_fill(120, 388, 200, 460, 0x07E0);
    translucent_fill(680, 388, 780, 460, 0xF800);
    safe_fill(20, 388, 100, 391, 0x001F);
    safe_fill(20, 457, 100, 460, 0x001F);
    safe_fill(20, 388, 23, 460, 0x001F);
    safe_fill(97, 388, 100, 460, 0x001F);
    safe_fill(120, 388, 200, 391, 0x07E0);
    safe_fill(120, 457, 200, 460, 0x07E0);
    safe_fill(120, 388, 123, 460, 0x07E0);
    safe_fill(197, 388, 200, 460, 0x07E0);
    safe_fill(680, 388, 780, 391, 0xF800);
    safe_fill(680, 457, 780, 460, 0xF800);
    safe_fill(680, 388, 683, 460, 0xF800);
    safe_fill(777, 388, 780, 460, 0xF800);
    Render_DrawTextScale(50, 404, "<", WHITE, blend565(0x001F, SKY_COLOR), 2);
    Render_DrawTextScale(150, 404, ">", WHITE, blend565(0x07E0, SKY_COLOR), 2);
    Render_DrawTextScale(700, 404, "JUMP", WHITE, blend565(0xF800, SKY_COLOR), 2);
}

void Render_HUD(u16 coins, u16 total)
{
    Render_DrawTextScale(10, 8, "COINS:", WHITE, SKY_COLOR, 2);
    Render_DrawNumScale(112, 8, coins, 2, WHITE, SKY_COLOR, 2);
    Render_DrawTextScale(148, 8, "/", WHITE, SKY_COLOR, 2);
    Render_DrawNumScale(168, 8, total, 2, WHITE, SKY_COLOR, 2);
    Render_DrawTextScale(630, 8, "LEVEL:", WHITE, SKY_COLOR, 2);
    Render_DrawNumScale(744, 8, Map_GetLevel() + 1, 1, WHITE, SKY_COLOR, 2);
}

void Render_StartScreen(void)
{
    LCD_Clear(SKY_COLOR);
    draw_cloud(120, 60);
    draw_cloud(560, 90);
    draw_hill(120, 300, 180, 84);
    draw_bush(490, 354);
    show_shadow_string(260, 112, 320, 32, 24, (u8*)"MARIO LITE", 0xF800);
    show_shadow_string(208, 176, 360, 24, 16, (u8*)"TOUCH PLATFORM", 0x0000);
    safe_fill(300, 300, 500, 356, 0xFBE0);
    safe_fill(300, 300, 500, 304, 0x0000);
    safe_fill(300, 352, 500, 356, 0x0000);
    safe_fill(300, 300, 304, 356, 0x0000);
    safe_fill(496, 300, 500, 356, 0x0000);
    Render_DrawTextScale(360, 316, "START", BLACK, 0xFBE0, 2);
}

void Render_WinScreen(u16 coins, u16 total)
{
    LCD_Clear(SKY_COLOR);
    draw_cloud(90, 72);
    draw_cloud(560, 54);
    draw_hill(140, 300, 180, 84);
    draw_bush(520, 354);
    show_shadow_string(324, 120, 220, 32, 24, (u8*)"YOU WIN!", 0x0000);
    Render_DrawTextScale(286, 198, "COINS:", BLACK, SKY_COLOR, 2);
    Render_DrawNumScale(388, 198, coins, 2, BLACK, SKY_COLOR, 2);
    Render_DrawTextScale(424, 198, "/", BLACK, SKY_COLOR, 2);
    Render_DrawNumScale(444, 198, total, 2, BLACK, SKY_COLOR, 2);
    safe_fill(300, 300, 500, 356, 0x07E0);
    safe_fill(300, 300, 500, 304, 0xFFFF);
    safe_fill(300, 352, 500, 356, 0xFFFF);
    safe_fill(300, 300, 304, 356, 0xFFFF);
    safe_fill(496, 300, 500, 356, 0xFFFF);
    Render_DrawTextScale(336, 316, "CONTINUE", WHITE, 0x07E0, 2);
}

void Render_GameOverScreen(void)
{
    LCD_Clear(0x2104);
    draw_cloud(130, 68);
    draw_cloud(540, 96);
    Render_DrawTextScale(254, 154, "GAME OVER", WHITE, 0x2104, 2);
    Render_DrawTextScale(250, 150, "GAME OVER", 0xF800, 0x2104, 2);
    safe_fill(300, 300, 500, 356, 0xF800);
    safe_fill(300, 300, 500, 304, 0xFFFF);
    safe_fill(300, 352, 500, 356, 0xFFFF);
    safe_fill(300, 300, 304, 356, 0xFFFF);
    safe_fill(496, 300, 500, 356, 0xFFFF);
    Render_DrawTextScale(360, 316, "RETRY", WHITE, 0xF800, 2);
}

void Render_DrawSprite(s16 dx, s16 dy, u16 w, u16 h, const u16* src)
{
    u16 x;
    u16 y;
    u16 color;
    s16 px;
    s16 py;
    volatile u16* fb;

    fb = (volatile u16*)ltdc_framebuf[lcdltdc.activelayer];
    for (y = 0; y < h; y++)
    {
        py = dy + (s16)y;
        if (py < 0 || py >= SCREEN_H)
        {
            continue;
        }
        for (x = 0; x < w; x++)
        {
            px = dx + (s16)x;
            if (px < 0 || px >= SCREEN_W)
            {
                continue;
            }
            color = src[y * w + x];
            if (color != SPRITE_TRANSPARENT)
            {
                fb[(u32)py * lcdltdc.pwidth + (u32)px] = color;
            }
        }
    }
}

void Render_DrawSpriteFlipH(s16 dx, s16 dy, u16 w, u16 h, const u16* src)
{
    u16 x;
    u16 y;
    u16 color;
    s16 px;
    s16 py;
    volatile u16* fb;

    fb = (volatile u16*)ltdc_framebuf[lcdltdc.activelayer];
    for (y = 0; y < h; y++)
    {
        py = dy + (s16)y;
        if (py < 0 || py >= SCREEN_H)
        {
            continue;
        }
        for (x = 0; x < w; x++)
        {
            px = dx + (s16)x;
            if (px < 0 || px >= SCREEN_W)
            {
                continue;
            }
            color = src[y * w + (w - 1 - x)];
            if (color != SPRITE_TRANSPARENT)
            {
                fb[(u32)py * lcdltdc.pwidth + (u32)px] = color;
            }
        }
    }
}

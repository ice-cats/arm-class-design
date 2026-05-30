#ifndef __RENDER_H
#define __RENDER_H

#include "sys.h"
#include "physics.h"

typedef struct {
    s16 x;
    s16 y;
    u16 view_w;
    u16 view_h;
} Camera;

void Render_InitCamera(Camera* cam);
void Render_UpdateCamera(Camera* cam, Player* p);
void Render_BeginFrame(void);
void Render_EndFrame(void);
void Render_Clear(void);
void Render_Background(Camera* cam);
void Render_Map(Camera* cam);
void Render_Coins(Camera* cam);
void Render_Flag(Camera* cam);
void Render_FlagClear(Camera* cam, u16 timer);
void Render_Player(Camera* cam, Player* p);
void Render_VirtualButtons(void);
void Render_HUD(u16 coins, u16 total);
void Render_ClearBanner(void);
void Render_StartScreen(void);
void Render_WinScreen(u16 coins, u16 total);
void Render_GameOverScreen(void);
void Render_DrawSprite(s16 dx, s16 dy, u16 w, u16 h, const u16* src);
void Render_DrawSpriteFlipH(s16 dx, s16 dy, u16 w, u16 h, const u16* src);
void Render_DrawChar(s16 x, s16 y, char ch, u16 color, u16 bg);
void Render_DrawText(s16 x, s16 y, const char* text, u16 color, u16 bg);
void Render_DrawNum(s16 x, s16 y, u16 num, u8 digits, u16 color, u16 bg);
void Render_DrawTextScale(s16 x, s16 y, const char* text, u16 color, u16 bg, u8 scale);
void Render_DrawNumScale(s16 x, s16 y, u16 num, u8 digits, u16 color, u16 bg, u8 scale);

#endif

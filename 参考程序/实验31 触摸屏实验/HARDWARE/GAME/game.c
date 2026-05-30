#include "game.h"
#include "map.h"
#include "input.h"
#include "delay.h"

#define CLEAR_WAIT_FRAMES   50
#define CLEAR_DONE_FRAMES   118
#define CLEAR_TARGET_X      (GOAL_X + 108)

static void Game_RenderPlay(GameContext* ctx, u8 clear_mode)
{
    Render_UpdateCamera(&ctx->camera, &ctx->player);
    Render_BeginFrame();
    Render_Clear();
    Render_Background(&ctx->camera);
    Render_Map(&ctx->camera);
    Render_Coins(&ctx->camera);
    if (clear_mode)
    {
        Render_FlagClear(&ctx->camera, ctx->clear_timer);
    }
    else
    {
        Render_Flag(&ctx->camera);
    }
    Render_Player(&ctx->camera, &ctx->player);
    if (clear_mode)
    {
        Render_ClearBanner();
    }
    else
    {
        Render_VirtualButtons();
    }
    Render_HUD(ctx->coins_collected, ctx->total_coins);
    Render_EndFrame();
}

static void Game_StartClear(GameContext* ctx)
{
    ctx->clear_timer = 0;
    ctx->player.vx = 0;
    ctx->player.facing = FACING_RIGHT;
    ctx->state = GAME_STATE_CLEAR;
}

static void Game_FinishClear(GameContext* ctx)
{
    if (ctx->level == 0)
    {
        ctx->level = 1;
        Map_SetLevel(ctx->level);
        Player_Init(&ctx->player);
        Render_InitCamera(&ctx->camera);
        ctx->state = GAME_STATE_PLAYING;
    }
    else
    {
        ctx->state = GAME_STATE_WIN;
    }
}

void Game_Init(void)
{
    Input_Init();
    Map_Reset();
}

void Game_MainLoop(void)
{
    GameContext ctx;

    ctx.state = GAME_STATE_START;
    ctx.level = 0;
    ctx.coins_collected = 0;
    ctx.total_coins = Map_GetCoinCount() + Map_GetBlockCoinTotal();
    ctx.clear_timer = 0;
    ctx.frame_count = 0;
    Render_InitCamera(&ctx.camera);
    Player_Init(&ctx.player);

    while (1)
    {
        ctx.input = Input_Scan();

        switch (ctx.state)
        {
            case GAME_STATE_START:
                Render_BeginFrame();
                Render_StartScreen();
                Render_EndFrame();
                if (Input_TouchStartButton())
                {
                    ctx.level = 0;
                    Map_SetLevel(ctx.level);
                    Player_Init(&ctx.player);
                    Render_InitCamera(&ctx.camera);
                    ctx.coins_collected = 0;
                    ctx.state = GAME_STATE_PLAYING;
                }
                break;

            case GAME_STATE_PLAYING:
                if (Player_Update(&ctx.player, ctx.input.left, ctx.input.right, ctx.input.jump))
                {
                    ctx.state = GAME_STATE_GAMEOVER;
                    break;
                }

                if (Player_CheckCoinCollision(&ctx.player) >= 0)
                {
                    ctx.coins_collected++;
                }

                if (Player_CheckGoal(&ctx.player))
                {
                    Game_StartClear(&ctx);
                    break;
                }

                Map_UpdateCoins();
                Game_RenderPlay(&ctx, 0);
                break;

            case GAME_STATE_CLEAR:
                if (ctx.clear_timer >= CLEAR_WAIT_FRAMES &&
                    (ctx.player.x >> FP_SHIFT) < CLEAR_TARGET_X)
                {
                    Player_Update(&ctx.player, 0, 1, 0);
                }
                else
                {
                    Player_Update(&ctx.player, 0, 0, 0);
                }

                Map_UpdateCoins();
                Game_RenderPlay(&ctx, 1);
                ctx.clear_timer++;

                if (ctx.clear_timer >= CLEAR_DONE_FRAMES ||
                    ((ctx.player.x >> FP_SHIFT) >= CLEAR_TARGET_X &&
                     ctx.clear_timer >= CLEAR_WAIT_FRAMES + 16))
                {
                    Game_FinishClear(&ctx);
                }
                break;

            case GAME_STATE_WIN:
                Render_BeginFrame();
                Render_WinScreen(ctx.coins_collected, ctx.total_coins);
                Render_EndFrame();
                if (Input_TouchContinueButton())
                {
                    ctx.level = 0;
                    Map_SetLevel(ctx.level);
                    ctx.state = GAME_STATE_START;
                }
                break;

            case GAME_STATE_GAMEOVER:
                Render_BeginFrame();
                Render_GameOverScreen();
                Render_EndFrame();
                if (Input_TouchContinueButton())
                {
                    ctx.level = 0;
                    Map_SetLevel(ctx.level);
                    ctx.state = GAME_STATE_START;
                }
                break;
        }

        delay_ms(33);
        ctx.frame_count++;
    }
}

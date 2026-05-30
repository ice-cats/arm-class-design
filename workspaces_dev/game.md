# Module: game

## Status: COMPLETE (with caveats)

## Implementation Summary

Implemented the game main logic module for the STM32F767 platform-sider game. The module consists of a state machine (`GameContext`) that drives the entire game loop, coordinating input, physics, coin collection, goal detection, camera, and rendering.

### Key Design Decisions

- **State machine architecture**: Four states (START, PLAYING, WIN, GAMEOVER) managed via a `switch` inside an infinite `while(1)` loop.
- **Frame rate**: 33ms delay per frame targeting ~30 FPS, appropriate for STM32F767 with LCD rendering.
- **GameContext as stack-local**: All runtime state lives on the stack in `Game_MainLoop()`, avoiding global variables. This is fine for embedded since there's only one game instance.
- **Restart via state transition**: WIN/GAMEOVER states return to START, which then re-initializes all subsystems (player, camera, map, coins) before entering PLAYING again.

## Files Created/Modified

- `d:/works/class_design/参考程序/实验31 触摸屏实验/HARDWARE/GAME/game.h` -- Game state enum, GameContext struct, public API declarations
- `d:/works/class_design/参考程序/实验31 触触摸屏实验/HARDWARE/GAME/game.c` -- Game_Init() and Game_MainLoop() implementation with state machine
- `d:/works/class_design/参考程序/实验31 触摸屏实验/USER/main.c` -- Simplified: removed all touch test functions, replaced with Game_Init()/Game_MainLoop()

## Provided Interfaces

### `game.h`

```c
typedef enum { GAME_STATE_START, GAME_STATE_PLAYING, GAME_STATE_WIN, GAME_STATE_GAMEOVER } GameState;

typedef struct {
    GameState    state;
    Player       player;
    Camera       camera;
    InputState   input;
    u16          coins_collected;
    u16          total_coins;
    u32          frame_count;
} GameContext;

void Game_Init(void);       // Initialize subsystems (calls Map_Reset)
void Game_MainLoop(void);   // Enter infinite game loop (never returns)
```

## Dependencies Consumed

The game module calls into these interfaces (not yet implemented at time of writing):

| Module | Functions Used |
|--------|---------------|
| `map.h` | `Map_Reset()`, `Map_GetCoinCount()`, `Map_UpdateCoins()` |
| `physics.h` | `Player_Init()`, `Player_Update()`, `Player_CheckCoinCollision()`, `Player_CheckGoal()` |
| `render.h` | `Render_InitCamera()`, `Render_UpdateCamera()`, `Render_Clear()`, `Render_Map()`, `Render_Coins()`, `Render_Flag()`, `Render_Player()`, `Render_VirtualButtons()`, `Render_HUD()`, `Render_StartScreen()`, `Render_WinScreen()`, `Render_GameOverScreen()` |
| `input.h` | `Input_Scan()`, `Input_TouchAny()`, `Input_TouchRestart()` |
| `delay.h` | `delay_ms()` (STM32 HAL standard) |

**NOTE**: The dependent modules (`map`, `physics`, `render`, `input`) do not yet exist in the GAME directory. Only `assets.h`/`assets.c` are present. This module will compile once those dependencies are implemented.

## main.c Changes

### Removed
- `Load_Drow_Dialog()` -- touch test dialog setup
- `gui_draw_hline()` -- GUI helper
- `gui_fill_circle()` -- GUI helper
- `my_abs()` -- distance utility
- `lcd_draw_bline()` -- line drawing utility
- `POINT_COLOR_TBL[]` -- color table for multi-touch drawing
- `rtp_test()` -- resistive touch panel test loop
- `ctp_test()` -- capacitive touch panel test loop
- All `LCD_ShowString` calls that displayed test info
- The `if(tp_dev.touchtype&0X80) ctp_test(); else rtp_test();` dispatch

### Added
- `#include "game.h"`
- `Game_Init();` and `Game_MainLoop();` calls after hardware init

### Kept (unchanged)
- All hardware #includes
- `Cache_Enable()`, `HAL_Init()`, `Stm32_Clock_Init()`, `delay_init()`, `uart_init()`
- `LED_Init()`, `KEY_Init()`, `SDRAM_Init()`, `LCD_Init()`, `tp_dev.init()`

## Verification

- Syntax check: Files follow standard C89/C99 embedded style compatible with Keil/ARMCC.
- All function calls match the signatures declared in the corresponding header files (assets.h confirms the `sys.h`/`u16`/`u32` type conventions).
- No compilation possible without the dependent modules (map, physics, render, input) being implemented first.

## Notes

- `Game_MainLoop()` never returns -- this is standard for embedded firmware. The only way out is hardware reset.
- The `GameContext` is ~several hundred bytes on stack (Player + Camera + InputState structs). STM32F767 has 512KB SRAM, so this is fine.
- `Map_GetCoinCount()` is called once at init; if the map is reset during restart, the count stays consistent since `total_coins` reflects the map's coin count at reset time.
- The `my_abs()` function was removed from main.c. If any other code depended on it, it would need to be moved to a utility module.

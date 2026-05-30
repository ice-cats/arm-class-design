#ifndef __GAME_H
#define __GAME_H

#include "sys.h"
#include "input.h"
#include "physics.h"
#include "render.h"

typedef enum {
    GAME_STATE_START = 0,
    GAME_STATE_PLAYING,
    GAME_STATE_CLEAR,
    GAME_STATE_WIN,
    GAME_STATE_GAMEOVER
} GameState;

typedef struct {
    GameState state;
    Player player;
    Camera camera;
    InputState input;
    u16 coins_collected;
    u16 total_coins;
    u16 clear_timer;
    u8 level;
    u32 frame_count;
} GameContext;

void Game_Init(void);
void Game_MainLoop(void);

#endif

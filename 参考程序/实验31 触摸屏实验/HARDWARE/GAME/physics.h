#ifndef __PHYSICS_H
#define __PHYSICS_H

#include "sys.h"

#define FP_SHIFT        8
#define FP_SCALE        (1 << FP_SHIFT)
#define GRAVITY         160
#define JUMP_VEL        (-2200)
#define MOVE_SPEED      768
#define MAX_FALL_SPEED  (14 << FP_SHIFT)
#define COL_W           14
#define COL_H           14

typedef enum {
    FACING_RIGHT = 0,
    FACING_LEFT = 1
} Facing;

typedef enum {
    STATE_IDLE = 0,
    STATE_WALK,
    STATE_JUMP,
    STATE_FALL
} PlayerState;

typedef struct {
    s32 x;
    s32 y;
    s32 vx;
    s32 vy;
    u16 w;
    u16 h;
    Facing facing;
    PlayerState state;
    u8 on_ground;
    u8 jump_latch;
    u16 walk_frame;
    u16 walk_timer;
} Player;

void Player_Init(Player* p);
u8 Player_Update(Player* p, u8 left, u8 right, u8 jump);
s16 Player_CheckCoinCollision(Player* p);
u8 Player_CheckGoal(Player* p);

#endif

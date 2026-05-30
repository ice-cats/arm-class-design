/**
 * @file    physics.h
 * @brief   Physics and collision module for player character
 *
 * Handles gravity simulation, tile-based collision detection,
 * coin collection AABB checks, and goal/death condition tests.
 * Uses fixed-point arithmetic (x256) to avoid floating-point on STM32.
 *
 * Collision box is 14x14 pixels (centered in 16x16 sprite, 1px inset).
 */

#ifndef __PHYSICS_H
#define __PHYSICS_H

#include "sys.h"

/* ============================================================
 * Fixed-point scaling
 * Coordinates and velocities are stored as (pixel_value << 8).
 * To get pixel position: pixel = x >> FP_SHIFT
 * ============================================================ */
#define FP_SHIFT   8
#define FP_SCALE   (1 << FP_SHIFT)

/* ============================================================
 * Physics constants (per-frame, in fixed-point units)
 * ============================================================ */
#define GRAVITY          6                      /* Gravity acceleration */
#define JUMP_VEL         (-180)                 /* Jump initial velocity (negative = up) */
#define MOVE_SPEED       80                     /* Horizontal speed (fixed-point) */
#define MAX_FALL_SPEED   (16 << FP_SHIFT)       /* Terminal fall speed */

/* ============================================================
 * Collision box dimensions (pixels)
 * Slightly smaller than 16x16 sprite for better feel
 * ============================================================ */
#define COL_W   14
#define COL_H   14

/* ============================================================
 * Character facing direction
 * ============================================================ */
typedef enum {
    FACING_RIGHT = 0,
    FACING_LEFT  = 1
} Facing;

/* ============================================================
 * Character state
 * ============================================================ */
typedef enum {
    STATE_IDLE = 0,     /* Standing still */
    STATE_WALK,         /* Walking */
    STATE_JUMP,         /* Jumping (ascending) */
    STATE_FALL          /* Falling */
} PlayerState;

/* ============================================================
 * Player structure
 * ============================================================ */
typedef struct {
    s32 x;              /* World X coordinate (fixed-point, pixel << FP_SHIFT) */
    s32 y;              /* World Y coordinate (fixed-point, pixel << FP_SHIFT) */
    s32 vx;             /* Horizontal velocity (fixed-point) */
    s32 vy;             /* Vertical velocity (fixed-point) */
    u16 w;              /* Collision box width (pixels) */
    u16 h;              /* Collision box height (pixels) */
    Facing facing;      /* Facing direction */
    PlayerState state;  /* Current state */
    u8  on_ground;      /* 1 if standing on ground/platform */
    u16 walk_frame;     /* Walk animation frame counter */
    u16 walk_timer;     /* Walk animation frame timer */
} Player;

/* ============================================================
 * Public interface
 * ============================================================ */

/**
 * Player_Init — Initialize/reset player to starting position
 * Called once at game start and on restart.
 */
void Player_Init(Player* p);

/**
 * Player_Update — Process input and update physics (one frame)
 * 1) Apply horizontal movement from input
 * 2) Apply gravity to vertical velocity
 * 3) Update X position, resolve horizontal tile collisions
 * 4) Update Y position, resolve vertical tile collisions
 * 5) Update animation state
 *
 * @param p     Player pointer
 * @param left  Left key held
 * @param right Right key held
 * @param jump  Jump key held
 * @return      1 = player died (fell off map), 0 = alive
 */
u8 Player_Update(Player* p, u8 left, u8 right, u8 jump);

/**
 * Player_CheckCoinCollision — AABB overlap test against all coins
 * Sets the first colliding active coin to inactive.
 *
 * @param p  Player pointer
 * @return   Index of collected coin, or -1 if none
 */
s16 Player_CheckCoinCollision(Player* p);

/**
 * Player_CheckGoal — Test if player reached the goal
 * @param p  Player pointer
 * @return   1 = reached goal, 0 = not yet
 */
u8 Player_CheckGoal(Player* p);

#endif /* __PHYSICS_H */

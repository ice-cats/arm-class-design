/**
 * @file    physics.c
 * @brief   Physics and collision module implementation
 *
 * Fixed-point (x256) physics: gravity, jump, tile-based collision,
 * coin AABB overlap, goal and death detection.
 *
 * Tile collision algorithm:
 *   1. Move X, check overlapping tiles, push out horizontally
 *   2. Move Y, check overlapping tiles, push out vertically
 *   3. Determine on_ground by checking tile below feet
 *
 * Keil ARMCC V5 compatible (no C99 features).
 */

#include "physics.h"
#include "map.h"
#include "assets.h"

/* ============================================================
 * Starting position (pixels)
 * Spawn above the ground at the left edge of the map.
 * Ground top is row 28 * 16 = 448. Place feet at y=448-2=446.
 * ============================================================ */
#define START_X_PX  16
#define START_Y_PX  (28 * TILE_SIZE - COL_H - 2)

/* ============================================================
 * Helpers: coordinate conversions
 * ============================================================ */

/* Get pixel coordinates from fixed-point */
static s16 fp_to_px(s32 fp)
{
    return (s16)(fp >> FP_SHIFT);
}

/* Get tile column from pixel coordinate */
static u16 px_to_col(s16 px)
{
    if (px < 0) return 0;
    return (u16)(px / TILE_SIZE);
}

/* Get tile row from pixel coordinate */
static u16 px_to_row(s16 px)
{
    if (px < 0) return 0;
    return (u16)(px / TILE_SIZE);
}

/* ============================================================
 * Player_Init
 * ============================================================ */
void Player_Init(Player* p)
{
    p->x         = (s32)START_X_PX << FP_SHIFT;
    p->y         = (s32)START_Y_PX << FP_SHIFT;
    p->vx        = 0;
    p->vy        = 0;
    p->w         = COL_W;
    p->h         = COL_H;
    p->facing    = FACING_RIGHT;
    p->state     = STATE_IDLE;
    p->on_ground = 0;
    p->walk_frame = 0;
    p->walk_timer = 0;
}

/* ============================================================
 * Tile solid check
 * Returns 1 if the tile at (col, row) is solid.
 * ============================================================ */
static u8 is_solid(u16 col, u16 row)
{
    return (Map_GetTile(col, row) == TILE_GROUND) ? 1 : 0;
}

/* ============================================================
 * Resolve horizontal collision
 * After moving X, check all tiles overlapping the collision box.
 * If any tile is solid, push the player out.
 * ============================================================ */
static void resolve_x(Player* p)
{
    s16 left, top, right, bottom;
    u16 c_min, c_max, r_min, r_max;
    u16 c, r;
    s16 tile_left, tile_right;
    s32 new_x;

    left   = fp_to_px(p->x);
    top    = fp_to_px(p->y);
    right  = left + (s16)p->w - 1;
    bottom = top + (s16)p->h - 1;

    c_min = px_to_col(left);
    c_max = px_to_col(right);
    r_min = px_to_row(top);
    r_max = px_to_row(bottom);

    /* Clamp to map bounds */
    if (r_max >= MAP_ROWS) r_max = MAP_ROWS - 1;

    for (r = r_min; r <= r_max; r++)
    {
        for (c = c_min; c <= c_max; c++)
        {
            if (!is_solid(c, r))
                continue;

            tile_left  = (s16)(c * TILE_SIZE);
            tile_right = tile_left + TILE_SIZE - 1;

            /* Check AABB overlap */
            if (right >= tile_left && left <= tile_right)
            {
                /* Push player out horizontally */
                if (p->vx > 0)
                {
                    /* Moving right: push left of tile */
                    new_x = (s32)(tile_left - (s16)p->w) << FP_SHIFT;
                    if (new_x < p->x)
                    {
                        p->x = new_x;
                    }
                }
                else if (p->vx < 0)
                {
                    /* Moving left: push right of tile */
                    new_x = (s32)(tile_right + 1) << FP_SHIFT;
                    if (new_x > p->x)
                    {
                        p->x = new_x;
                    }
                }

                p->vx = 0;

                /* Recalculate bounds after correction */
                left  = fp_to_px(p->x);
                right = left + (s16)p->w - 1;
            }
        }
    }
}

/* ============================================================
 * Resolve vertical collision
 * After moving Y, check all tiles overlapping the collision box.
 * If any tile is solid, push the player out vertically.
 * Also sets on_ground if pushed upward (landed on tile).
 * ============================================================ */
static void resolve_y(Player* p)
{
    s16 left, top, right, bottom;
    u16 c_min, c_max, r_min, r_max;
    u16 c, r;
    u16 c_l, c_r, r_below;
    u16 ci;
    s16 tile_top, tile_bottom;
    s32 new_y;

    left   = fp_to_px(p->x);
    top    = fp_to_px(p->y);
    right  = left + (s16)p->w - 1;
    bottom = top + (s16)p->h - 1;

    c_min = px_to_col(left);
    c_max = px_to_col(right);
    r_min = px_to_row(top);
    r_max = px_to_row(bottom);

    /* Clamp to map bounds */
    if (r_max >= MAP_ROWS) r_max = MAP_ROWS - 1;

    for (r = r_min; r <= r_max; r++)
    {
        for (c = c_min; c <= c_max; c++)
        {
            if (!is_solid(c, r))
                continue;

            tile_top    = (s16)(r * TILE_SIZE);
            tile_bottom = tile_top + TILE_SIZE - 1;

            /* Recalculate current bounds */
            top    = fp_to_px(p->y);
            bottom = top + (s16)p->h - 1;

            /* Check AABB overlap */
            if (bottom >= tile_top && top <= tile_bottom)
            {
                if (p->vy > 0)
                {
                    /* Falling: land on top of tile */
                    new_y = (s32)(tile_top - (s16)p->h) << FP_SHIFT;
                    if (new_y < p->y || p->vy == 0)
                    {
                        p->y = new_y;
                    }
                    p->vy = 0;
                }
                else if (p->vy < 0)
                {
                    /* Moving up: hit bottom of tile */
                    new_y = (s32)(tile_bottom + 1) << FP_SHIFT;
                    if (new_y > p->y)
                    {
                        p->y = new_y;
                    }
                    p->vy = 0;
                }
            }
        }
    }

    /* Update on_ground: check tile directly below feet */
    p->on_ground = 0;

    left   = fp_to_px(p->x);
    right  = left + (s16)p->w - 1;
    bottom = fp_to_px(p->y) + (s16)p->h;

    /* Check one pixel below feet */
    if (bottom < MAP_HEIGHT_PX)
    {
        c_l = px_to_col(left);
        c_r = px_to_col(right);
        r_below = px_to_row(bottom);

        if (r_below < MAP_ROWS)
        {
            for (ci = c_l; ci <= c_r; ci++)
            {
                if (is_solid(ci, r_below))
                {
                    p->on_ground = 1;
                    break;
                }
            }
        }
    }
}

/* ============================================================
 * Player_Update — main physics step
 * ============================================================ */
u8 Player_Update(Player* p, u8 left, u8 right, u8 jump)
{
    s16 px_x, px_y;
    s16 bottom_px;
    u8 moved;

    /* --- 1. Horizontal input (no inertia) --- */
    if (left && !right)
    {
        p->vx = -MOVE_SPEED;
        p->facing = FACING_LEFT;
    }
    else if (right && !left)
    {
        p->vx = MOVE_SPEED;
        p->facing = FACING_RIGHT;
    }
    else
    {
        p->vx = 0;
    }

    /* --- 2. Jump --- */
    if (jump && p->on_ground)
    {
        p->vy = JUMP_VEL;
        p->on_ground = 0;
    }

    /* --- 3. Gravity --- */
    p->vy += GRAVITY;
    if (p->vy > MAX_FALL_SPEED)
    {
        p->vy = MAX_FALL_SPEED;
    }

    /* --- 4. Update X and resolve horizontal collisions --- */
    p->x += p->vx;

    /* Clamp to left map edge */
    if (p->x < 0)
    {
        p->x = 0;
        p->vx = 0;
    }

    resolve_x(p);

    /* --- 5. Update Y and resolve vertical collisions --- */
    p->y += p->vy;
    resolve_y(p);

    /* --- 6. Death check: fell off the map --- */
    bottom_px = fp_to_px(p->y) + (s16)p->h;
    if (bottom_px > MAP_HEIGHT_PX)
    {
        return 1;  /* Dead */
    }

    /* --- 7. Update animation state --- */
    px_x = fp_to_px(p->x);
    px_y = fp_to_px(p->y);

    moved = (left || right) ? 1 : 0;

    if (!p->on_ground)
    {
        /* In the air */
        if (p->vy < 0)
        {
            p->state = STATE_JUMP;
        }
        else
        {
            p->state = STATE_FALL;
        }
    }
    else if (moved)
    {
        p->state = STATE_WALK;

        /* Walk animation: advance frame every 8 ticks */
        p->walk_timer++;
        if (p->walk_timer >= 8)
        {
            p->walk_timer = 0;
            p->walk_frame++;
            if (p->walk_frame >= 2)
            {
                p->walk_frame = 0;
            }
        }
    }
    else
    {
        p->state = STATE_IDLE;
        p->walk_frame = 0;
        p->walk_timer = 0;
    }

    /* Suppress unused variable warning */
    (void)px_x;
    (void)px_y;

    return 0;  /* Alive */
}

/* ============================================================
 * Player_CheckCoinCollision
 * AABB overlap: player collision box vs coin tile.
 * Coin is 16x16 at (coin.x, coin.y), player box is 14x14
 * offset by 1 pixel from sprite origin.
 * ============================================================ */
s16 Player_CheckCoinCollision(Player* p)
{
    CoinObj* coins;
    u16 count;
    u16 i;
    s16 px, py;
    s16 p_left, p_top, p_right, p_bottom;
    s16 c_left, c_top, c_right, c_bottom;

    px = fp_to_px(p->x);
    py = fp_to_px(p->y);

    /* Player collision box (14x14, centered in 16x16 sprite) */
    p_left   = px;
    p_top    = py;
    p_right  = px + (s16)p->w - 1;
    p_bottom = py + (s16)p->h - 1;

    coins = Map_GetCoins();
    count = Map_GetCoinCount();

    for (i = 0; i < count; i++)
    {
        if (!coins[i].active)
            continue;

        /* Coin AABB (16x16 tile) */
        c_left   = coins[i].x;
        c_top    = coins[i].y;
        c_right  = c_left + TILE_SIZE - 1;
        c_bottom = c_top + TILE_SIZE - 1;

        /* AABB overlap test */
        if (p_right >= c_left && p_left <= c_right &&
            p_bottom >= c_top && p_top <= c_bottom)
        {
            coins[i].active = 0;
            return (s16)i;
        }
    }

    return -1;
}

/* ============================================================
 * Player_CheckGoal
 * ============================================================ */
u8 Player_CheckGoal(Player* p)
{
    s16 px = fp_to_px(p->x);

    if (px >= (s16)GOAL_X)
    {
        return 1;
    }
    return 0;
}

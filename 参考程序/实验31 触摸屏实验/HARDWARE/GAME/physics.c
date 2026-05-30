#include "physics.h"
#include "map.h"
#include "assets.h"

#define START_X_PX 16
#define START_Y_PX (24 * TILE_SIZE - COL_H - 2)

static s16 fp_to_px(s32 fp)
{
    return (s16)(fp >> FP_SHIFT);
}

static u16 px_to_tile(s16 px)
{
    if (px < 0)
    {
        return 0;
    }
    return (u16)(px / TILE_SIZE);
}

static u8 is_solid(u16 col, u16 row)
{
    return (Map_GetTile(col, row) != TILE_EMPTY) ? 1 : 0;
}

void Player_Init(Player* p)
{
    p->x = (s32)START_X_PX << FP_SHIFT;
    p->y = (s32)START_Y_PX << FP_SHIFT;
    p->vx = 0;
    p->vy = 0;
    p->w = COL_W;
    p->h = COL_H;
    p->facing = FACING_RIGHT;
    p->state = STATE_IDLE;
    p->on_ground = 0;
    p->jump_latch = 0;
    p->walk_frame = 0;
    p->walk_timer = 0;
}

static void resolve_x(Player* p)
{
    s16 left, top, right, bottom;
    u16 c_min, c_max, r_min, r_max;
    u16 c, r;

    left = fp_to_px(p->x);
    top = fp_to_px(p->y);
    right = left + (s16)p->w - 1;
    bottom = top + (s16)p->h - 1;

    c_min = px_to_tile(left);
    c_max = px_to_tile(right);
    r_min = px_to_tile(top);
    r_max = px_to_tile(bottom);
    if (r_max >= MAP_ROWS) r_max = MAP_ROWS - 1;

    for (r = r_min; r <= r_max; r++)
    {
        for (c = c_min; c <= c_max; c++)
        {
            if (!is_solid(c, r)) continue;
            if (p->vx > 0)
            {
                p->x = (s32)((s16)(c * TILE_SIZE) - (s16)p->w) << FP_SHIFT;
            }
            else if (p->vx < 0)
            {
                p->x = (s32)((s16)(c * TILE_SIZE + TILE_SIZE)) << FP_SHIFT;
            }
            p->vx = 0;
            return;
        }
    }
}

static void resolve_y(Player* p)
{
    s16 left, top, right, bottom;
    u16 c_min, c_max, r_min, r_max;
    u16 c, r;
    u16 foot_row;

    left = fp_to_px(p->x);
    top = fp_to_px(p->y);
    right = left + (s16)p->w - 1;
    bottom = top + (s16)p->h - 1;

    c_min = px_to_tile(left);
    c_max = px_to_tile(right);
    r_min = px_to_tile(top);
    r_max = px_to_tile(bottom);
    if (r_max >= MAP_ROWS) r_max = MAP_ROWS - 1;

    for (r = r_min; r <= r_max; r++)
    {
        for (c = c_min; c <= c_max; c++)
        {
            if (!is_solid(c, r)) continue;
            if (p->vy > 0)
            {
                p->y = (s32)((s16)(r * TILE_SIZE) - (s16)p->h) << FP_SHIFT;
                p->on_ground = 1;
            }
            else if (p->vy < 0)
            {
                Map_BumpBlock(c, r);
                p->y = (s32)((s16)(r * TILE_SIZE + TILE_SIZE)) << FP_SHIFT;
            }
            p->vy = 0;
            return;
        }
    }

    p->on_ground = 0;
    if (p->vy >= 0)
    {
        bottom = fp_to_px(p->y) + (s16)p->h;
        if (bottom < MAP_HEIGHT_PX)
        {
            foot_row = px_to_tile(bottom);
            for (c = px_to_tile(left); c <= px_to_tile(right); c++)
            {
                if (is_solid(c, foot_row))
                {
                    p->on_ground = 1;
                    break;
                }
            }
        }
    }
}

u8 Player_Update(Player* p, u8 left, u8 right, u8 jump)
{
    u8 moved;
    s16 bottom_px;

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

    if (!jump)
    {
        p->jump_latch = 0;
    }

    if (jump && !p->jump_latch && p->on_ground)
    {
        p->vy = JUMP_VEL;
        p->on_ground = 0;
        p->jump_latch = 1;
    }

    p->vy += GRAVITY;
    if (p->vy > MAX_FALL_SPEED)
    {
        p->vy = MAX_FALL_SPEED;
    }

    p->x += p->vx;
    if (p->x < 0)
    {
        p->x = 0;
        p->vx = 0;
    }
    resolve_x(p);

    p->y += p->vy;
    resolve_y(p);

    bottom_px = fp_to_px(p->y) + (s16)p->h;
    if (bottom_px > MAP_HEIGHT_PX)
    {
        return 1;
    }

    moved = (left || right) ? 1 : 0;
    if (!p->on_ground)
    {
        p->state = (p->vy < 0) ? STATE_JUMP : STATE_FALL;
    }
    else if (moved)
    {
        p->state = STATE_WALK;
        p->walk_timer++;
        if (p->walk_timer >= 8)
        {
            p->walk_timer = 0;
            p->walk_frame = (p->walk_frame + 1) & 1;
        }
    }
    else
    {
        p->state = STATE_IDLE;
        p->walk_frame = 0;
        p->walk_timer = 0;
    }

    return 0;
}

s16 Player_CheckCoinCollision(Player* p)
{
    CoinObj* coins;
    PopupCoin* popup;
    u16 count;
    u16 i;
    s16 px, py;

    px = fp_to_px(p->x);
    py = fp_to_px(p->y);
    coins = Map_GetCoins();
    popup = Map_GetPopupCoin();
    count = Map_GetCoinCount();

    if (popup->active)
    {
        if (px + (s16)p->w - 1 >= popup->x &&
            px <= popup->x + TILE_SIZE - 1 &&
            py + (s16)p->h - 1 >= popup->y &&
            py <= popup->y + TILE_SIZE - 1)
        {
            popup->active = 0;
            return 1000;
        }
    }

    for (i = 0; i < count; i++)
    {
        if (!coins[i].active) continue;
        if (px + (s16)p->w - 1 >= coins[i].x &&
            px <= coins[i].x + TILE_SIZE - 1 &&
            py + (s16)p->h - 1 >= coins[i].y &&
            py <= coins[i].y + TILE_SIZE - 1)
        {
            coins[i].active = 0;
            return (s16)i;
        }
    }

    return -1;
}

u8 Player_CheckGoal(Player* p)
{
    return (fp_to_px(p->x) >= (s16)GOAL_X) ? 1 : 0;
}

#include "input.h"
#include "touch.h"
#include "lcd.h"

#define BTN_LEFT_X1    20
#define BTN_LEFT_Y1    380
#define BTN_LEFT_X2    100
#define BTN_LEFT_Y2    460

#define BTN_RIGHT_X1   120
#define BTN_RIGHT_Y1   380
#define BTN_RIGHT_X2   200
#define BTN_RIGHT_Y2   460

#define BTN_JUMP_X1    680
#define BTN_JUMP_Y1    380
#define BTN_JUMP_X2    780
#define BTN_JUMP_Y2    460

#define BTN_START_X1   300
#define BTN_START_Y1   300
#define BTN_START_X2   500
#define BTN_START_Y2   356

static u8 s_touch_pressed;
static u16 s_touch_x;
static u16 s_touch_y;

static u8 point_in_rect(u16 px, u16 py, u16 x1, u16 y1, u16 x2, u16 y2)
{
    return (px >= x1 && px <= x2 && py >= y1 && py <= y2) ? 1 : 0;
}

void Input_Init(void)
{
    s_touch_pressed = 0;
    s_touch_x = 0;
    s_touch_y = 0;
}

InputState Input_Scan(void)
{
    InputState state;
    u8 i;
    u8 max_points;
    u16 x;
    u16 y;

    state.left = 0;
    state.right = 0;
    state.jump = 0;

    tp_dev.scan(0);
    s_touch_pressed = (tp_dev.sta & TP_PRES_DOWN) ? 1 : 0;
    s_touch_x = tp_dev.x[0];
    s_touch_y = tp_dev.y[0];

    if (!s_touch_pressed)
    {
        return state;
    }

    max_points = (tp_dev.touchtype & 0x80) ? 5 : 1;

    for (i = 0; i < max_points; i++)
    {
        if (!(tp_dev.sta & (1 << i)))
        {
            continue;
        }

        x = tp_dev.x[i];
        y = tp_dev.y[i];
        if (x >= lcddev.width || y >= lcddev.height)
        {
            continue;
        }

        if (point_in_rect(x, y, BTN_LEFT_X1, BTN_LEFT_Y1, BTN_LEFT_X2, BTN_LEFT_Y2))
        {
            state.left = 1;
        }
        if (point_in_rect(x, y, BTN_RIGHT_X1, BTN_RIGHT_Y1, BTN_RIGHT_X2, BTN_RIGHT_Y2))
        {
            state.right = 1;
        }
        if (point_in_rect(x, y, BTN_JUMP_X1, BTN_JUMP_Y1, BTN_JUMP_X2, BTN_JUMP_Y2))
        {
            state.jump = 1;
        }
    }

    return state;
}

u8 Input_TouchAny(void)
{
    return s_touch_pressed;
}

u8 Input_TouchRestart(void)
{
    return s_touch_pressed;
}

u8 Input_TouchStartButton(void)
{
    if (!s_touch_pressed)
    {
        return 0;
    }
    return point_in_rect(s_touch_x, s_touch_y,
                         BTN_START_X1, BTN_START_Y1,
                         BTN_START_X2, BTN_START_Y2);
}

u8 Input_TouchContinueButton(void)
{
    return Input_TouchStartButton();
}

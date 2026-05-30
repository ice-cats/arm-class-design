/**
 * input.c — 输入处理模块实现
 *
 * 通过 GT9147 触摸屏驱动读取触控状态，将触摸坐标映射为
 * 虚拟按键的按下/释放状态。
 */

#include "input.h"
#include "touch.h"

/*=====================================================================
 * 虚拟按键区域定义（横屏 800x480）
 *
 *   屏幕左下角:  [LEFT]  [RIGHT]
 *   屏幕右下角:  [JUMP]
 *
 *   坐标系: 左上角 (0,0), 右下角 (799,479)
 *=====================================================================*/

/* 左移按键矩形 */
#define BTN_LEFT_X1    20
#define BTN_LEFT_Y1    380
#define BTN_LEFT_X2    100
#define BTN_LEFT_Y2    460

/* 右移按键矩形 */
#define BTN_RIGHT_X1   120
#define BTN_RIGHT_Y1   380
#define BTN_RIGHT_X2   200
#define BTN_RIGHT_Y2   460

/* 跳跃按键矩形 */
#define BTN_JUMP_X1    680
#define BTN_JUMP_Y1    380
#define BTN_JUMP_X2    780
#define BTN_JUMP_Y2    460

/*=====================================================================
 * 内部辅助函数
 *=====================================================================*/

/**
 * 判断坐标 (px, py) 是否在矩形区域内
 * 矩形由左上角 (x1, y1) 和右下角 (x2, y2) 定义（包含边界）
 */
static u8 point_in_rect(u16 px, u16 py,
                        u16 x1, u16 y1, u16 x2, u16 y2)
{
    return (px >= x1 && px <= x2 && py >= y1 && py <= y2);
}

/**
 * 读取触摸屏并判断是否有按下
 * 返回 1 表示有触摸，0 表示无触摸
 */
static u8 touch_is_pressed(void)
{
    tp_dev.scan(0);
    return (tp_dev.sta & TP_PRES_DOWN) ? 1 : 0;
}

/*=====================================================================
 * 公开接口实现
 *=====================================================================*/

/**
 * Input_Init — 初始化输入模块
 *
 * 本模块无需额外初始化，触摸屏由 tp_dev.init() 在 main 中完成。
 * 此函数保留接口一致性。
 */
void Input_Init(void)
{
    /* 触摸屏已在 main.c 中通过 tp_dev.init() 初始化 */
}

/**
 * Input_Scan — 扫描输入状态
 *
 * 每帧调用一次。扫描触摸屏，判断触摸点是否落在
 * 虚拟按键区域内，返回三个按键的按下状态。
 *
 * 注意：只检查第一个触摸点 (tp_dev.x[0], tp_dev.y[0])。
 * GT9147 支持多点触控，但虚拟按键只需单点判断即可。
 * 同时按左+跳跃需要两个触摸点，可通过扩展检查
 * tp_dev.x[1]/y[1] 实现，当前版本不做此处理。
 */
InputState Input_Scan(void)
{
    InputState state;
    u16 tx, ty;

    state.left  = 0;
    state.right = 0;
    state.jump  = 0;

    /* 扫描触摸屏 */
    tp_dev.scan(0);

    /* 检查是否有触摸按下 */
    if (!(tp_dev.sta & TP_PRES_DOWN))
    {
        return state;
    }

    /* 获取触摸坐标 */
    tx = tp_dev.x[0];
    ty = tp_dev.y[0];

    /* 判断触摸点是否在各虚拟按键区域内 */
    if (point_in_rect(tx, ty, BTN_LEFT_X1, BTN_LEFT_Y1,
                      BTN_LEFT_X2, BTN_LEFT_Y2))
    {
        state.left = 1;
    }

    if (point_in_rect(tx, ty, BTN_RIGHT_X1, BTN_RIGHT_Y1,
                      BTN_RIGHT_X2, BTN_RIGHT_Y2))
    {
        state.right = 1;
    }

    if (point_in_rect(tx, ty, BTN_JUMP_X1, BTN_JUMP_Y1,
                      BTN_JUMP_X2, BTN_JUMP_Y2))
    {
        state.jump = 1;
    }

    return state;
}

/**
 * Input_TouchAny — 检测任意位置触摸
 *
 * 用于开始界面：玩家触摸屏幕任意位置即开始游戏。
 * 返回 1 表示检测到触摸，0 表示未触摸。
 */
u8 Input_TouchAny(void)
{
    return touch_is_pressed();
}

/**
 * Input_TouchRestart — 检测重新开始触摸
 *
 * 用于胜利/失败界面：玩家触摸屏幕任意位置重新开始。
 * 功能与 Input_TouchAny 相同，语义上用于不同场景。
 * 返回 1 表示检测到触摸，0 表示未触摸。
 */
u8 Input_TouchRestart(void)
{
    return touch_is_pressed();
}

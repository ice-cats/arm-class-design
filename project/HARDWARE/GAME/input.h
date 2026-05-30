/**
 * input.h — 输入处理模块
 *
 * 读取 GT9147 电容触摸屏状态，判断虚拟按键是否被按下，
 * 提供简洁的按键状态查询接口。
 *
 * 虚拟按键布局（横屏 800x480）：
 *   [LEFT]  矩形 (20,380) - (100,460)
 *   [RIGHT] 矩形 (120,380) - (200,460)
 *   [JUMP]  矩形 (680,380) - (780,460)
 */

#ifndef __INPUT_H
#define __INPUT_H

#include "sys.h"

/* 按键状态 */
typedef struct {
    u8 left;   /* 左移 */
    u8 right;  /* 右移 */
    u8 jump;   /* 跳跃 */
} InputState;

/* 初始化输入模块 */
void Input_Init(void);

/* 扫描输入状态（每帧调用一次）
 * 读取触控屏，判断触摸点是否在虚拟按键区域内 */
InputState Input_Scan(void);

/* 检测开始界面的"触摸开始"（任意位置触摸） */
u8 Input_TouchAny(void);

/* 检测"重新开始"触摸（任意位置触摸） */
u8 Input_TouchRestart(void);

#endif

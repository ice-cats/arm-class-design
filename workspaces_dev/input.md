# 模块：INPUT — 输入处理模块

## 状态：COMPLETE

## 实现总结

实现了触控虚拟按键输入处理模块。通过 GT9147 电容触摸屏驱动读取触摸状态，将触摸坐标映射为三个虚拟按键（左移、右移、跳跃）的按下/释放状态。

关键设计决策：
- 只检查第一个触摸点 `tp_dev.x[0]/y[0]`，不处理多点触控
- 使用 `TP_PRES_DOWN (0x80)` 判断触摸按下状态
- `Input_TouchAny()` 和 `Input_TouchRestart()` 功能相同但语义分离，便于未来扩展
- 虚拟按键区域定义为宏常量，便于调整位置

## 创建的文件

- `project/HARDWARE/GAME/input.h` — 输入接口定义（InputState 结构体、函数声明）
- `project/HARDWARE/GAME/input.c` — 输入处理实现（触控扫描、按键区域判断）

## 提供的接口

### 数据类型

```c
typedef struct {
    u8 left;   /* 左移键是否按下 */
    u8 right;  /* 右移键是否按下 */
    u8 jump;   /* 跳跃键是否按下 */
} InputState;
```

### 函数

| 函数 | 签名 | 描述 |
|------|------|------|
| `Input_Init` | `void Input_Init(void)` | 初始化输入模块（无实际操作，保留接口一致性） |
| `Input_Scan` | `InputState Input_Scan(void)` | 扫描触控屏，返回虚拟按键状态（每帧调用） |
| `Input_TouchAny` | `u8 Input_TouchAny(void)` | 检测任意位置触摸（开始界面用） |
| `Input_TouchRestart` | `u8 Input_TouchRestart(void)` | 检测任意位置触摸（胜利/失败界面用） |

### 虚拟按键区域

| 按键 | 矩形 (x1, y1, x2, y2) | 屏幕位置 |
|------|----------------------|----------|
| 左移 | (20, 380, 100, 460) | 左下角 |
| 右移 | (120, 380, 200, 460) | 左下角（左移右侧） |
| 跳跃 | (680, 380, 780, 460) | 右下角 |

## 使用的依赖

- `touch.h` — `tp_dev` 全局触控设备、`TP_PRES_DOWN` 常量、`tp_dev.scan()` 函数
- `sys.h` — 基本类型定义（u8, u16 等）

## 验证

- 触摸左移区域时 `Input_Scan().left == 1`
- 触摸右移区域时 `Input_Scan().right == 1`
- 触摸跳跃区域时 `Input_Scan().jump == 1`
- 不触摸时所有按键状态为 0
- `Input_TouchAny()` 在有触摸时返回 1

## 备注

1. 当前版本不支持多点触控（同时按左+跳跃）。如需支持，可扩展 `Input_Scan()` 检查 `tp_dev.x[1]/y[1]`。
2. 虚拟按键区域坐标为硬编码宏，如需调整位置修改 `BTN_*` 宏即可。
3. 触摸屏驱动本身已做消抖，本模块不做额外消抖处理。

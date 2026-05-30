# 模块：RENDER — 渲染模块

## 状态：COMPLETE

## 实现总结

实现了游戏的全部渲染功能，包括：

1. **摄像机系统** — 水平跟随角色，限制在地图范围内
2. **Sprite 绘制** — 核心函数支持透明色裁剪和屏幕边界裁剪
3. **地图渲染** — 仅绘制摄像机视口内的可见 tile，避免全地图遍历
4. **角色渲染** — 根据朝向（左/右）和状态（站立/行走/跳跃）选择对应 sprite
5. **金币渲染** — 支持 3 帧动画切换
6. **虚拟按键** — 使用 LCD_Fill 绘制彩色矩形区域 + 文字标签
7. **HUD** — 左上角显示金币计数
8. **界面绘制** — 开始、胜利、失败三个界面

### 关键设计决策

- 直接操作帧缓冲 `FB[y * 800 + x]`，不通过 LCD_Color_Fill 逐块刷，减少函数调用开销
- 所有变量声明放在函数开头，兼容 Keil ARMCC V5（不使用 C99 循环内声明）
- 使用 `volatile` 修饰帧缓冲指针，确保编译器不会优化掉写操作
- 角色朝左时使用 assets.h 中预制的 `_l` 系列 sprite（预翻转数据），而非运行时翻转，减少每帧计算量
- `Render_DrawSprite` 和 `Render_DrawSpriteFlipH` 作为独立函数导出，供 game 模块直接调用
- 清屏使用逐像素写入天蓝色 0x87FF，而非 LCD_Clear（LCD_Clear 可能使用不同的帧缓冲区域）

## 创建的文件

- `project/HARDWARE/GAME/render.h` — 渲染接口（Camera 结构体、14 个函数声明）
- `project/HARDWARE/GAME/render.c` — 渲染实现（~450 行）

## 提供的接口

### 数据类型

```c
typedef struct {
    s16 x;        /* 世界 x 坐标（像素） */
    s16 y;        /* 固定为 0（不做纵向滚动） */
    u16 view_w;   /* 视口宽度 = 800 */
    u16 view_h;   /* 视口高度 = 480 */
} Camera;
```

### 函数

| 函数 | 签名 | 描述 |
|------|------|------|
| `Render_InitCamera` | `void Render_InitCamera(Camera* cam)` | 初始化摄像机（位置 0,0，视口 800x480） |
| `Render_UpdateCamera` | `void Render_UpdateCamera(Camera* cam, Player* p)` | 摄像机水平居中跟随角色，限制在地图范围内 |
| `Render_Clear` | `void Render_Clear(void)` | 天蓝色（0x87FF）填充整个帧缓冲 |
| `Render_Map` | `void Render_Map(Camera* cam)` | 绘制可见范围内的地图 tile |
| `Render_Coins` | `void Render_Coins(Camera* cam)` | 绘制 active 状态的金币（带动画帧） |
| `Render_Flag` | `void Render_Flag(Camera* cam)` | 在 GOAL_X 位置绘制终点旗帜 |
| `Render_Player` | `void Render_Player(Camera* cam, Player* p)` | 根据角色状态/朝向绘制对应 sprite |
| `Render_VirtualButtons` | `void Render_VirtualButtons(void)` | 绘制三个虚拟按键（蓝/绿/红矩形 + 文字） |
| `Render_HUD` | `void Render_HUD(u16 coins, u16 total)` | 左上角显示金币计数 |
| `Render_StartScreen` | `void Render_StartScreen(void)` | 天蓝色背景 + "MARIO LITE" + "TOUCH TO START" |
| `Render_WinScreen` | `void Render_WinScreen(u16 coins, u16 total)` | 绿色背景 + "YOU WIN!" + 金币统计 |
| `Render_GameOverScreen` | `void Render_GameOverScreen(void)` | 红色背景 + "GAME OVER" + "TOUCH TO RESTART" |
| `Render_DrawSprite` | `void Render_DrawSprite(s16 dx, s16 dy, u16 w, u16 h, const u16* src)` | 绘制带透明色的 sprite（核心） |
| `Render_DrawSpriteFlipH` | `void Render_DrawSpriteFlipH(s16 dx, s16 dy, u16 w, u16 h, const u16* src)` | 绘制水平翻转的 sprite |

### 虚拟按键区域

| 按键 | 矩形 (x1, y1, x2, y2) | 颜色 |
|------|----------------------|------|
| 左移 | (20, 380, 100, 460) | 蓝色 (BLUE) |
| 右移 | (120, 380, 200, 460) | 绿色 (GREEN) |
| 跳跃 | (680, 380, 780, 460) | 红色 (RED) |

与 input.h 中定义的按键区域一致。

## 使用的依赖

| 依赖模块 | 消费的接口 |
|----------|-----------|
| `assets.h` | `SPRITE_TRANSPARENT`, `TILE_SIZE`, `SPR_W`, `SPR_H`, `FLAG_W`, `FLAG_H`, 全部 sprite 数组 |
| `map.h` | `MAP_WIDTH_PX`, `MAP_COLS`, `MAP_ROWS`, `TILE_GROUND`, `TILE_EMPTY`, `GOAL_X`, `Map_GetTile()`, `Map_GetCoins()`, `Map_GetCoinCount()`, `CoinObj` |
| `physics.h` | `Player`, `FP_SHIFT`, `Facing`, `PlayerState`, `STATE_IDLE/WALK/JUMP/FALL`, `FACING_LEFT/RIGHT` |
| `lcd.h` | `LCD_Clear()`, `LCD_Fill()`, `LCD_ShowString()`, `LCD_ShowNum()`, `POINT_COLOR`, `BACK_COLOR`, 颜色常量 (WHITE, RED, GREEN, BLUE, YELLOW, BLACK) |

## 验证

1. **函数声明/定义匹配**：render.h 中 14 个函数声明在 render.c 中全部有对应实现 — PASS
2. **ARMCC V5 兼容性**：所有 for 循环使用预声明变量，无 C99 循环内声明 — PASS
3. **透明色处理**：DrawSprite 和 DrawSpriteFlipH 正确跳过 SPRITE_TRANSPARENT 像素 — PASS
4. **屏幕裁剪**：负坐标和超出屏幕的像素被正确跳过 — PASS
5. **摄像机边界**：摄像机 x 坐标限制在 [0, MAP_WIDTH_PX - SCREEN_W] 范围内 — PASS
6. **虚拟按键区域**：与 input.h 中定义的坐标完全一致 — PASS
7. **金币帧选择**：frame 0/1/2 分别映射到 spr_coin_1/2/3 — PASS
8. **角色 sprite 选择**：facing + state 组合正确映射到 8 个角色 sprite — PASS

## 备注

1. **Render_Clear 性能**：当前使用逐像素写入填充 800x480=384000 个像素。在 216MHz Cortex-M7 上约需 2-3ms。如需优化可使用 DMA2D 硬件填充，或改为只清除上一帧角色/金币区域（脏矩形优化）。

2. **角色 sprite 使用预翻转数据**：assets.h 中已有 `spr_mario_stand_l/walk_l1/walk_l2/jump_l` 等预制翻转 sprite，因此 `Render_Player` 中面朝左时直接使用这些 sprite，不调用 `Render_DrawSpriteFlipH`。`Render_DrawSpriteFlipH` 保留为通用接口供其他场景使用。

3. **LCD_ShowString 的 BACK_COLOR**：LCD_ShowString 使用全局变量 `BACK_COLOR` 作为文字背景色。在绘制虚拟按键文字前设置了对应的 `BACK_COLOR`，在 HUD 和界面中也设置了 `BACK_COLOR = SKY_COLOR` 或对应背景色，确保文字背景与界面背景一致。

4. **旗帜位置**：旗帜 y 坐标计算为 `480 - 32 - 16 = 432`，即旗帜底部对齐 row 27 顶部（y=464 - FLAG_H = 432）。如需调整可在 Render_Flag 中修改。

5. **帧缓冲类型转换**：`FB[(u32)sy * SCREEN_W + sx]` 中使用 `(u32)` 强制转换防止 s16 乘法溢出。800*480 = 384000，在 u16 范围内（65535）会溢出，必须用 u32。

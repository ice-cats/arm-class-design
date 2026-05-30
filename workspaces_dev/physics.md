# 模块：PHYSICS — 物理与碰撞模块

## 状态：COMPLETE

## 实现总结

实现了角色运动物理模拟（重力、跳跃、水平移动）和基于 tile 的碰撞检测系统。

关键设计决策：
- **定点数运算**：所有坐标和速度使用 x256 定点数（FP_SHIFT=8），避免浮点运算，兼容 Cortex-M7 无 FPU 场景
- **碰撞箱 14x14**：比 16x16 sprite 小 1 像素，居中偏移，手感更好
- **分离轴碰撞**：先更新 X 并解析水平碰撞，再更新 Y 并解析垂直碰撞，避免对角穿透
- **on_ground 检测**：在垂直碰撞解析后，检查脚下方 1 像素处是否有 solid tile，确保边缘不滑落
- **无惯性水平移动**：松开按键时 vx 立即归零，控制简洁
- **ARMCC V5 兼容**：所有变量声明在块顶部，无 C99 混合声明

## 创建的文件

- `project/HARDWARE/GAME/physics.h` — 角色状态结构体、物理常量、函数声明
- `project/HARDWARE/GAME/physics.c` — 物理模拟、碰撞检测、金币/胜利判定实现

## 提供的接口

### 数据类型

```c
typedef enum { FACING_RIGHT = 0, FACING_LEFT = 1 } Facing;
typedef enum { STATE_IDLE = 0, STATE_WALK, STATE_JUMP, STATE_FALL } PlayerState;

typedef struct {
    s32 x, y;           /* 世界坐标（定点数，像素 x FP_SCALE） */
    s32 vx, vy;         /* 速度（定点数） */
    u16 w, h;           /* 碰撞箱（像素），COL_W=14, COL_H=14 */
    Facing facing;
    PlayerState state;
    u8  on_ground;
    u16 walk_frame;
    u16 walk_timer;
} Player;
```

### 常量

| 常量 | 值 | 说明 |
|------|-----|------|
| `FP_SHIFT` | 8 | 定点数小数位 |
| `FP_SCALE` | 256 | 定点数缩放因子 |
| `GRAVITY` | 6 | 重力加速度（定点数/帧） |
| `JUMP_VEL` | -180 | 跳跃初速度（定点数，负=向上） |
| `MOVE_SPEED` | 80 | 水平速度（定点数/帧） |
| `MAX_FALL_SPEED` | 4096 | 最大下落速度（16<<8） |
| `COL_W` | 14 | 碰撞箱宽度（像素） |
| `COL_H` | 14 | 碰撞箱高度（像素） |

### 函数

| 函数 | 签名 | 描述 |
|------|------|------|
| `Player_Init` | `void Player_Init(Player* p)` | 初始化角色到起始位置 (16, 430) |
| `Player_Update` | `u8 Player_Update(Player* p, u8 left, u8 right, u8 jump)` | 处理输入+物理更新，返回 1=死亡 |
| `Player_CheckCoinCollision` | `s16 Player_CheckCoinCollision(Player* p)` | 检测金币 AABB 碰撞，返回金币索引或 -1 |
| `Player_CheckGoal` | `u8 Player_CheckGoal(Player* p)` | 检测是否到达 GOAL_X，返回 1=到达 |

## 使用的依赖

- `sys.h` — 基本类型（s32, u16, s16 等）
- `map.h` — `Map_GetTile()`, `Map_GetCoins()`, `Map_GetCoinCount()`, `TILE_GROUND`, `TILE_EMPTY`, `MAP_ROWS`, `MAP_HEIGHT_PX`, `GOAL_X`, `CoinObj`
- `assets.h` — `TILE_SIZE`（用于 tile 坐标转换和金币 AABB 尺寸）

## 验证

- 所有函数声明和定义一致
- 无 C99 特性（变量声明全在块顶部）
- 碰撞逻辑覆盖：水平推回、垂直推回、on_ground 脚下检测
- 死亡判定：bottom_px > MAP_HEIGHT_PX（480）
- 胜利判定：px >= GOAL_X（2352）
- 金币碰撞：AABB 重叠检测，active=1 才检测，碰撞后设 active=0

## 备注

1. **MOVE_SPEED = 80（定点数）**：对应每帧约 0.31 像素，30 FPS 下约 9.4 像素/秒。这个值在定点数系统中偏小，如果实际运行感觉移动太慢，可调大到 256-512（约 1-2 像素/帧）。
2. **起始位置**：角色初始在 x=16px, y=430px（地面 row 28 上方 2 像素处）。
3. **碰撞箱 vs sprite**：sprite 16x16，碰撞箱 14x14，1 像素 inset。碰撞箱左上角与 sprite 左上角对齐（不是居中），这样视觉上角色脚部接触地面更自然。
4. **r_min 可能溢出**：当角色 y < 0 时，px_to_row 返回 0，r_min=0 而 r_max 可能也较小，循环安全。Map_GetTile 对越界坐标返回 TILE_EMPTY。
5. **金币碰撞不检查 active 数量**：遍历 Map_GetCoinCount() 返回的全部金币，active=0 的跳过。

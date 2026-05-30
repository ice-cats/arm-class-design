# 模块：MAP — 地图数据模块

## 状态：COMPLETE

## 实现总结

实现了游戏地图的 tile 数据、金币对象管理和地图查询接口。地图为 150 列 x 30 行（2400x480 像素，16px/tile），包含地面、浮空平台、金币和终点区域。

关键设计决策：
- 地面数据存储在 `map_data[30][150]` 静态数组中，空行省略初始化（C 语言自动置零）
- 浮空平台通过独立的 `platforms[]` 覆盖表查询，避免在大型数组中手动标注每个平台 tile
- `Map_GetTile()` 先查平台覆盖表（8 项，O(n) 但 n 极小），再查 map_data
- 金币初始位置存储在 `coin_init_x/y` 常量数组中，`Map_Reset()` 从中恢复
- 不使用 GCC range initializer，兼容 Keil ARMCC V5

## 地图设计

### 地面布局
- Row 28-29（底部 2 行）为连续地面
- 4 个缺口（坑）：
  - 缺口 1: cols 25-26（2 格宽）
  - 缺口 2: cols 50-52（3 格宽）
  - 缺口 3: cols 75-76（2 格宽）
  - 缺口 4: cols 100-102（3 格宽）

### 浮空平台（8 个）
| 平台 | 列范围 | 行 | 宽度 | 说明 |
|------|--------|-----|------|------|
| A | 25-28 | 26 | 4 | 标准高度，跨越缺口 1 |
| B | 37-40 | 26 | 4 | 标准高度 |
| C | 53-57 | 25 | 5 | 较高位置 |
| D | 70-73 | 26 | 4 | 标准高度 |
| E | 85-89 | 26 | 5 | 标准高度 |
| F | 100-103 | 25 | 4 | 较高位置，跨越缺口 4 |
| G | 115-119 | 26 | 5 | 标准高度 |
| H | 130-134 | 25 | 5 | 较高位置 |

### 金币分布（20 个）
- 4 个在地面起始区上方（cols 6, 10, 14, 18）
- 12 个在平台上方（每平台 1-2 个）
- 2 个在跳跃路径上（缺口上方，cols 50, 76）
- 1 个在终点前（col 143）
- 1 个在终点区域（col 143）

## 创建的文件

- `project/HARDWARE/GAME/map.h` — 地图类型定义、接口声明
- `project/HARDWARE/GAME/map.c` — 地图数据数组、金币数据、查询函数实现

## 提供的接口

### 数据类型

```c
typedef struct {
    s16 x;      /* 世界坐标 x（像素） */
    s16 y;      /* 世界坐标 y（像素） */
    u8  active; /* 1=存在, 0=已收集 */
    u8  frame;  /* 动画帧 0/1/2 */
} CoinObj;
```

### 常量

| 常量 | 值 | 说明 |
|------|-----|------|
| `MAP_WIDTH_PX` | 2400 | 地图总宽度（像素） |
| `MAP_HEIGHT_PX` | 480 | 地图总高度（像素） |
| `MAP_COLS` | 150 | 地图列数 |
| `MAP_ROWS` | 30 | 地图行数 |
| `TILE_EMPTY` | 0 | 空 tile |
| `TILE_GROUND` | 1 | 地面/平台 tile |
| `MAX_COINS` | 30 | 金币数组容量上限（map.h 中定义） |
| `COIN_COUNT` | 20 | 实际使用的金币数量（map.c 内部） |
| `GOAL_X` | 2352 | 终点 X 坐标 |

### 函数

| 函数 | 签名 | 描述 |
|------|------|------|
| `Map_GetTile` | `u8 Map_GetTile(u16 col, u16 row)` | 获取指定 tile 坐标的类型 |
| `Map_GetCoins` | `CoinObj* Map_GetCoins(void)` | 获取金币数组指针 |
| `Map_GetCoinCount` | `u16 Map_GetCoinCount(void)` | 获取金币总数（MAX_COINS） |
| `Map_Reset` | `void Map_Reset(void)` | 重置所有金币为 active 状态 |
| `Map_UpdateCoins` | `void Map_UpdateCoins(void)` | 更新金币动画帧（每 10 帧切换） |

## 使用的依赖

- `sys.h` — 基本类型定义（u8, u16, s16 等）

## 验证

- `map_data` 每行恰好 150 个元素
- 地面缺口位置正确：cols 25-26, 50-52, 75-76, 100-102
- 8 个平台位置和宽度正确
- 20 个金币初始位置正确
- `Map_GetTile()` 对边界外坐标返回 TILE_EMPTY
- `Map_GetTile()` 对平台区域返回 TILE_GROUND
- `Map_Reset()` 将所有金币恢复为 active

## 备注

1. `MAX_COINS` 定义为 30（map.h 中），是金币数组的容量上限。实际使用 `COIN_COUNT = 20` 个金币（map.c 内部定义）。`Map_GetCoinCount()` 返回 COIN_COUNT。
2. 平台通过覆盖表查询而非 map_data 直接存储，这样调整平台位置只需修改 `platforms[]` 数组，无需重新生成 150 列的行数据。
3. 金币动画帧由 `Map_UpdateCoins()` 中的 `anim_counter` 控制切换速度（每 10 帧切换一次）。在 30 FPS 下约每 0.33 秒切换一帧。
4. `GOAL_X` 定义为 `MAP_WIDTH_PX - 48`，即 x=2352（col 147），为终点旗帜的位置。
5. coins 数组大小为 MAX_COINS (30)，但只有前 COIN_COUNT (20) 个被初始化和使用。其余 10 个保持零初始化状态（active=0）。

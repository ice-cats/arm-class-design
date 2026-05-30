# 项目详细计划 — ATK4384 触控横版跳跃小游戏 (MarioLite)

## 概述
基于 STM32F767 + ATK4384 800x480 RGB LCD，实现一个横版跳跃小游戏。玩家通过触控虚拟按键控制角色左右移动和跳跃，在 tile-based 横向滚动地图上收集金币、到达终点。代码以模块化方式组织在 `HARDWARE/GAME/` 目录下，素材由 Python 脚本从 PNG 转换为 RGB565 C 数组。

---

## 模块列表

### 模块 1：ASSETS — 素材数据模块
- **职责**：提供所有游戏 sprite 的 RGB565 像素数据和尺寸常量。由 Python 脚本自动生成，不手动编写。
- **依赖**：无
- **输入**：`graphics/` 目录下的 PNG 素材文件
- **输出**：
  - 每个 sprite 的 `const u16[]` 数组（存储在 Flash）
  - 每个 sprite 的宽高常量（`#define`）
  - 透明色常量 `SPRITE_TRANSPARENT`（0xF81F，品红）
- **待创建文件**：
  - `project/HARDWARE/GAME/assets.h` — 外部声明、尺寸宏、透明色定义
  - `project/HARDWARE/GAME/assets.c` — 实际 RGB565 像素数据数组
  - `project/tools/sprite_converter.py` — Python 素材转换脚本
- **素材清单（从 PNG 裁剪）**：

  | Sprite 名称 | 来源 PNG | 裁剪区域（预估） | 尺寸 | 说明 |
  |-------------|----------|-----------------|------|------|
  | `SPR_MARIO_STAND_R` | mario_bros.png | 小马里奥站立（面朝右） | 16x16 | 默认站立姿态 |
  | `SPR_MARIO_WALK_R1` | mario_bros.png | 小马里奥行走帧1（面朝右） | 16x16 | 行走动画 |
  | `SPR_MARIO_WALK_R2` | mario_bros.png | 小马里奥行走帧2（面朝右） | 16x16 | 行走动画 |
  | `SPR_MARIO_JUMP_R` | mario_bros.png | 小马里奥跳跃（面朝右） | 16x16 | 跳跃姿态 |
  | `SPR_MARIO_STAND_L` | (镜像翻转) | 水平翻转 STAND_R | 16x16 | 面朝左 |
  | `SPR_MARIO_WALK_L1` | (镜像翻转) | 水平翻转 WALK_R1 | 16x16 | 行走动画 |
  | `SPR_MARIO_WALK_L2` | (镜像翻转) | 水平翻转 WALK_R2 | 16x16 | 行走动画 |
  | `SPR_MARIO_JUMP_L` | (镜像翻转) | 水平翻转 JUMP_R | 16x16 | 跳跃姿态 |
  | `SPR_GROUND` | tile_set.png | 地面砖块 | 16x16 | 地面/平台 tile |
  | `SPR_COIN_1` | item_objects.png | 金币动画帧1 | 16x16 | 金币旋转动画 |
  | `SPR_COIN_2` | item_objects.png | 金币动画帧2 | 16x16 | 金币旋转动画 |
  | `SPR_COIN_3` | item_objects.png | 金币动画帧3 | 16x16 | 金币旋转动画 |
  | `SPR_FLAG` | item_objects.png | 终点旗帜 | 16x32 | 终点标志 |
  | `SPR_SKY` | (纯色) | — | 16x16 | 天空填充 tile（浅蓝色） |

  > 注：裁剪区域需要根据实际 PNG 文件中 sprite 的位置确认，Python 脚本应支持通过命令行参数指定裁剪坐标。

- **接口定义（C 函数原型）**：
  ```c
  /* assets.h */
  #define SPRITE_TRANSPARENT  0xF81F   /* 品红，RGB565 */
  #define TILE_SIZE           16       /* tile 尺寸 16x16 */
  #define SPR_W               16       /* 角色 sprite 宽 */
  #define SPR_H               16       /* 角色 sprite 高 */
  #define FLAG_W              16       /* 旗帜宽 */
  #define FLAG_H              32       /* 旗帜高 */

  /* 角色 sprite（面朝右） */
  extern const u16 spr_mario_stand_r[SPR_W * SPR_H];
  extern const u16 spr_mario_walk_r1[SPR_W * SPR_H];
  extern const u16 spr_mario_walk_r2[SPR_W * SPR_H];
  extern const u16 spr_mario_jump_r[SPR_W * SPR_H];

  /* 角色 sprite（面朝左） */
  extern const u16 spr_mario_stand_l[SPR_W * SPR_H];
  extern const u16 spr_mario_walk_l1[SPR_W * SPR_H];
  extern const u16 spr_mario_walk_l2[SPR_W * SPR_H];
  extern const u16 spr_mario_jump_l[SPR_W * SPR_H];

  /* tile sprite */
  extern const u16 spr_ground[TILE_SIZE * TILE_SIZE];
  extern const u16 spr_sky[TILE_SIZE * TILE_SIZE];

  /* 金币 sprite */
  extern const u16 spr_coin_1[TILE_SIZE * TILE_SIZE];
  extern const u16 spr_coin_2[TILE_SIZE * TILE_SIZE];
  extern const u16 spr_coin_3[TILE_SIZE * TILE_SIZE];

  /* 终点旗帜 */
  extern const u16 spr_flag[FLAG_W * FLAG_H];
  ```

- **验收标准**：
  - Python 脚本能从指定 PNG 裁剪指定区域，输出 RGB565 C 数组到 `.c` 文件
  - 生成的 `.c` 文件能在 Keil 中编译通过
  - 每个数组大小 = 宽 x 高 个 u16 元素
  - 透明色像素值恰好为 0xF81F
  - 镜像翻转 sprite 数据正确（手动或脚本自动翻转）

---

### 模块 2：MAP — 地图数据模块
- **职责**：定义游戏地图的 tile 二维数组，管理金币对象数组，提供地图查询接口。
- **依赖**：ASSETS（引用 tile 尺寸常量）
- **输入**：无（数据硬编码）
- **输出**：地图 tile 数组、金币对象数组、地图查询函数
- **待创建文件**：
  - `project/HARDWARE/GAME/map.h` — 地图类型定义、地图查询接口
  - `project/HARDWARE/GAME/map.c` — 地图数据数组、金币数据、查询函数实现
- **数据结构**：
  ```c
  /* map.h */

  /* 地图像素尺寸 */
  #define MAP_WIDTH_PX     2400    /* 地图总宽度（像素）= 150 tiles */
  #define MAP_HEIGHT_PX    480     /* 地图总高度（像素）= 30 tiles */
  #define MAP_COLS         (MAP_WIDTH_PX / TILE_SIZE)   /* 150 */
  #define MAP_ROWS         (MAP_HEIGHT_PX / TILE_SIZE)  /* 30 */

  /* Tile 类型枚举 */
  typedef enum {
      TILE_EMPTY = 0,     /* 空（天空） */
      TILE_GROUND,        /* 地面/平台砖块 */
      TILE_MAX
  } TileType;

  /* 金币对象 */
  #define MAX_COINS        30      /* 最大金币数量 */
  typedef struct {
      s16 x;              /* 世界坐标 x（像素） */
      s16 y;              /* 世界坐标 y（像素） */
      u8  active;         /* 1=未收集，0=已收集 */
      u8  frame;          /* 当前动画帧 0/1/2 */
  } CoinObj;

  /* 终点区域 */
  #define GOAL_X           (MAP_WIDTH_PX - 48)  /* 终点旗帜 x 坐标 */
  ```
- **接口定义（C 函数原型）**：
  ```c
  /* map.h */

  /* 获取指定 tile 坐标处的 tile 类型 */
  TileType Map_GetTile(u16 col, u16 row);

  /* 获取金币数组指针和数量 */
  CoinObj* Map_GetCoins(void);
  u16      Map_GetCoinCount(void);

  /* 重置地图状态（重新开始游戏时调用） */
  void     Map_Reset(void);

  /* 更新金币动画帧（每帧调用） */
  void     Map_UpdateCoins(void);
  ```

- **地图设计要点**：
  - 地图宽度 ~2400px（150 tiles），高度 30 tiles（480px）
  - 底部 2 行（row 28-29）为连续地面
  - 中部放置浮空平台（3-5 tiles 宽），间隔跳跃距离
  - 金币放置在平台上方、跳跃路径上
  - 终点旗帜在地图最右侧
  - 地面留有缺口（坑），角色掉入则失败

- **验收标准**：
  - `map_data[30][150]` 数组正确表示地图布局
  - `Map_GetTile()` 能正确返回任意坐标的 tile 类型
  - 金币数组包含所有金币的初始位置
  - `Map_Reset()` 能将所有金币恢复为 active 状态
  - 地图在视觉上可玩（有连续地面、浮空平台、坑、金币分布合理）

---

### 模块 3：PHYSICS — 物理与碰撞模块
- **职责**：角色运动物理模拟（重力、速度、跳跃）、AABB 碰撞检测、角色与地图/金币的碰撞处理。
- **依赖**：MAP（查询 tile 类型、金币数据）
- **输入**：触控按键状态、地图数据
- **输出**：角色位置和状态更新
- **待创建文件**：
  - `project/HARDWARE/GAME/physics.h` — 角色状态结构体、物理接口
  - `project/HARDWARE/GAME/physics.c` — 物理模拟、碰撞检测实现
- **数据结构**：
  ```c
  /* physics.h */

  /* 物理常量 */
  #define GRAVITY          6       /* 重力加速度（像素/帧^2，定点数 x256） */
  #define JUMP_VEL         (-180)  /* 跳跃初速度（像素/帧，定点数 x256，负=向上） */
  #define MOVE_SPEED       3       /* 水平移动速度（像素/帧） */
  #define MAX_FALL_SPEED   256*16  /* 最大下落速度（防止穿墙） */

  /* 定点数缩放 */
  #define FP_SHIFT         8       /* 定点数小数位 */
  #define FP_SCALE         (1 << FP_SHIFT)

  /* 角色朝向 */
  typedef enum {
      FACING_RIGHT = 0,
      FACING_LEFT  = 1
  } Facing;

  /* 角色状态 */
  typedef enum {
      STATE_IDLE = 0,     /* 站立不动 */
      STATE_WALK,         /* 行走 */
      STATE_JUMP,         /* 跳跃中（上升） */
      STATE_FALL          /* 下落中 */
  } PlayerState;

  /* 角色结构体 */
  typedef struct {
      s32 x;              /* 世界坐标 x（定点数，像素 x FP_SCALE） */
      s32 y;              /* 世界坐标 y（定点数，像素 x FP_SCALE） */
      s32 vx;             /* 水平速度（定点数） */
      s32 vy;             /* 垂直速度（定点数） */
      u16 w;              /* 碰撞箱宽（像素） */
      u16 h;              /* 碰撞箱高（像素） */
      Facing facing;      /* 朝向 */
      PlayerState state;  /* 状态 */
      u8  on_ground;      /* 是否站在地面上 */
      u16 walk_frame;     /* 行走动画帧计数器 */
      u16 walk_timer;     /* 行走动画帧定时器 */
  } Player;

  /* AABB 矩形 */
  typedef struct {
      s16 x, y;           /* 左上角（像素） */
      u16 w, h;           /* 宽高（像素） */
  } AABB;
  ```

- **接口定义（C 函数原型）**：
  ```c
  /* physics.h */

  /* 初始化/重置角色到起始位置 */
  void Player_Init(Player* p);

  /* 处理输入并更新角色物理状态（每帧调用一次）
   * 参数：left=左移按键是否按下，right=右移按键是否按下，jump=跳跃按键是否按下
   * 返回：1=角色死亡（掉出地图），0=正常 */
  u8   Player_Update(Player* p, u8 left, u8 right, u8 jump);

  /* 检测角色与金币碰撞，返回收集的金币索引（-1=无碰撞）
   * 会自动将碰撞到的金币标记为 inactive */
  s16  Player_CheckCoinCollision(Player* p);

  /* 检测角色是否到达终点
   * 返回：1=到达终点，0=未到达 */
  u8   Player_CheckGoal(Player* p);
  ```

- **物理实现要点**：
  - 使用定点数（x256）避免浮点运算，提高性能
  - 水平移动：按下方向键设置 vx，松开时 vx 归零（无惯性，简化控制）
  - 跳跃：仅在 on_ground=1 时允许跳跃，设置 vy = JUMP_VEL
  - 重力：每帧 vy += GRAVITY
  - 碰撞检测（tile-based）：
    1. 先更新 x 坐标，检测水平方向 tile 碰撞，回退 x
    2. 再更新 y 坐标，检测垂直方向 tile 碰撞，回退 y
    3. 落在 tile 上方时设置 on_ground=1
  - 角色与 tile 的 AABB 碰撞：角色碰撞箱 vs tile 矩形
  - 金币碰撞：简单 AABB 重叠检测
  - 死亡条件：角色 y 坐标（底部）> MAP_HEIGHT_PX

- **验收标准**：
  - 角色能在地面上左右移动
  - 按跳跃键角色能起跳，重力将其拉回地面
  - 角色不能穿过地面或平台砖块
  - 角色踩在平台边缘时不会滑落（AABB 正确阻挡）
  - 角色碰到金币时金币消失
  - 角色掉入坑中（y > 480）时返回死亡标志
  - 角色到达地图最右侧时返回胜利标志
  - 在 216MHz Cortex-M7 上每帧物理计算耗时 < 1ms

---

### 模块 4：RENDER — 渲染模块
- **职责**：负责所有屏幕绘制操作，包括 sprite 绘制（带透明色）、地图 tile 绘制、UI 文字绘制、虚拟按键绘制。
- **依赖**：ASSETS（sprite 数据）、MAP（地图数据、金币数据）、PHYSICS（角色状态）
- **输入**：游戏状态（角色位置、金币状态、摄像机偏移）
- **输出**：帧缓冲中的像素数据
- **待创建文件**：
  - `project/HARDWARE/GAME/render.h` — 渲染接口
  - `project/HARDWARE/GAME/render.c` — 渲染实现
- **接口定义（C 函数原型）**：
  ```c
  /* render.h */

  /* 摄像机结构体 */
  typedef struct {
      s16 x;              /* 摄像机左上角世界 x 坐标（像素） */
      s16 y;              /* 固定为 0（不做纵向滚动） */
      u16 view_w;         /* 视口宽度 = 800 */
      u16 view_h;         /* 视口高度 = 480 */
  } Camera;

  /* 初始化摄像机 */
  void Render_InitCamera(Camera* cam);

  /* 更新摄像机位置，使其跟随角色（仅横向，居中角色） */
  void Render_UpdateCamera(Camera* cam, Player* p);

  /* 清屏（用天空色填充） */
  void Render_Clear(void);

  /* 绘制地图背景（可见范围内的 tile）
   * 只绘制摄像机视口范围内的 tile，超出地图的部分用天空色 */
  void Render_Map(Camera* cam);

  /* 绘制金币（带动画帧切换） */
  void Render_Coins(Camera* cam);

  /* 绘制角色 sprite（根据状态和朝向选择对应 sprite） */
  void Render_Player(Camera* cam, Player* p);

  /* 绘制终点旗帜 */
  void Render_Flag(Camera* cam);

  /* 绘制虚拟按键（固定在屏幕底部左右两侧） */
  void Render_VirtualButtons(void);

  /* 绘制 HUD：金币计数 */
  void Render_HUD(u16 coins_collected, u16 total_coins);

  /* 绘制开始界面 */
  void Render_StartScreen(void);

  /* 绘制胜利界面 */
  void Render_WinScreen(u16 coins_collected, u16 total_coins);

  /* 绘制失败界面 */
  void Render_GameOverScreen(void);

  /* 绘制带透明色的 sprite（核心函数）
   * 将 src 数据绘制到帧缓冲 (dst_x, dst_y)，跳过 SPRITE_TRANSPARENT 像素 */
  void Render_DrawSprite(s16 dst_x, s16 dst_y, u16 w, u16 h, const u16* src);

  /* 绘制 sprite 水平翻转版本（用于面朝左的角色）
   * 在绘制时逐行水平镜像，跳过 SPRITE_TRANSPARENT 像素 */
  void Render_DrawSpriteFlipH(s16 dst_x, s16 dst_y, u16 w, u16 h, const u16* src);
  ```

- **渲染实现要点**：
  - 帧缓冲地址：`(u16*)0xC0000000`，格式 `u16[480][800]`
  - 直接写帧缓冲（LTDC 自动扫描输出），不使用 LCD_Color_Fill 逐块刷
  - 帧缓冲索引：`fb[y * 800 + x]`
  - `Render_DrawSprite()` 核心逻辑：
    ```c
    for (row = 0; row < h; row++) {
        s16 screen_y = dst_y + row;
        if (screen_y < 0 || screen_y >= 480) continue;
        for (col = 0; col < w; col++) {
            s16 screen_x = dst_x + col;
            if (screen_x < 0 || screen_x >= 800) continue;
            u16 pixel = src[row * w + col];
            if (pixel != SPRITE_TRANSPARENT) {
                fb[screen_y * 800 + screen_x] = pixel;
            }
        }
    }
    ```
  - `Render_DrawSpriteFlipH()` 与上面类似，但列索引反向：`src[row * w + (w-1-col)]`
  - 地图渲染：根据摄像机偏移计算可见 tile 范围（start_col ~ end_col），只绘制可见 tile
  - 虚拟按键区域：
    - 左移：屏幕左下角，矩形区域 (20, 400, 80, 60)
    - 右移：屏幕左下角，矩形区域 (120, 400, 80, 60)
    - 跳跃：屏幕右下角，矩形区域 (680, 400, 100, 60)
    - 按下时用深色高亮，松开时用浅色
  - HUD 使用 `LCD_ShowString()` 和 `LCD_ShowNum()` 绘制

- **验收标准**：
  - 地图 tile 正确绘制在屏幕上，摄像机滚动时 tile 位置正确
  - 角色 sprite 正确绘制，透明色不覆盖背景
  - 角色面朝左时 sprite 水平翻转显示
  - 金币动画帧正确切换
  - 虚拟按键在屏幕底部正确绘制
  - 金币计数正确显示
  - 开始/胜利/失败界面文字正确显示
  - 无明显闪烁（帧率 >= 30 FPS）

---

### 模块 5：INPUT — 输入处理模块
- **职责**：读取触控状态，判断虚拟按键是否被按下，提供简洁的按键状态查询接口。
- **依赖**：无（直接使用 touch.h 的 tp_dev）
- **输入**：触控屏原始坐标（tp_dev.x[0], tp_dev.y[0], tp_dev.sta）
- **输出**：左/右/跳跃三个布尔按键状态
- **待创建文件**：
  - `project/HARDWARE/GAME/input.h` — 输入接口
  - `project/HARDWARE/GAME/input.c` — 输入处理实现
- **虚拟按键布局**：
  ```
  +--------------------------------------------------+
  |                                                  |
  |               游戏画面区域                        |
  |                                                  |
  +--------+--------+------------------+--------+----+
  | [LEFT] | [RIGHT]|                  | [JUMP] |    |
  | 20,400 | 120,400|                  |680,400 |    |
  |  80x60 |  80x60 |                  | 100x60 |    |
  +--------+--------+------------------+--------+----+
  ```
- **接口定义（C 函数原型）**：
  ```c
  /* input.h */

  /* 按键状态结构体 */
  typedef struct {
      u8 left;            /* 左移键是否按下 */
      u8 right;           /* 右移键是否按下 */
      u8 jump;            /* 跳跃键是否按下 */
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
  ```

- **实现要点**：
  - 调用 `tp_dev.scan(0)` 获取触控数据
  - 通过 `tp_dev.sta & TP_PRES_DOWN` 判断是否有触摸
  - 判断 `tp_dev.x[0]` 和 `tp_dev.y[0]` 是否落在虚拟按键矩形区域内
  - 支持同时按左+跳跃（多点触控用 `tp_dev.sta` 的 bit0~bit4 判断）
  - 输入消抖：可选，触控 IC 本身已做消抖

- **验收标准**：
  - 触摸左移区域时 `Input_Scan().left == 1`
  - 触摸右移区域时 `Input_Scan().right == 1`
  - 触摸跳跃区域时 `Input_Scan().jump == 1`
  - 不触摸时所有按键状态为 0
  - 同时触摸两个区域时两个按键都为 1

---

### 模块 6：GAME — 游戏主逻辑模块
- **职责**：游戏状态机管理（开始、游戏进行、胜利、失败）、游戏主循环、协调各模块。
- **依赖**：ASSETS、MAP、PHYSICS、RENDER、INPUT
- **输入**：无（由 main.c 调用）
- **输出**：无（直接控制显示和游戏流程）
- **待创建文件**：
  - `project/HARDWARE/GAME/game.h` — 游戏接口
  - `project/HARDWARE/GAME/game.c` — 游戏主逻辑实现
- **数据结构**：
  ```c
  /* game.h */

  /* 游戏状态枚举 */
  typedef enum {
      GAME_STATE_START = 0,       /* 开始界面 */
      GAME_STATE_PLAYING,         /* 游戏进行中 */
      GAME_STATE_WIN,             /* 胜利 */
      GAME_STATE_GAMEOVER         /* 失败 */
  } GameState;

  /* 游戏全局上下文 */
  typedef struct {
      GameState    state;         /* 当前状态 */
      Player       player;        /* 角色 */
      Camera       camera;        /* 摄像机 */
      InputState   input;         /* 输入状态 */
      u16          coins_collected; /* 已收集金币数 */
      u16          total_coins;   /* 总金币数 */
      u32          frame_count;   /* 帧计数器 */
  } GameContext;
  ```
- **接口定义（C 函数原型）**：
  ```c
  /* game.h */

  /* 初始化游戏（加载资源、初始化各模块） */
  void Game_Init(void);

  /* 游戏主循环（在 main.c 中调用，内部是 while(1) 死循环）
   * 包含状态机：开始 -> 游戏 -> 胜利/失败 -> 重新开始 */
  void Game_MainLoop(void);
  ```

- **状态机实现**：
  ```
  [START] --触摸屏幕--> [PLAYING]
  [PLAYING] --到达终点--> [WIN]
  [PLAYING] --掉出地图--> [GAMEOVER]
  [WIN] --触摸屏幕--> [START] (重置游戏)
  [GAMEOVER] --触摸屏幕--> [START] (重置游戏)
  ```

- **主循环伪代码**：
  ```c
  void Game_MainLoop(void) {
      GameContext ctx;
      Game_InitContext(&ctx);

      while (1) {
          /* 1. 输入扫描 */
          ctx.input = Input_Scan();

          /* 2. 状态机更新 */
          switch (ctx.state) {
              case GAME_STATE_START:
                  Render_StartScreen();
                  if (Input_TouchAny()) {
                      Game_ResetGame(&ctx);
                      ctx.state = GAME_STATE_PLAYING;
                  }
                  break;

              case GAME_STATE_PLAYING:
                  /* 物理更新 */
                  u8 died = Player_Update(&ctx.player,
                      ctx.input.left, ctx.input.right, ctx.input.jump);
                  if (died) {
                      ctx.state = GAME_STATE_GAMEOVER;
                      break;
                  }
                  /* 金币碰撞 */
                  s16 coin_idx = Player_CheckCoinCollision(&ctx.player);
                  if (coin_idx >= 0) {
                      ctx.coins_collected++;
                  }
                  /* 终点检测 */
                  if (Player_CheckGoal(&ctx.player)) {
                      ctx.state = GAME_STATE_WIN;
                      break;
                  }
                  /* 金币动画更新 */
                  Map_UpdateCoins();
                  /* 摄像机更新 */
                  Render_UpdateCamera(&ctx.camera, &ctx.player);
                  /* 渲染 */
                  Render_Clear();
                  Render_Map(&ctx.camera);
                  Render_Coins(&ctx.camera);
                  Render_Flag(&ctx.camera);
                  Render_Player(&ctx.camera, &ctx.player);
                  Render_VirtualButtons();
                  Render_HUD(ctx.coins_collected, ctx.total_coins);
                  break;

              case GAME_STATE_WIN:
                  Render_WinScreen(ctx.coins_collected, ctx.total_coins);
                  if (Input_TouchRestart()) {
                      ctx.state = GAME_STATE_START;
                  }
                  break;

              case GAME_STATE_GAMEOVER:
                  Render_GameOverScreen();
                  if (Input_TouchRestart()) {
                      ctx.state = GAME_STATE_START;
                  }
                  break;
          }

          /* 帧率控制（约 30 FPS） */
          delay_ms(33);
          ctx.frame_count++;
      }
  }
  ```

- **验收标准**：
  - 游戏启动后显示开始界面
  - 触摸屏幕后进入游戏状态
  - 游戏中角色可移动、跳跃、收集金币
  - 金币计数实时更新
  - 到达终点显示胜利界面并显示金币统计
  - 掉出地图显示失败界面
  - 胜利/失败后触摸屏幕可重新开始
  - 重新开始后金币、角色位置均重置

---

### 模块 7：MAIN — 入口修改模块
- **职责**：修改 `USER/main.c`，保留原有初始化链路，将 `ctp_test()` 替换为 `Game_MainLoop()`。
- **依赖**：GAME
- **输入**：无
- **输出**：无
- **待修改文件**：
  - `project/USER/main.c`（从原工程复制并修改）
- **修改要点**：
  - 添加 `#include "game.h"`
  - 删除 `Load_Drow_Dialog()`、`rtp_test()`、`ctp_test()` 等触摸测试函数
  - 删除 `gui_draw_hline()`、`gui_fill_circle()`、`lcd_draw_bline()` 等绘图辅助函数（不再需要）
  - 保留初始化链路不变：
    ```c
    Cache_Enable();
    HAL_Init();
    Stm32_Clock_Init(432,25,2,9);
    delay_init(216);
    uart_init(115200);
    LED_Init();
    KEY_Init();
    SDRAM_Init();
    LCD_Init();
    tp_dev.init();
    ```
  - 在初始化完成后调用 `Game_MainLoop();`
  - `main()` 函数最终结构：
    ```c
    #include "sys.h"
    #include "delay.h"
    #include "usart.h"
    #include "led.h"
    #include "key.h"
    #include "lcd.h"
    #include "sdram.h"
    #include "touch.h"
    #include "game.h"

    int main(void)
    {
        Cache_Enable();
        HAL_Init();
        Stm32_Clock_Init(432,25,2,9);
        delay_init(216);
        uart_init(115200);
        LED_Init();
        KEY_Init();
        SDRAM_Init();
        LCD_Init();
        tp_dev.init();

        Game_MainLoop();  /* 进入游戏主循环（不会返回） */
    }
    ```

- **验收标准**：
  - main.c 编译无错误、无警告
  - 运行后直接进入游戏开始界面（不显示原触摸测试界面）
  - 原有初始化链路完整保留

---

## 实现顺序

```
第 1 步（无依赖）：
  ├── 模块 1：ASSETS（Python 脚本 + 生成的 .c/.h）
  ├── 模块 5：INPUT（输入处理）
  └── 模块 2：MAP（地图数据，仅依赖 ASSETS 常量）

第 2 步（依赖 ASSETS + MAP）：
  └── 模块 3：PHYSICS（物理与碰撞）

第 3 步（依赖 ASSETS + MAP + PHYSICS）：
  └── 模块 4：RENDER（渲染）

第 4 步（依赖所有模块）：
  └── 模块 6：GAME（游戏主逻辑）

第 5 步（依赖 GAME）：
  └── 模块 7：MAIN（入口修改）

建议实现顺序：
  ASSETS → INPUT → MAP → PHYSICS → RENDER → GAME → MAIN
```

**依赖关系图**：
```
ASSETS ─────────┬──────────────────→ RENDER ←──────── PHYSICS
                │                     ↑                  ↑
                ├────────→ MAP ───────┘                  │
                │              ↑                          │
                └──────────────┴──────────────────────────┘

INPUT ──────────────────────────────→ GAME ←──── RENDER
                                        ↑
MAIN ──────────────────────────────────┘
```

---

## 共享资源

### 公共类型和常量
```c
/* 在 assets.h 中定义，所有模块共享 */
#define TILE_SIZE          16
#define SPR_W              16
#define SPR_H              16
#define SPRITE_TRANSPARENT 0xF81F

/* 屏幕尺寸 */
#define SCREEN_W           800
#define SCREEN_H           480
```

### 帧缓冲
```c
/* 帧缓冲基地址（ltdc.h 中已定义） */
#define LCD_FRAME_BUF_ADDR  0XC0000000

/* 直接操作帧缓冲时使用 */
#define FB ((volatile u16*)LCD_FRAME_BUF_ADDR)
/* 索引：FB[y * SCREEN_W + x] */
```

### 现有 LCD 函数（可直接使用）
- `LCD_ShowString(x, y, width, height, size, str)` — 显示字符串
- `LCD_ShowNum(x, y, num, len, size)` — 显示数字
- `LCD_Fill(sx, sy, ex, ey, color)` — 填充矩形
- `LCD_Clear(color)` — 清屏
- `LCD_Fast_DrawPoint(x, y, color)` — 画点

### 触控设备（touch.h 已定义）
```c
extern _m_tp_dev tp_dev;
/* tp_dev.scan(0) — 扫描触控 */
/* tp_dev.x[0], tp_dev.y[0] — 触摸坐标 */
/* tp_dev.sta & TP_PRES_DOWN — 是否按下 */
```

### 延时函数
```c
void delay_ms(u16 nms);  /* 毫秒延时，用于帧率控制 */
```

---

## 文件总览

```
project/
├── USER/
│   └── main.c                    [修改] 游戏入口
├── HARDWARE/
│   ├── GAME/                     [新建目录]
│   │   ├── assets.h              [新建] 素材声明
│   │   ├── assets.c              [自动生成] 素材数据
│   │   ├── map.h                 [新建] 地图接口
│   │   ├── map.c                 [新建] 地图数据+实现
│   │   ├── physics.h             [新建] 物理接口
│   │   ├── physics.c             [新建] 物理实现
│   │   ├── render.h              [新建] 渲染接口
│   │   ├── render.c              [新建] 渲染实现
│   │   ├── input.h               [新建] 输入接口
│   │   ├── input.c               [新建] 输入实现
│   │   ├── game.h                [新建] 游戏主接口
│   │   └── game.c                [新建] 游戏主逻辑
│   ├── LCD/                      [已有] LCD 驱动
│   └── TOUCH/                    [已有] 触控驱动
└── tools/
    └── sprite_converter.py       [新建] 素材转换脚本
```

---

## 待确认问题

1. **素材裁剪坐标**：`graphics/` 目录下的 PNG 文件中，各 sprite 的具体裁剪坐标需要确认。建议先用图片查看器打开 `mario_bros.png`、`tile_set.png`、`item_objects.png` 确认 sprite 位置，然后在 Python 脚本中配置裁剪区域。

2. **角色碰撞箱**：需求说角色 sprite 16x16，碰撞箱是否也是 16x16？还是略小一些（如 14x15）以获得更好的手感？建议碰撞箱比 sprite 略小 1-2 像素。

3. **地图具体布局**：地图宽度 2400px、30 行高的具体布局（哪些位置放平台、哪些位置放金币、坑的位置）需要设计。建议先画一个简单的 ASCII 草图确认。

4. **帧率控制方式**：使用 `delay_ms(33)` 简单延时控制 ~30FPS，还是用定时器精确控制？前者简单但帧率不精确，后者精确但增加复杂度。建议先用 `delay_ms()` 方案。

5. **重力和跳跃参数**：GRAVITY、JUMP_VEL、MOVE_SPEED 的具体数值需要在实际硬件上调试。上述数值为初始估计值，可能需要根据实际手感调整。

6. **Keil 工程配置**：需要在 Keil 工程中添加 `HARDWARE/GAME/` 目录下的 `.c` 文件到编译列表，并在 Include Path 中添加 `HARDWARE/GAME/`。

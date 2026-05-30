# 模块：ASSETS — 素材数据模块

## 状态：COMPLETE

## 实现总结

实现了游戏所需的所有 sprite 素材数据，包括三个部分：

1. **sprite_converter.py** — 通用 PNG-to-RGB565 转换工具，支持裁剪、水平翻转、透明色处理，输出标准 C 数组
2. **assets.h** — 素材声明头文件，定义透明色常量、尺寸宏、所有 sprite 数组的 extern 声明
3. **assets.c** — 素材像素数据，当前为占位数据（可识别的红/棕/蓝/黄/绿颜色），待实际素材替换

额外创建了 **generate_placeholder_assets.py** 辅助脚本，用于程序化生成占位 assets.c，避免手动编写数千行 hex 数据。

### 关键设计决策
- 透明色使用 0xF81F（品红），与渲染模块约定一致
- Mario 角色 sprite 有 4 个朝右状态（stand/walk1/walk2/jump），4 个朝左状态（水平翻转）
- 金币有 3 帧动画（full/medium/narrow 模拟旋转）
- 旗帜为 16x32 比例（两倍高度）
- 占位数据使用可辨识的颜色：红色角色、棕色地面、浅蓝天空、黄色金币、绿色旗帜

## 创建的文件

- `d:/works/class_design/参考程序/实验31 触摸屏实验/tools/sprite_converter.py` — PNG-to-RGB565 C 数组转换脚本
- `d:/works/class_design/参考程序/实验31 触摸屏实验/HARDWARE/GAME/assets.h` — 素材声明头文件
- `d:/works/class_design/参考程序/实验31 触摸屏实验/HARDWARE/GAME/assets.c` — 素材像素数据（占位）
- `d:/works/class_design/参考程序/实验31 触摸屏实验/tools/generate_placeholder_assets.py` — 占位数据生成辅助脚本

## 提供的接口

### C 接口（assets.h）

**常量定义：**
| 宏 | 值 | 说明 |
|---|---|---|
| `SPRITE_TRANSPARENT` | `0xF81F` | 透明色（品红 RGB565） |
| `TILE_SIZE` | `16` | Tile 尺寸 16x16 |
| `SPR_W` / `SPR_H` | `16` / `16` | 角色 sprite 尺寸 |
| `FLAG_W` / `FLAG_H` | `16` / `32` | 旗帜尺寸 |

**Sprite 数组（14 个）：**
| 数组名 | 尺寸 | 说明 |
|---|---|---|
| `spr_mario_stand_r[256]` | 16x16 | 站立（面朝右） |
| `spr_mario_walk_r1[256]` | 16x16 | 行走帧1（面朝右） |
| `spr_mario_walk_r2[256]` | 16x16 | 行走帧2（面朝右） |
| `spr_mario_jump_r[256]` | 16x16 | 跳跃（面朝右） |
| `spr_mario_stand_l[256]` | 16x16 | 站立（面朝左） |
| `spr_mario_walk_l1[256]` | 16x16 | 行走帧1（面朝左） |
| `spr_mario_walk_l2[256]` | 16x16 | 行走帧2（面朝左） |
| `spr_mario_jump_l[256]` | 16x16 | 跳跃（面朝左） |
| `spr_ground[256]` | 16x16 | 地面砖块 |
| `spr_sky[256]` | 16x16 | 天空填充 |
| `spr_coin_1[256]` | 16x16 | 金币帧1 |
| `spr_coin_2[256]` | 16x16 | 金币帧2 |
| `spr_coin_3[256]` | 16x16 | 金币帧3 |
| `spr_flag[512]` | 16x32 | 终点旗帜 |

### Python 工具接口（sprite_converter.py）

```
python sprite_converter.py --input <PNG> --crop x,y,w,h --output <.c> --name <array_name> [--flip-h] [--transparent R,G,B]
```

参数说明：
- `--input` — 输入 PNG 文件路径
- `--crop` — 裁剪区域：x,y,w,h
- `--output` — 输出 .c 文件路径（可追加到已有文件）
- `--name` — C 数组名称
- `--flip-h` — 水平翻转（用于生成面朝左的 sprite）
- `--transparent` — 透明色 RGB 值（默认 255,0,255 品红）

## 使用的依赖

无外部模块依赖。本模块是基础数据层，被 RENDER、GAME 等模块消费。

## 验证

1. **sprite_converter.py 单元测试**：RGB565 转换、水平翻转、透明色处理、C 数组生成 — 全部 PASS
2. **端到端测试**：用真实 PNG (`graphics/mario_bros.png`) 裁剪 16x16 区域，验证输出正确 — PASS
3. **flip-h 测试**：水平翻转选项正常工作 — PASS
4. **assets.h/assets.c 一致性**：14 个 extern 声明与 14 个定义完全匹配 — PASS
5. **数组尺寸验证**：16x16 = 256 元素，16x32 = 512 元素 — 全部正确
6. **总数据量**：7680 字节 (7.5 KB)，远低于 1MB Flash 预算

## 备注

1. **assets.c 当前为占位数据**：使用程序化生成的简单图案（红色角色、棕色地面等），不是从实际 PNG 素材裁剪的真实像素。需要在获得实际素材裁剪坐标后，用 sprite_converter.py 替换为真实数据。

2. **素材裁剪坐标待确认**：`mario_bros.png` (384x528)、`tile_set.png` (528x448)、`item_objects.png` (576x336) 中各 sprite 的具体裁剪坐标需要用图片查看器确认。

3. **generate_placeholder_assets.py 为辅助脚本**：仅用于生成占位数据，不在最终工程中使用。可在需要重新生成占位数据时运行。

4. **sprite_converter.py 支持增量更新**：如果输出文件已存在且包含同名数组，会原地替换该数组而不影响其他数组。

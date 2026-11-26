# 霓虹酷跑 · 3D（Neon Runner C++）

一个用 **C++17 + raylib 5.0** 重写的 3D 无限跑酷小游戏，赛博霓虹风格。
这是原网页版（Three.js / JavaScript）的原生 C++ 版本，玩法与视觉完全对应，源码为模块化多文件结构。

![语言](https://img.shields.io/badge/language-C%2B%2B17-orange) ![图形库](https://img.shields.io/badge/graphics-raylib%205.0-blue) ![平台](https://img.shields.io/badge/platform-Windows%20%7C%20macOS%20%7C%20Linux-lightgrey)

## 特性

- 三跑道无限赛道，速度随距离逐步提升（1～9 级）
- 左右变道、二段跳跨栏、下滑穿过光门
- 三类障碍（警示路障 / 跨栏 / 扫描光门）与拱形金币链
- 金币连击加成、实时分数 / 距离 / 能量 HUD、最高分本地保存
- 程序化霓虹视觉：发光窗户建筑、车道虚线与导向箭头、霓虹落日、星空、粒子特效
- 程序化音效（运行时用波形合成，无需音频文件）、屏幕震动、倒地动画
- 完整开始 / 暂停 / 结束 / 重开流程；键盘与触屏滑动双操作

## 操作

| 按键 | 动作 |
| --- | --- |
| `←` `→` / `A` `D` | 左右变道 |
| `空格` / `↑` / `W` | 跳跃（可二段跳） |
| `↓` / `S` | 下滑穿门 |
| `P` / `Esc` | 暂停 / 继续 |
| `R` | 快速重开 |

手机 / 触屏：在画面上滑动（左右变道、上跳、下滑）。

## 构建与运行

依赖：**CMake 3.16+** 与 **C++17 编译器**（GCC / Clang / MSVC）。
CMake 会自动通过 `FetchContent` 下载并编译 raylib 5.0（需联网一次），无需手动安装。

```bash
# 1. 配置（会自动拉取 raylib）
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release

# 2. 编译
cmake --build build --config Release

# 3. 运行
# Windows:
build\Release\neon_runner.exe      # 或 build/neon_runner.exe（单配置生成器）
# macOS / Linux:
./build/neon_runner
```

> 若本机已安装 raylib 5.0，`find_package(raylib 5.0)` 会优先使用系统版本，跳过下载。

### 不使用 CMake 手动编译（以 MinGW-w64 为例）

```bash
g++ -std=c++17 src/*.cpp -I<raylib/include> -L<raylib/lib> \
    -lraylib -lopengl32 -lgdi32 -lwinmm -o neon_runner.exe
```

## 源码结构

```
.
├── CMakeLists.txt      # 构建配置（自动拉取 raylib）
├── src/
│   ├── main.cpp        # 程序入口、窗口与标志配置
│   ├── game.h/.cpp     # 游戏状态机、输入、碰撞、相机、HUD 与菜单
│   ├── player.h/.cpp   # 机器人分层建模与程序化跑步动画
│   ├── scene.h/.cpp    # 赛道分段、程序化窗户贴图、落日与星空
│   ├── entities.h/.cpp # 障碍 / 金币 / 粒子的对象池与渲染
│   ├── audio.h/.cpp    # 程序化波形音效与延迟回收
│   └── utils.h         # 常量、配色与数学工具
└── README.md
```

## 说明

- 中文字体：运行时自动加载系统字体（Windows 微软雅黑 / macOS 苹方 / Linux 文泉驿），
  找不到时回退 raylib 默认字体（此时中文可能显示为方块，但游戏逻辑不受影响）。
- 最高分保存在可执行文件同目录的 `neon-runner-best.txt`。
- 本版本为原生桌面程序，不再依赖浏览器；与网页版是两个独立工程。

## 许可

MIT License。可自由使用、修改与分享。

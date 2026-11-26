#pragma once
// 公共常量、类型与工具函数
#include "raylib.h"
#include <cmath>
#include <cstdlib>
#include <algorithm>

namespace nr {

// ---- 世界常量 ----
constexpr int    LANE_COUNT = 3;
constexpr float  LANES[LANE_COUNT] = { -2.35f, 0.0f, 2.35f };
constexpr float  SEG_LEN = 30.0f;       // 赛道分段长度
constexpr int    SEG_COUNT = 7;         // 循环分段数
constexpr float  SPAWN_Z = -128.0f;     // 障碍生成位置
constexpr float  DESPAWN_Z = 13.0f;     // 障碍回收位置
constexpr float  BASE_SPEED = 22.0f;    // 初始速度
constexpr float  MAX_SPEED = 52.0f;     // 最大速度

// ---- 霓虹配色 ----
const Color NEON_CYAN   = { 94, 243, 255, 255 };
const Color NEON_PINK   = { 255, 84, 214, 255 };
const Color NEON_GOLD   = { 255, 210, 87, 255 };
const Color NEON_INK    = { 234, 246, 255, 255 };
const Color NEON_DARK   = { 5, 7, 22, 255 };

// ---- 数学工具 ----
inline float randf(float a, float b) {
    return a + (static_cast<float>(std::rand()) / RAND_MAX) * (b - a);
}
inline int randi(int a, int b) {
    return a + std::rand() % (b - a + 1);
}
inline float clampf(float v, float a, float b) {
    return std::max(a, std::min(v, b));
}
inline int clampi(int v, int a, int b) {
    return std::max(a, std::min(v, b));
}
inline float lerpf(float a, float b, float t) {
    return a + (b - a) * t;
}
// 与帧率无关的指数平滑：t 为每帧衰减基数
inline float damp(float a, float b, float decayPerFrame, float dt) {
    return lerpf(a, b, 1.0f - std::pow(decayPerFrame, dt));
}
inline Color withAlpha(Color c, float a) {
    c.a = static_cast<unsigned char>(clampf(a, 0.0f, 1.0f) * 255);
    return c;
}

} // namespace nr

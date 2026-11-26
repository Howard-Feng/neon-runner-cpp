#pragma once
// 场景：霓虹都市、赛道分段、程序化窗户纹理、落日、星空
#include "raylib.h"
#include "utils.h"

namespace nr {

struct Building {
    float h, w, d;      // 尺寸
    float bx, bz;       // 相对分段的坐标
    int   tex;          // 窗户色系索引
    bool  antenna;      // 是否有天线
};

class Scene {
public:
    Scene();
    ~Scene();
    void update(float moveZ);                  // 滚动赛道
    void drawSky() const;                       // 2D 渐变天空（3D 模式前调用）
    void drawBackdrop() const;                  // 星空 / 落日（3D 模式内）
    void drawTrack() const;                     // 地板 / 车道线 / 护栏 / 建筑
    void reset();
private:
    Texture2D m_windowTex[5];                   // 5 种色系的程序化窗户贴图
    float     m_segZ[SEG_COUNT];
    Building  m_buildings[SEG_COUNT][6];        // 每段 6 栋（左右各 3）
    Model     m_cubeModel;                      // 带纹理的立方体模型
};

} // namespace nr

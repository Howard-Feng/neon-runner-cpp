#pragma once
// 玩家机器人：分层建模 + 程序化跑步动画
#include "raylib.h"
#include "utils.h"

namespace nr {

class Player {
public:
    Player();
    void update(float dt, float speed, int targetLane, bool sliding, float jumpY);
    void draw(float runT, float speed, float jumpY, bool sliding) const;
    Vector3 position() const { return m_pos; }

    static constexpr float HIT_HALF_W = 1.05f;  // 碰撞半宽

private:
    // 用 raylib 的 rlgl 矩阵栈绘制一个带枢轴旋转的部件
    void limb(float pivotX, float pivotY, float angle,
              float w, float h, float d, Color color, float childY, float childAngle,
              Color childColor, float cw, float ch, float cd) const;

    Vector3 m_pos;
    int     m_lane;
};

} // namespace nr

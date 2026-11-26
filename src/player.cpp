#include "player.h"
#include "rlgl.h"

namespace nr {

// 复用材质色（构造在静态区，避免每帧 new）
static const Color ARMOR      = { 21, 90, 117, 255 };
static const Color ARMOR_DARK = { 10, 27, 46, 255 };
static const Color JOINT      = { 5, 11, 24, 255 };
static const Color TRIM       = { 109, 246, 255, 255 };
static const Color PINK_TRIM  = { 255, 111, 224, 255 };

Player::Player() : m_pos{ 0, 0, 0 }, m_lane(1) {}

void Player::update(float dt, float /*speed*/, int targetLane, bool /*sliding*/, float /*jumpY*/) {
    m_lane = targetLane;
    float targetX = LANES[m_lane];
    m_pos.x = damp(m_pos.x, targetX, 0.0005f, dt);
}

// 带枢轴的关节部件：先平移到枢轴、旋转，再画主体，再画子部件（如小腿/前臂）
void Player::limb(float pivotX, float pivotY, float angle,
                  float w, float h, float d, Color color,
                  float childY, float childAngle, Color childColor,
                  float cw, float ch, float cd) const {
    rlPushMatrix();
    rlTranslatef(pivotX, pivotY, 0);
    rlRotatef(angle, 1, 0, 0);
    // 主体（从枢轴向下延伸）
    DrawCube({ 0, -h / 2, 0 }, w, h, d, color);
    // 子部件（二级关节）
    rlTranslatef(0, childY, 0);
    rlRotatef(childAngle, 1, 0, 0);
    DrawCube({ 0, -ch / 2, 0 }, cw, ch, cd, childColor);
    rlPopMatrix();
}

void Player::draw(float runT, float speed, float jumpY, bool sliding) const {
    float sw = std::sin(runT);
    float bob = std::fabs(sw);
    float scaleY = sliding ? 0.52f : 1.0f;
    float tiltX = sliding ? -16.0f : 0.0f;

    // 地面接触阴影（腾空时缩小）
    float shadowScale = clampf(1.0f - jumpY * 0.28f, 0.45f, 1.0f);
    DrawCircle3D({ m_pos.x, 0.03f, 0 }, 0.55f * shadowScale,
                 { 1, 0, 0 }, 90, withAlpha(BLACK, 0.34f * shadowScale));

    rlPushMatrix();
    rlTranslatef(m_pos.x, m_pos.y + jumpY, 0);
    rlScalef(1, scaleY, 1);
    rlRotatef(tiltX, 1, 0, 0);

    // 身体轻微起伏
    rlPushMatrix();
    rlTranslatef(0, bob * 0.045f, 0);

    // 骨盆 + 腰甲
    DrawCube({ 0, 0.66f, 0 }, 0.64f, 0.30f, 0.44f, ARMOR_DARK);
    DrawCube({ 0, 0.53f, 0 }, 0.70f, 0.10f, 0.46f, TRIM);

    // 躯干：胸甲 + 发光核心 + 肩甲
    DrawCube({ 0, 1.06f, 0 }, 0.74f, 0.82f, 0.50f, ARMOR);
    DrawCube({ 0, 1.10f, -0.265f }, 0.52f, 0.40f, 0.055f, ARMOR_DARK);
    DrawCube({ 0, 1.10f, -0.30f }, 0.34f, 0.28f, 0.035f, TRIM);
    DrawCylinder({ 0, 1.10f, -0.325f }, 0.15f, 0.15f, 0.04f, 6, PINK_TRIM);
    for (float x : { -0.47f, 0.47f }) {
        DrawSphere({ x, 1.36f, 0 }, 0.20f, ARMOR);
        DrawCube({ x, 1.48f, 0 }, 0.08f, 0.06f, 0.42f, TRIM);
    }
    DrawCube({ 0, 1.52f, 0 }, 0.12f, 0.18f, 0.12f, ARMOR_DARK);

    // 头盔：球体 + 面罩 + 头冠 + 天线
    DrawSphere({ 0, 1.78f + bob * 0.03f, 0 }, 0.33f, ARMOR);
    DrawCube({ 0, 1.77f + bob * 0.03f, -0.29f }, 0.50f, 0.14f, 0.07f, { 189, 251, 255, 255 });
    DrawCube({ 0, 2.06f, -0.02f }, 0.05f, 0.18f, 0.34f, TRIM);
    DrawCube({ 0, 2.06f, -0.22f }, 0.07f, 0.05f, 0.08f, PINK_TRIM);
    DrawCylinder({ 0.20f, 2.20f, 0.05f }, 0.018f, 0.025f, 0.34f, 6, ARMOR_DARK);
    DrawSphere({ 0.26f, 2.37f, 0.05f }, 0.07f, PINK_TRIM);

    // 手臂（摆臂 + 前臂弯曲）
    float armSwing = sw * 54.0f;
    limb(-0.53f, 1.42f,  armSwing, 0.19f, 0.36f, 0.19f, ARMOR,
         -0.38f, 17.0f + std::fmax(0.0f, -sw) * 32.0f, ARMOR_DARK, 0.16f, 0.32f, 0.17f);
    limb( 0.53f, 1.42f, -armSwing, 0.19f, 0.36f, 0.19f, ARMOR,
         -0.38f, 17.0f + std::fmax(0.0f,  sw) * 32.0f, ARMOR_DARK, 0.16f, 0.32f, 0.17f);

    // 双腿（带膝盖弯曲）
    float legSwing = -sw * 45.0f;
    limb(-0.23f, 0.62f,  legSwing, 0.23f, 0.34f, 0.24f, ARMOR,
         -0.36f, std::fmax(0.0f,  sw) * 43.0f, ARMOR_DARK, 0.18f, 0.30f, 0.20f);
    limb( 0.23f, 0.62f, -legSwing, 0.23f, 0.34f, 0.24f, ARMOR,
         -0.36f, std::fmax(0.0f, -sw) * 43.0f, ARMOR_DARK, 0.18f, 0.30f, 0.20f);

    rlPopMatrix();

    // 背包推进器（固定在躯干，不随起伏）
    DrawCube({ 0, 1.16f, 0.32f }, 0.52f, 0.46f, 0.20f, ARMOR_DARK);
    DrawCube({ 0, 1.30f, 0.43f }, 0.30f, 0.06f, 0.03f, TRIM);
    for (float x : { -0.17f, 0.17f }) {
        DrawCylinder({ x, 1.05f, 0.50f }, 0.10f, 0.12f, 0.28f, 10, JOINT);
    }
    // 腾空时喷口火焰
    if (jumpY > 0) {
        float flame = 0.6f + std::fmin(1.0f, (speed - BASE_SPEED) / 30.0f) * 0.9f;
        for (float x : { -0.17f, 0.17f }) {
            DrawCylinder({ x, 1.05f, 0.83f }, 0.0f, 0.10f, 0.60f * flame, 10, PINK_TRIM);
        }
    }
    rlPopMatrix();
}

} // namespace nr

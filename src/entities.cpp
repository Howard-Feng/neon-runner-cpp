#include "entities.h"
#include "rlgl.h"
#include <cmath>
#include <cstdlib>

namespace nr {

EntityManager::EntityManager() {
    m_coinRing = LoadModelFromMesh(GenMeshTorus(0.32f, 0.10f, 20, 10));
}

EntityManager::~EntityManager() {
    UnloadModel(m_coinRing);
}

void EntityManager::reset() {
    for (auto& o : m_obstacles) o.active = false;
    for (auto& c : m_coins) c.active = false;
    m_particles.clear();
}

Obstacle* EntityManager::getObstacle(ObstacleType type) {
    for (auto& o : m_obstacles)
        if (!o.active && o.type == type) {
            o.active = true; o.hit = false; return &o;
        }
    Obstacle o{ type, { 0, 0, 0 }, true, false };
    m_obstacles.push_back(o);
    return &m_obstacles.back();
}

Coin* EntityManager::getCoin() {
    for (auto& c : m_coins)
        if (!c.active) {
            c.active = true; return &c;
        }
    Coin c{ { 0, 0, 0 }, 0, randf(0, 6.28f), true };
    m_coins.push_back(c);
    return &m_coins.back();
}

void EntityManager::putCoin(int lane, float y, float z) {
    Coin* c = getCoin();
    c->pos = { LANES[lane], y, z };
    c->baseY = y;
    c->phase = randf(0, 6.28f);
}

void EntityManager::spawnPattern() {
    int free = randi(0, 2);
    float r = randf(0, 1);
    float z = SPAWN_Z;

    if (r < 0.30f) {
        // 单个路障 + 空道能量链
        int lane = randi(0, 2);
        Obstacle* o = getObstacle((std::rand() % 2) ? ObstacleType::Block : ObstacleType::Hurdle);
        o->pos = { LANES[lane], 0, z };
        int coinLane = (lane + 1 + randi(0, 1)) % 3;
        for (int i = 0; i < 5; ++i) putCoin(coinLane, 1.05f, z - 9 - i * 2.6f);
    } else if (r < 0.52f) {
        // 双路障，留一条生路
        for (int l = 0; l < 3; ++l) if (l != free) {
            Obstacle* o = getObstacle((std::rand() % 100 < 65) ? ObstacleType::Block : ObstacleType::Hurdle);
            o->pos = { LANES[l], 0, z };
        }
        for (int j = 0; j < 5; ++j) putCoin(free, 1.05f, z - 8 - j * 2.6f);
    } else if (r < 0.74f) {
        // 跨栏：跳跃吃到拱形能量
        for (int l = 0; l < 3; ++l) {
            Obstacle* o = getObstacle(ObstacleType::Hurdle);
            o->pos = { LANES[l], 0, z };
        }
        int pick = randi(0, 2);
        for (int k = 0; k < 7; ++k) {
            float t = k / 6.0f;
            putCoin(pick, 1.1f + std::sin(t * 3.14159f) * 1.25f, z + 4 - k * 2.2f);
        }
    } else if (r < 0.90f) {
        // 光门：下滑通过
        for (int l = 0; l < 3; ++l) {
            Obstacle* o = getObstacle(ObstacleType::Gate);
            o->pos = { LANES[l], 0, z };
        }
        for (int m = 0; m < 5; ++m) putCoin(free, 0.62f, z - 8 - m * 2.5f);
    } else {
        // 蛇形金币
        for (int n = 0; n < 7; ++n) putCoin((n / 2) % 3, 1.05f, z - n * 2.6f);
    }
}

void EntityManager::update(float dt, float moveZ, float runT) {
    for (auto& o : m_obstacles) {
        if (!o.active) continue;
        o.pos.z += moveZ;
        if (o.pos.z > DESPAWN_Z) { o.active = false; continue; }
    }
    for (auto& c : m_coins) {
        if (!c.active) continue;
        c.pos.z += moveZ;
        c.pos.y = c.baseY + std::sin(runT * 3 + c.phase) * 0.07f;
        if (c.pos.z > DESPAWN_Z) { c.active = false; continue; }
    }
    (void)dt;
}

void EntityManager::burst(Vector3 p, Color c, int count) {
    for (int i = 0; i < count; ++i) {
        Particle pt;
        pt.pos = p;
        pt.vel = { randf(-3, 3), randf(1, 5), randf(-2, 3) };
        pt.life = pt.maxLife = 0.65f;
        pt.color = c;
        m_particles.push_back(pt);
    }
}

void EntityManager::updateParticles(float dt) {
    for (int i = static_cast<int>(m_particles.size()) - 1; i >= 0; --i) {
        Particle& p = m_particles[i];
        p.life -= dt;
        p.pos.x += p.vel.x * dt;
        p.pos.y += p.vel.y * dt;
        p.pos.z += p.vel.z * dt;
        p.vel.y -= 12 * dt;
        if (p.life <= 0) m_particles.erase(m_particles.begin() + i);
    }
}

void EntityManager::drawObstacle(const Obstacle& o, float runT) const {
    Vector3 p = o.pos;
    const Color hazardBase = { 106, 21, 42, 255 };
    const Color frame = { 27, 13, 28, 255 };
    float blink = 0.5f + 0.5f * std::fabs(std::sin(runT * 3.4f + p.z * 0.08f));

    if (o.type == ObstacleType::Block) {
        DrawCube({ p.x, 1.0f, p.z }, 1.55f, 2.0f, 1.05f, hazardBase);
        for (float x : { -0.78f, 0.78f })
            DrawCube({ p.x + x, 1.0f, p.z }, 0.09f, 2.05f, 1.1f, frame);
        // 警示斜纹（用交叉细条近似）
        for (int k = 0; k < 3; ++k)
            DrawCube({ p.x, 0.5f + k * 0.45f, p.z - 0.54f }, 1.5f, 0.06f, 0.03f,
                     withAlpha({ 255, 49, 95, 255 }, 0.85f));
        DrawSphere({ p.x, 2.12f, p.z }, 0.14f, withAlpha({ 255, 59, 107, 255 }, blink));
    } else if (o.type == ObstacleType::Hurdle) {
        DrawCube({ p.x, 0.34f, p.z }, 1.7f, 0.68f, 0.9f, frame);
        DrawCube({ p.x, 0.7f, p.z }, 1.76f, 0.12f, 0.96f, hazardBase);
        DrawCube({ p.x, 0.78f, p.z }, 1.82f, 0.05f, 0.99f, NEON_GOLD);
        for (float x : { -0.86f, 0.86f }) {
            DrawCube({ p.x + x, 0.42f, p.z }, 0.12f, 0.85f, 0.98f, frame);
            DrawSphere({ p.x + x, 0.9f, p.z }, 0.10f, NEON_GOLD);
        }
    } else { // Gate
        const Color post = { 19, 14, 44, 255 };
        for (float x : { -0.95f, 0.95f }) {
            DrawCube({ p.x + x, 1.3f, p.z }, 0.18f, 2.6f, 0.55f, post);
            DrawCube({ p.x + x, 2.55f, p.z }, 0.24f, 0.08f, 0.62f, NEON_PINK);
            for (int r = 0; r < 3; ++r)
                DrawCube({ p.x + x, 0.5f + r * 0.65f, p.z - 0.3f }, 0.30f, 0.04f, 0.03f, NEON_PINK);
        }
        DrawCube({ p.x, 1.95f, p.z }, 2.1f, 0.6f, 0.58f, post);
        DrawCube({ p.x, 1.62f, p.z - 0.31f }, 2.06f, 0.09f, 0.04f, { 255, 140, 235, 255 });
        DrawCube({ p.x, 2.27f, p.z - 0.31f }, 2.06f, 0.05f, 0.04f, { 255, 140, 235, 255 });
        // 扫描光束
        BeginBlendMode(BLEND_ADDITIVE);
        DrawCube({ p.x, 1.95f, p.z }, 1.9f, 0.42f, 0.5f, withAlpha(NEON_PINK, 0.18f * blink));
        EndBlendMode();
    }
}

void EntityManager::draw(float runT) const {
    for (const auto& o : m_obstacles) if (o.active) drawObstacle(o, runT);

    for (const auto& c : m_coins) {
        if (!c.active) continue;
        float spin = runT * 130.0f;   // 度
        // 双层环：外环 + 内芯
        DrawModelEx(m_coinRing, c.pos, { 0, 1, 0 }, spin, { 1, 1, 1 }, NEON_GOLD);
        // 内芯： Coin 环面朝向 XZ，内芯沿 Z 轴立起面向玩家
        rlPushMatrix();
        rlTranslatef(c.pos.x, c.pos.y, c.pos.z);
        rlRotatef(spin, 0, 1, 0);
        rlRotatef(90, 1, 0, 0);
        DrawCylinder({ 0, 0, 0 }, 0.20f, 0.20f, 0.04f, 6, { 255, 179, 0, 255 });
        rlPopMatrix();
        BeginBlendMode(BLEND_ADDITIVE);
        DrawSphere(c.pos, 0.42f, withAlpha({ 255, 196, 77, 255 }, 0.25f));
        EndBlendMode();
    }

    for (const auto& p : m_particles) {
        float a = clampf(p.life / p.maxLife, 0, 1);
        DrawCube(p.pos, 0.09f, 0.09f, 0.09f, withAlpha(p.color, a));
    }
}

} // namespace nr

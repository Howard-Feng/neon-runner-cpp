#pragma once
// 障碍物与金币：对象池 + 程序化建模
#include "raylib.h"
#include "utils.h"
#include <vector>

namespace nr {

enum class ObstacleType { Block, Hurdle, Gate };

struct Obstacle {
    ObstacleType type;
    Vector3      pos;
    bool         active;
    bool         hit;
};

struct Coin {
    Vector3 pos;
    float   baseY;
    float   phase;
    bool    active;
};

struct Particle {
    Vector3 pos;
    Vector3 vel;
    float   life;
    float   maxLife;
    Color   color;
};

class EntityManager {
public:
    EntityManager();
    ~EntityManager();
    void reset();
    void spawnPattern();
    void update(float dt, float moveZ, float runT);
    void draw(float runT) const;

    // 供 Game 做碰撞检测
    const std::vector<Obstacle>& obstacles() const { return m_obstacles; }
    std::vector<Obstacle>&       obstacles()       { return m_obstacles; }
    const std::vector<Coin>&     coins() const     { return m_coins; }
    std::vector<Coin>&           coins()           { return m_coins; }

    void burst(Vector3 p, Color c, int count = 10);
    void updateParticles(float dt);
private:
    Obstacle* getObstacle(ObstacleType type);
    Coin*     getCoin();
    void putCoin(int lane, float y, float z);
    void drawObstacle(const Obstacle& o, float runT) const;

    std::vector<Obstacle> m_obstacles;
    std::vector<Coin>     m_coins;
    std::vector<Particle> m_particles;
    Model                 m_coinRing;   // 环形金币网格
};

} // namespace nr

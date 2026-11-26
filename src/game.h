#pragma once
// 游戏主控：状态机、输入、碰撞、相机、HUD
#include "raylib.h"
#include "utils.h"
#include "audio.h"
#include "scene.h"
#include "player.h"
#include "entities.h"

namespace nr {

enum class Mode { Ready, Playing, Over };

class Game {
public:
    Game();
    ~Game();
    void run();                     // 主循环
private:
    void update(float dt);
    void draw();
    void handleInput();
    void startGame();
    void gameOver();
    void showPanel(int kind);       // 0=ready 1=over 2=pause
    void move(int dir);
    void jump();
    void slide();
    void spawnTick(float dt);
    void loadBest();
    void saveBest();

    // 绘制辅助（封装中文字体与圆角矩形）
    void text(const char* s, float x, float y, float size, Color c) const;
    int  textW(const char* s, float size) const;
    void rounded(float x, float y, float w, float h, float radius, Color c) const;
    bool isButtonClicked(int x, int y, int w, int h) const;

    // 子系统
    AudioSystem   m_audio;
    Scene         m_scene;
    Player        m_player;
    EntityManager m_entities;
    Font          m_font;           // 中文字体（加载失败回退默认字体）

    // 状态
    Mode  m_mode;
    bool  m_paused;
    float m_score;
    int   m_coins;
    float m_distance;
    float m_speed;
    int   m_lane;
    float m_jumpY;
    float m_vy;
    int   m_jumps;
    float m_slideTime;
    float m_runT;
    float m_spawnT;
    int   m_combo;
    float m_comboT;
    float m_shake;
    float m_overT;
    int   m_best;
    bool  m_newBest;

    Camera m_camera;
};

} // namespace nr

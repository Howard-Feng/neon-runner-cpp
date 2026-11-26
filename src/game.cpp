#include "game.h"
#include "rlgl.h"
#include <cmath>
#include <fstream>

namespace nr {

static const char* BEST_FILE = "neon-runner-best.txt";

// 尝试加载系统中文字体；失败则回退 raylib 默认字体（仍能显示 ASCII）
static Font loadChineseFont() {
    const char* candidates[] = {
        "C:/Windows/Fonts/msyh.ttc",
        "C:/Windows/Fonts/simhei.ttf",
        "C:/Windows/Fonts/msyhbd.ttc",
        "/System/Library/Fonts/PingFang.ttc",
        "/usr/share/fonts/truetype/wqy/wqy-microhei.ttc"
    };
    // 预加载 ASCII + 游戏用到的中文字形与箭头标点（静态数组，raylib 字形打包稳定）
    static int codepoints[512];
    int n = 0;
    for (int c = 32; c < 127; ++c) codepoints[n++] = c;
    const char* hanzi =
        "霓虹酷跑距离速度等级能量币历史最高音效开关开始奔跑再跑一次游戏结束新纪录"
        "按快速重开暂停继续在赛博都市的轨道上全力冲刺变换跃过路障俯身穿门收集刷新"
        "屏幕手机可滑动左右变道空格跳跃可二段跳下滑穿光门深呼吸还在等你分米按移动"
        "回到菜单音量启关闭世界得金币障碍通关准备←→↑↓·。、，！（）";
    // UTF-8 解码为 Unicode 码点
    for (const unsigned char* p = reinterpret_cast<const unsigned char*>(hanzi); *p; ) {
        unsigned int cp = 0;
        if (*p < 0x80) { cp = *p++; }
        else if ((*p & 0xE0) == 0xC0) { cp = ((*p & 0x1F) << 6) | (p[1] & 0x3F); p += 2; }
        else if ((*p & 0xF0) == 0xE0) { cp = ((*p & 0x0F) << 12) | ((p[1] & 0x3F) << 6) | (p[2] & 0x3F); p += 3; }
        else { ++p; continue; }
        bool exists = false;
        for (int i = 0; i < n; ++i) if (codepoints[i] == static_cast<int>(cp)) { exists = true; break; }
        if (!exists && n < 511) codepoints[n++] = static_cast<int>(cp);
    }
    codepoints[n] = 0;
    for (const char* path : candidates) {
        if (FileExists(path)) {
            Font f = LoadFontEx(path, 48, codepoints, n);
            if (f.texture.id > 0) return f;
        }
    }
    return GetFontDefault();
}

Game::Game()
    : m_mode(Mode::Ready), m_paused(false), m_score(0), m_coins(0),
      m_distance(0), m_speed(BASE_SPEED), m_lane(1), m_jumpY(0), m_vy(0),
      m_jumps(0), m_slideTime(0), m_runT(0), m_spawnT(1.6f), m_combo(0),
      m_comboT(0), m_shake(0), m_overT(0), m_best(0), m_newBest(false)
{
    m_camera = { { 0, 3.5f, 9.2f }, { 0, 1.25f, -7 }, { 0, 1, 0 }, 63.0f, CAMERA_PERSPECTIVE };
    m_font = loadChineseFont();
    SetTextLineSpacing(0);
    loadBest();
}

Game::~Game() {}

void Game::loadBest() {
    std::ifstream f(BEST_FILE);
    if (f) f >> m_best;
}

void Game::saveBest() {
    std::ofstream f(BEST_FILE);
    if (f) f << m_best;
}

void Game::text(const char* s, float x, float y, float size, Color c) const {
    DrawTextEx(m_font, s, { x, y }, size, 0, c);
}
int Game::textW(const char* s, float size) const {
    Vector2 v = MeasureTextEx(m_font, s, size, 0);
    return static_cast<int>(v.x);
}
void Game::rounded(float x, float y, float w, float h, float radius, Color c) const {
    DrawRectangleRounded({ x, y, w, h }, radius / (w < h ? w : h), 8, c);
}
bool Game::isButtonClicked(int x, int y, int w, int h) const {
    if (!IsMouseButtonReleased(MOUSE_LEFT_BUTTON)) return false;
    Vector2 m = GetMousePosition();
    return (m.x >= x && m.x <= x + w && m.y >= y && m.y <= y + h);
}

void Game::run() {
    SetTargetFPS(60);
    while (!WindowShouldClose()) {
        float dt = std::fmin(0.05f, GetFrameTime());
        m_audio.update(dt);
        handleInput();
        if (m_mode == Mode::Playing && !m_paused) update(dt);
        else if (m_mode == Mode::Over && !m_paused) m_overT += dt;
        m_entities.updateParticles(dt);
        draw();
    }
}

void Game::handleInput() {
    if (IsKeyPressed(KEY_LEFT)  || IsKeyPressed(KEY_A)) move(-1);
    if (IsKeyPressed(KEY_RIGHT) || IsKeyPressed(KEY_D)) move(1);
    if (IsKeyPressed(KEY_SPACE) || IsKeyPressed(KEY_UP) || IsKeyPressed(KEY_W)) jump();
    if (IsKeyPressed(KEY_DOWN)  || IsKeyPressed(KEY_S)) slide();
    if (IsKeyPressed(KEY_R) && m_mode != Mode::Ready) startGame();
    if ((IsKeyPressed(KEY_P) || IsKeyPressed(KEY_ESCAPE)) && m_mode == Mode::Playing)
        m_paused = !m_paused;

    // 触屏滑动（raylib 内置手势检测）
    if (IsGestureDetected(GESTURE_SWIPE_LEFT))  move(-1);
    if (IsGestureDetected(GESTURE_SWIPE_RIGHT)) move(1);
    if (IsGestureDetected(GESTURE_SWIPE_UP))    jump();
    if (IsGestureDetected(GESTURE_SWIPE_DOWN))  slide();
}

void Game::startGame() {
    m_audio.playStart();
    m_score = 0; m_coins = 0; m_distance = 0; m_speed = BASE_SPEED;
    m_lane = 1; m_jumpY = 0; m_vy = 0; m_jumps = 0; m_slideTime = 0;
    m_runT = 0; m_spawnT = 1.3f; m_combo = 0; m_comboT = 0;
    m_shake = 0; m_overT = 0; m_newBest = false;
    m_mode = Mode::Playing; m_paused = false;
    m_entities.reset();
    m_scene.reset();
}

void Game::gameOver() {
    if (m_mode != Mode::Playing) return;
    m_mode = Mode::Over;
    m_overT = 0; m_shake = 0.55f;
    m_audio.playHit();
    if (static_cast<int>(m_score) > m_best) {
        m_best = static_cast<int>(m_score);
        saveBest();
        m_newBest = true;
    }
}

void Game::move(int dir) {
    if (m_mode != Mode::Playing || m_paused) return;
    int n = clampi(m_lane + dir, 0, 2);
    if (n != m_lane) { m_lane = n; m_audio.playMove(); }
}

void Game::jump() {
    if (m_mode != Mode::Playing || m_paused) return;
    if (m_jumps < 2) {
        m_vy = (m_jumps == 0) ? 10.2f : 8.4f;
        m_jumps++;
        m_slideTime = 0;
        m_audio.playJump();
        m_entities.burst({ m_player.position().x, 0.15f, 0 }, NEON_CYAN, 10);
    }
}

void Game::slide() {
    if (m_mode != Mode::Playing || m_paused) return;
    if (m_jumpY > 0.05f) { m_vy = std::fmin(m_vy, -12.0f); m_slideTime = 0.55f; return; }
    m_slideTime = 0.78f;
    m_audio.playSlide();
}

void Game::spawnTick(float dt) {
    m_spawnT -= dt;
    if (m_spawnT <= 0) {
        m_entities.spawnPattern();
        m_spawnT = std::fmax(0.62f, 1.42f - (m_speed - BASE_SPEED) * 0.017f) + randf(0, 0.28f);
    }
}

void Game::update(float dt) {
    m_speed = std::fmin(MAX_SPEED, BASE_SPEED + m_distance * 0.021f);
    float moveZ = m_speed * dt;
    m_distance += moveZ;
    m_score += moveZ * 2;

    m_scene.update(moveZ);
    m_runT += dt * (9 + m_speed * 0.13f);

    bool sliding = m_slideTime > 0 && m_jumpY <= 0.05f;
    m_player.update(dt, m_speed, m_lane, sliding, m_jumpY);
    if (m_jumpY > 0 || m_vy > 0) {
        m_vy -= 26 * dt;
        m_jumpY += m_vy * dt;
        if (m_jumpY <= 0) {
            m_jumpY = 0; m_vy = 0; m_jumps = 0;
            m_entities.burst({ m_player.position().x, 0.1f, 0 }, { 127, 141, 255, 255 }, 8);
        }
    }
    if (m_slideTime > 0) m_slideTime -= dt;

    spawnTick(dt);
    m_entities.update(dt, moveZ, m_runT);

    for (auto& o : m_entities.obstacles()) {
        if (!o.active || o.hit) continue;
        if (std::fabs(o.pos.z) < 1.15f && std::fabs(o.pos.x - m_player.position().x) < Player::HIT_HALF_W) {
            bool safe = (o.type == ObstacleType::Hurdle && m_jumpY > 0.85f) ||
                        (o.type == ObstacleType::Gate && sliding);
            if (!safe) { o.hit = true; gameOver(); return; }
        }
    }

    for (auto& c : m_entities.coins()) {
        if (!c.active) continue;
        if (std::fabs(c.pos.z) < 1.1f &&
            std::fabs(c.pos.x - m_player.position().x) < 0.95f &&
            std::fabs(c.pos.y - (m_jumpY + 1.0f)) < 1.05f) {
            c.active = false;
            m_coins++; m_combo++; m_comboT = 2.2f;
            m_score += 100 * std::fmin(5, (m_combo + 4) / 5);
            m_entities.burst(c.pos, NEON_GOLD, 10);
            m_audio.playCoin();
        }
    }
    if (m_comboT > 0) { m_comboT -= dt; if (m_comboT <= 0) m_combo = 0; }
    if (m_shake > 0) m_shake = std::fmax(0, m_shake - dt);
}

void Game::draw() {
    BeginDrawing();
    m_scene.drawSky();

    float sx = m_shake ? randf(-0.5f, 0.5f) * m_shake * 1.2f : 0;
    float sy = m_shake ? randf(-0.5f, 0.5f) * m_shake : 0;
    m_camera.position.x = damp(m_camera.position.x, m_player.position().x * 0.32f + sx, 0.001f, GetFrameTime());
    m_camera.position.y = 3.5f + sy + (m_mode == Mode::Playing ? std::fmin(0.35f, (m_speed - BASE_SPEED) * 0.012f) : 0);
    m_camera.target = { m_player.position().x * 0.22f, 1.25f, -7 };

    BeginMode3D(m_camera);
    m_scene.drawBackdrop();
    m_scene.drawTrack();
    bool sliding = m_slideTime > 0 && m_jumpY <= 0.05f;
    if (m_mode == Mode::Over) {
        rlPushMatrix();
        rlTranslatef(m_player.position().x, m_player.position().y + m_jumpY, 0);
        rlRotatef(std::fmin(90.0f, m_overT * 260.0f), 0, 0, 1);
        rlTranslatef(-m_player.position().x, -(m_player.position().y + m_jumpY), 0);
        m_player.draw(m_runT, m_speed, m_jumpY, true);
        rlPopMatrix();
    } else {
        m_player.draw(m_runT, m_speed, m_jumpY, sliding);
    }
    m_entities.draw(m_runT);
    EndMode3D();

    // HUD
    int sw = GetScreenWidth(), sh = GetScreenHeight();
    DrawRectangle(0, 0, sw, 2, NEON_CYAN);

    rounded(18, 18, 175, 70, 12, withAlpha({ 9, 14, 38, 255 }, 0.62f));
    text("SCORE", 32, 26, 13, { 142, 168, 200, 255 });
    text(TextFormat("%d", static_cast<int>(m_score)), 32, 46, 24, NEON_INK);
    text(TextFormat("距离 %d m", static_cast<int>(m_distance)), 20, 94, 13, { 169, 195, 221, 255 });

    rounded(sw - 160, 18, 142, 70, 12, withAlpha({ 9, 14, 38, 255 }, 0.62f));
    text("ENERGY", sw - 146, 26, 13, { 142, 168, 200, 255 });
    text(TextFormat("%d", m_coins), sw - 146, 46, 24, NEON_GOLD);
    const char* spd = TextFormat("速度等级 %d", std::fmin(9, static_cast<int>((m_speed - BASE_SPEED) / 3.5f) + 1));
    text(spd, sw - textW(spd, 13) - 20, 94, 13, { 169, 195, 221, 255 });

    rounded(18, sh - 50, 135, 32, 10, withAlpha({ 9, 14, 38, 255 }, 0.62f));
    text(TextFormat("BEST  %d", m_best), 28, sh - 43, 14, NEON_INK);
    const char* soundText = m_audio.muted() ? "音效：关" : "音效：开";
    int soundW = textW(soundText, 13) + 24;
    rounded(sw - soundW - 18, sh - 50, soundW, 32, 10, withAlpha({ 9, 14, 38, 255 }, 0.62f));
    text(soundText, sw - soundW - 6, sh - 43, 13, { 191, 230, 255, 255 });
    // 音效按钮点击区
    if (isButtonClicked(sw - soundW - 18, sh - 50, soundW, 32)) m_audio.toggle();

    if (m_combo >= 5) {
        const char* ctext = TextFormat("连击 x%d", std::fmin(5, (m_combo + 4) / 5));
        text(ctext, sw / 2 - textW(ctext, 18) / 2, 96, 18, NEON_GOLD);
    }

    if (m_mode == Mode::Ready) showPanel(0);
    else if (m_mode == Mode::Over && m_overT > 1.15f) showPanel(1);
    else if (m_paused) showPanel(2);

    EndDrawing();
}

void Game::showPanel(int kind) {
    int sw = GetScreenWidth(), sh = GetScreenHeight();
    DrawRectangle(0, 0, sw, sh, withAlpha({ 3, 5, 18, 255 }, 0.82f));
    int pw = std::fmin(520, sw - 40);
    int ph = (kind == 0) ? 440 : (kind == 1) ? 370 : 250;
    int px = (sw - pw) / 2, py = (sh - ph) / 2;

    rounded(px, py, pw, ph, 20, { 16, 22, 56, 245 });
    DrawRectangleLinesEx({ static_cast<float>(px), static_cast<float>(py),
                           static_cast<float>(pw), static_cast<float>(ph) }, 1, withAlpha(NEON_CYAN, 0.4f));

    if (kind == 0) {
        text("3D ENDLESS RUNNER", sw / 2 - textW("3D ENDLESS RUNNER", 12) / 2, py + 28, 12, NEON_CYAN);
        text("霓虹酷跑", sw / 2 - textW("霓虹酷跑", 44) / 2, py + 50, 44, NEON_INK);
        text("在赛博都市的霓虹轨道上全力冲刺。", sw / 2 - textW("在赛博都市的霓虹轨道上全力冲刺。", 14) / 2, py + 118, 14, { 170, 192, 218, 255 });
        text("变换跑道、跃过路障、俯身穿门，收集能量币刷新纪录。", sw / 2 - textW("变换跑道、跃过路障、俯身穿门，收集能量币刷新纪录。", 12) / 2, py + 145, 12, { 170, 192, 218, 255 });

        rounded(px + 40, py + 185, pw - 80, 150, 12, { 24, 30, 60, 200 });
        text("← → / A D     左右变道", px + 60, py + 200, 14, NEON_CYAN);
        text("空格 / ↑       跳跃（可二段跳）", px + 60, py + 235, 14, NEON_CYAN);
        text("↓ / S          下滑穿光门", px + 60, py + 270, 14, NEON_CYAN);
        text("P / Esc        暂停游戏", px + 60, py + 305, 14, NEON_CYAN);

        int bx = sw / 2 - 95;
        rounded(bx, py + 350, 190, 50, 12, NEON_CYAN);
        text("开始奔跑", sw / 2 - textW("开始奔跑", 17) / 2, py + 365, 17, NEON_DARK);
        text(TextFormat("历史最高  %d    ·    手机可滑动屏幕", m_best),
             sw / 2 - textW(TextFormat("历史最高  %d    ·    手机可滑动屏幕", m_best), 11) / 2,
             py + 410, 11, { 125, 147, 176, 255 });
        if (IsKeyPressed(KEY_ENTER) || isButtonClicked(bx, py + 350, 190, 50)) startGame();
    } else if (kind == 1) {
        text("RUN COMPLETE", sw / 2 - textW("RUN COMPLETE", 12) / 2, py + 24, 12, NEON_CYAN);
        text("游戏结束", sw / 2 - textW("游戏结束", 36) / 2, py + 46, 36, NEON_INK);
        if (m_newBest)
            text("新纪录！", sw / 2 - textW("新纪录！", 14) / 2, py + 96, 14, NEON_GOLD);

        int cols[3] = { static_cast<int>(m_score), m_coins, static_cast<int>(m_distance) };
        const char* labels[3] = { "SCORE", "ENERGY", "DISTANCE(m)" };
        for (int i = 0; i < 3; ++i) {
            int cx = px + 30 + i * 155;
            rounded(cx, py + 130, 140, 82, 10, { 26, 32, 62, 255 });
            text(labels[i], cx + 14, py + 142, 11, { 136, 161, 189, 255 });
            text(TextFormat("%d", cols[i]), cx + 14, py + 168, 20, WHITE);
        }
        int bx = sw / 2 - 95;
        rounded(bx, py + 245, 190, 50, 12, NEON_CYAN);
        text("再跑一次", sw / 2 - textW("再跑一次", 17) / 2, py + 260, 17, NEON_DARK);
        text("按 R 快速重开", sw / 2 - textW("按 R 快速重开", 12) / 2, py + 310, 12, { 125, 147, 176, 255 });
        if (isButtonClicked(bx, py + 245, 190, 50)) startGame();
    } else {
        text("PAUSED", sw / 2 - textW("PAUSED", 12) / 2, py + 30, 12, NEON_CYAN);
        text("已暂停", sw / 2 - textW("已暂停", 36) / 2, py + 52, 36, NEON_INK);
        text("深呼吸，霓虹轨道还在等你。", sw / 2 - textW("深呼吸，霓虹轨道还在等你。", 14) / 2,
             py + 108, 14, { 170, 192, 218, 255 });
        int bx = sw / 2 - 95;
        rounded(bx, py + 160, 190, 50, 12, NEON_CYAN);
        text("继续游戏", sw / 2 - textW("继续游戏", 17) / 2, py + 175, 17, NEON_DARK);
        if (isButtonClicked(bx, py + 160, 190, 50) || IsKeyPressed(KEY_P) || IsKeyPressed(KEY_ESCAPE))
            m_paused = false;
    }
}

} // namespace nr

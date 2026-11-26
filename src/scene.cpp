#include "scene.h"
#include <cmath>
#include <cstdlib>

namespace nr {

// 生成一张"夜晚楼体 + 随机亮窗"的程序化贴图（无需外部图片资源）
static Texture2D makeWindowTexture(int hueDeg) {
    const int W = 64, H = 128;
    Image img = GenImageColor(W, H, { 5, 7, 15, 255 });
    const int cols = 4, rows = 10;
    float cw = static_cast<float>(W) / cols;
    float ch = static_cast<float>(H) / rows;
    for (int r = 0; r < rows; ++r) {
        for (int c = 0; c < cols; ++c) {
            int x = static_cast<int>(c * cw) + 2;
            int y = static_cast<int>(r * ch) + 2;
            int ww = static_cast<int>(cw) - 4;
            int hh = static_cast<int>(ch) - 4;
            if (std::rand() % 100 < 44) {
                float light = randf(0.42f, 0.78f);
                Color win = ColorFromHSV(static_cast<float>(hueDeg), 0.85f, light);
                win.a = static_cast<unsigned char>(randf(140, 255));
                ImageDrawRectangle(&img, x, y, ww, hh, win);
            } else {
                ImageDrawRectangle(&img, x, y, ww, hh, { 14, 20, 38, 90 });
            }
        }
    }
    Texture2D tex = LoadTextureFromImage(img);
    UnloadImage(img);
    return tex;
}

Scene::Scene() {
    const int hues[5] = { 190, 45, 275, 320, 160 };
    for (int i = 0; i < 5; ++i) m_windowTex[i] = makeWindowTexture(hues[i]);
    m_cubeModel = LoadModelFromMesh(GenMeshCube(1, 1, 1));
    reset();
}

Scene::~Scene() {
    for (int i = 0; i < 5; ++i) UnloadTexture(m_windowTex[i]);
    UnloadModel(m_cubeModel);
}

void Scene::reset() {
    for (int i = 0; i < SEG_COUNT; ++i) {
        m_segZ[i] = 20.0f - i * SEG_LEN;
        for (int b = 0; b < 6; ++b) {
            Building& bd = m_buildings[i][b];
            bd.h = randf(6, 21);
            bd.w = randf(1.7f, 3.7f);
            bd.d = randf(1.7f, 3.5f);
            int side = (b < 3) ? -1 : 1;
            bd.bx = side * randf(6.5f, 11.5f);
            bd.bz = (b % 3) * 11.0f - (side < 0 ? 12.0f : 8.0f);
            bd.tex = randi(0, 4);
            bd.antenna = (std::rand() % 100) > 45;
        }
    }
}

void Scene::update(float moveZ) {
    for (int i = 0; i < SEG_COUNT; ++i) {
        m_segZ[i] += moveZ;
        if (m_segZ[i] > 50.0f) m_segZ[i] -= SEG_COUNT * SEG_LEN;
    }
}

void Scene::drawSky() const {
    const int h = GetScreenHeight();
    for (int y = 0; y < h; ++y) {
        float t = static_cast<float>(y) / h;
        Color top = { 4, 6, 24, 255 };
        Color bot = { 60, 14, 66, 255 };
        Color c = {
            static_cast<unsigned char>(lerpf(top.r, bot.r, t)),
            static_cast<unsigned char>(lerpf(top.g, bot.g, t)),
            static_cast<unsigned char>(lerpf(top.b, bot.b, t)),
            255
        };
        DrawLine(0, y, GetScreenWidth(), y, c);
    }
}

void Scene::drawBackdrop() const {
    BeginBlendMode(BLEND_ADDITIVE);
    for (int i = 6; i >= 0; --i) {
        float r = 8.0f + i * 2.6f;
        Color c = withAlpha(i < 2 ? NEON_GOLD : NEON_PINK, 0.045f + (6 - i) * 0.018f);
        DrawSphere({ 0, 26, -300 }, r, c);
    }
    EndBlendMode();
    for (int i = 0; i < 120; ++i) {
        float a = static_cast<float>(i) * 2.399963f;
        float y = 0.15f + (i % 17) / 20.0f;
        float rad = 200.0f + (i % 7) * 24.0f;
        Vector3 p = { std::cos(a) * rad, y * 180.0f, std::sin(a) * rad - 100 };
        DrawLine3D(p, { p.x + 0.9f, p.y, p.z }, withAlpha(NEON_CYAN, 0.55f));
    }
}

void Scene::drawTrack() const {
    for (int s = 0; s < SEG_COUNT; ++s) {
        float z = m_segZ[s];
        DrawCube({ 0, -0.22f, z }, 7.9f, 0.4f, SEG_LEN, { 11, 17, 36, 255 });
        DrawCube({ 0, -0.56f, z }, 8.3f, 0.5f, SEG_LEN, { 5, 8, 20, 255 });
        DrawPlane({ 0, -0.62f, z }, { 90, SEG_LEN }, { 7, 9, 26, 255 });

        for (float x : { -1.18f, 1.18f }) {
            DrawCube({ x, 0.012f, z }, 0.045f, 0.02f, SEG_LEN, withAlpha(NEON_CYAN, 0.8f));
            for (float dz = -14; dz <= 14; dz += 3.2f)
                DrawCube({ x, 0.026f, z + dz }, 0.075f, 0.025f, 0.62f, { 143, 246, 255, 255 });
        }
        for (float dz = -12; dz <= 12; dz += 7.5f)
            for (float x : LANES)
                DrawCube({ x, 0.025f, z + dz }, 0.16f, 0.02f, 0.34f, { 143, 246, 255, 255 });
        for (float dz = -14; dz <= 14; dz += 5)
            DrawCube({ 0, 0.018f, z + dz }, 7.9f, 0.022f, 0.09f,
                     withAlpha({ 45, 127, 168, 255 }, 0.4f));

        for (float x : { -3.98f, 3.98f }) {
            DrawCube({ x, 0.2f, z }, 0.13f, 0.18f, SEG_LEN, { 19, 26, 54, 255 });
            DrawCube({ x, 0.33f, z }, 0.07f, 0.055f, SEG_LEN, NEON_PINK);
            for (float pz = -13; pz <= 13; pz += 10) {
                DrawCube({ x, 0.42f, z + pz }, 0.10f, 0.85f, 0.10f, { 19, 26, 54, 255 });
                DrawSphere({ x, 0.9f, z + pz }, 0.10f, { 255, 90, 223, 255 });
            }
        }

        // 建筑（预生成数据，稳定不闪烁）
        for (int b = 0; b < 6; ++b) {
            const Building& bd = m_buildings[s][b];
            Vector3 pos = { bd.bx, bd.h / 2 - 0.4f, z + bd.bz };
            Vector3 size = { bd.w, bd.h, bd.d };
            // 用带窗户贴图的模型绘制（每栋楼使用对应色系贴图）
            SetMaterialTexture(&m_cubeModel.materials[0], MATERIAL_MAP_DIFFUSE, m_windowTex[bd.tex]);
            SetMaterialTexture(&m_cubeModel.materials[0], MATERIAL_MAP_EMISSION, m_windowTex[bd.tex]);
            DrawModelEx(m_cubeModel, pos, { 0, 1, 0 }, 0, size, WHITE);
            DrawCube({ bd.bx, bd.h - 0.1f, z + bd.bz }, bd.w * 0.72f, 0.55f, bd.d * 0.72f,
                     { 8, 12, 26, 255 });
            if (bd.antenna)
                DrawCube({ bd.bx, bd.h + 1.1f, z + bd.bz }, 0.05f, 2.0f, 0.05f,
                         (bd.tex % 2) ? NEON_CYAN : NEON_PINK);
        }
    }
}

} // namespace nr

// 霓虹酷跑 3D —— C++ / raylib 版入口
#include "game.h"
#include "raylib.h"

int main(int argc, char** argv) {
    (void)argc; (void)argv;
    // 配置窗口：可调整、居中、高 DPI
    SetConfigFlags(FLAG_WINDOW_RESIZABLE | FLAG_WINDOW_ALWAYS_RUN | FLAG_MSAA_4X_HINT);
    InitWindow(1280, 720, "霓虹酷跑 · 3D (C++/raylib)");
    if (!IsWindowReady()) return 1;
    SetWindowMinSize(480, 320);
    SetExitKey(KEY_NULL);   // 由游戏自己处理 Esc（暂停）

    nr::Game game;
    game.run();

    CloseWindow();
    return 0;
}

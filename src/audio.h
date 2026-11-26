#pragma once
// 程序化音效：运行时生成正弦/方波/锯齿/三角波，无需外部音频文件
// 音效播放后进入延迟回收池，避免提前 Unload 中断播放
#include "raylib.h"
#include <vector>

namespace nr {

struct ActiveSound { Sound sound; float ttl; };

class AudioSystem {
public:
    AudioSystem();
    ~AudioSystem();
    void update(float dt);   // 每帧调用，回收播放完毕的音效
    void toggle();
    bool muted() const { return m_muted; }
    void playJump();
    void playCoin();
    void playHit();
    void playStart();
    void playMove();
    void playSlide();
private:
    void tone(float freq, float dur, int waveType, float vol, float toFreq);
    bool m_muted;
    std::vector<ActiveSound> m_active;
};

} // namespace nr

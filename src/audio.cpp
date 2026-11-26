#include "audio.h"
#include "utils.h"
#include <cmath>
#include <cstdlib>

namespace nr {

// 振荡器类型：0=正弦 1=方波 2=锯齿 3=三角
static float osc(int type, float phase) {
    switch (type) {
        case 1: return (phase < 0.5f) ? 1.0f : -1.0f;                 // 方波
        case 2: return 2.0f * phase - 1.0f;                           // 锯齿
        case 3: return 1.0f - 4.0f * std::fabs(phase - 0.5f);         // 三角
        default: return std::sin(phase * 6.2831853f);                 // 正弦
    }
}

AudioSystem::AudioSystem() : m_muted(false) {
    InitAudioDevice();
}

AudioSystem::~AudioSystem() {
    for (auto& a : m_active) UnloadSound(a.sound);
    m_active.clear();
    if (IsAudioDeviceReady()) CloseAudioDevice();
}

void AudioSystem::update(float dt) {
    for (int i = static_cast<int>(m_active.size()) - 1; i >= 0; --i) {
        m_active[i].ttl -= dt;
        if (m_active[i].ttl <= 0) {
            UnloadSound(m_active[i].sound);
            m_active.erase(m_active.begin() + i);
        }
    }
}

void AudioSystem::toggle() { m_muted = !m_muted; }

void AudioSystem::tone(float freq, float dur, int waveType, float vol, float toFreq) {
    if (m_muted || !IsAudioDeviceReady()) return;
    const int sampleRate = 44100;
    int count = static_cast<int>(sampleRate * dur);
    if (count < 1) return;
    short* data = static_cast<short*>(std::malloc(count * sizeof(short)));
    if (!data) return;
    float phase = 0.0f;
    for (int i = 0; i < count; ++i) {
        float t = static_cast<float>(i) / count;
        float f = lerpf(freq, toFreq > 0 ? toFreq : freq, t);
        phase += f / sampleRate;
        if (phase >= 1.0f) phase -= 1.0f;
        float env = std::sin(3.14159265f * t);
        env *= env;  // 平滑包络防爆音
        float s = osc(waveType, phase) * env * vol;
        data[i] = static_cast<short>(clampf(s, -1.0f, 1.0f) * 32767);
    }
    Wave wave = { static_cast<unsigned int>(count), static_cast<unsigned int>(sampleRate), 16, 1, data };
    Sound sound = LoadSoundFromWave(wave);  // 内部复制采样
    std::free(data);
    PlaySound(sound);
    m_active.push_back({ sound, dur + 0.15f });  // 播放完再回收
}

void AudioSystem::playJump()  { tone(360, .18f, 1, .05f, 720); }
void AudioSystem::playCoin()  { tone(880, .09f, 0, .06f, 1320); tone(1320, .13f, 0, .04f, 1760); }
void AudioSystem::playHit()   { tone(220, .50f, 2, .10f, 45); }
void AudioSystem::playStart() { tone(440, .12f, 3, .06f, 660); tone(660, .18f, 3, .05f, 990); }
void AudioSystem::playMove()  { tone(300, .07f, 3, .025f, 420); }
void AudioSystem::playSlide() { tone(180, .14f, 2, .03f, 90); }

} // namespace nr

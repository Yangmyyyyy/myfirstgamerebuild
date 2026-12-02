#pragma once
#include "raylib.h"

// 结尾先覆盖最后一帧战斗画面，再在纯黑背景上滚动同一份制作名单。
class EndingScene
{
public:
    void Reset();
    void Update(float deltaTime);
    void Draw(const Font& font) const;
    bool IsRolling() const { return phase != Phase::Fade; }
    bool IsFinished() const { return phase == Phase::Finished; }
    float GetFadeAlpha() const;
    float GetCreditsOffset() const;
private:
    enum class Phase { Fade, Credits, Finished };
    Phase phase = Phase::Fade;
    float elapsed = 0.0f;
};

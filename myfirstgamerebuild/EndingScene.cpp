#include "EndingScene.h"
#include "GameConfig.h"
#include "GameText.h"
#include <algorithm>
#include <cmath>

void EndingScene::Reset() { phase = Phase::Fade; elapsed = 0.0f; }
float EndingScene::GetFadeAlpha() const
{
    if (IsRolling()) return 1.0f;
    return std::clamp(elapsed / GameConfig::EndingFadeDuration,0.0f,1.0f);
}
float EndingScene::GetCreditsOffset() const
{
    return IsRolling() ? elapsed * GameConfig::EndingCreditsSpeed : 0.0f;
}
void EndingScene::Update(float deltaTime)
{
    if (IsFinished()) return;
    elapsed += std::max(0.0f,deltaTime);
    if (phase == Phase::Fade && elapsed >= GameConfig::EndingFadeDuration)
    {
        elapsed -= GameConfig::EndingFadeDuration;
        phase = Phase::Credits;
    }
    if (phase == Phase::Credits)
    {
        constexpr int count = sizeof(GameText::CreditsLines) / sizeof(GameText::CreditsLines[0]);
        float lastBottom = GameConfig::ScreenHeight + 40.0f + 112.0f +
            (count-1) * GameConfig::EndingCreditsLineHeight + 24.0f - GetCreditsOffset();
        if (lastBottom < -40.0f) phase = Phase::Finished; // 最后一行完全移出屏幕后才返回标题。
    }
}
void EndingScene::Draw(const Font& font) const
{
    if (!IsRolling())
    {
        DrawRectangle(0,0,GameConfig::ScreenWidth,GameConfig::ScreenHeight,Fade(BLACK,GetFadeAlpha()));
        return;
    }
    ClearBackground(BLACK);
    auto centered = [&](const char* text,float y,float size,Color color)
    {
        float width = MeasureTextEx(font,text,size,0).x;
        DrawTextEx(font,text,{std::round((GameConfig::ScreenWidth-width)/2),std::round(y)},size,0,color);
    };
    float y = GameConfig::ScreenHeight + 40.0f - GetCreditsOffset();
    centered(GameText::Title,y,48,{255,230,157,255});
    y += 112.0f;
    for (const char* line : GameText::CreditsLines)
    {
        centered(line,y,24,RAYWHITE);
        y += GameConfig::EndingCreditsLineHeight;
    }
}

// Day15复习：Phase是当前阶段，elapsed是这个阶段已经过去的秒数。
// 淡黑结束时减去已用的淡黑时长，剩余小数时间继续用于字幕，避免帧率改变总时长。
// 主循环暂停时不调用本Update，所以字幕位置和淡黑进度一起停止。

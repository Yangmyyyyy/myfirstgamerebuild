#pragma once
#include "GameConfig.h"
#include <algorithm>

// Day13 助手代做：只换算时间，不修改FPS，也不保存可能忘记复位的全局倍率。
namespace GameTime
{
    inline float GetDeltaTime(float realDeltaTime, float impactTimeLeft)
    {
        float realTime = std::max(0.0f, realDeltaTime);
        float slowTime = std::clamp(impactTimeLeft, 0.0f, realTime); // 本帧还有多少现实秒处于慢动作
        float normalTime = realTime - slowTime; // 跨过0.4秒结束点时，余下部分恢复正常
        return slowTime * GameConfig::StaggerTimeScale + normalTime; // 例如0.02秒全在慢动作中，得到0.014秒
    }
}

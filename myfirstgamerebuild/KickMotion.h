#pragma once
#include "GameConfig.h"
#include <algorithm>

// 计算踢击已进行elapsed秒时，总共应前进的距离；不在这里直接修改角色位置。
namespace KickMotion
{
    inline float GetDistance(float elapsed)
    {
        float progress = (elapsed - GameConfig::KickStepStart) /
            (GameConfig::KickStepEnd - GameConfig::KickStepStart);
        progress = std::clamp(progress, 0.0f, 1.0f); // 开始前固定为0，结束后固定为1
        float smoothProgress = progress * progress * (3.0f - 2.0f * progress);
        // 前后慢、中间快；Player每帧只使用新增距离，再交给墙体碰撞处理。
        return GameConfig::KickStepDistance * smoothProgress;
    }
}

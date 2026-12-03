#pragma once
#include "raylib.h"
#include "GameConfig.h"
#include <algorithm>

// 玩家/哥布林共用的短促反馈，只计算位移；真正移动仍交给各实体的碰撞函数。
struct HitFeedback
{
    float timeLeft = 0.0f;
    float signedDistance = 0.0f;
    void Reset()
    {
        timeLeft = 0.0f;
        signedDistance = 0.0f;
    }
    bool IsActive() const { return timeLeft > 0.0f; }
    void Start(float direction, float distance)
    {
        signedDistance = (direction < 0.0f ? -1.0f : 1.0f) * distance;
        timeLeft = GameConfig::HitReactionDuration;
    }
    float Advance(float deltaTime)
    {
        if (!IsActive())
            return 0.0f;
        const float duration = GameConfig::HitReactionDuration;
        float before = 1.0f - timeLeft / duration;
        timeLeft = std::max(0.0f, timeLeft - std::max(0.0f, deltaTime));
        float after = 1.0f - timeLeft / duration;
        // 累计曲线2t-t²从0到1，前快后慢；本帧只取新增距离，末帧也不会多走。
        return signedDistance * ((2.0f * after - after * after) - (2.0f * before - before * before));
    }
    Vector2 GetDrawOffset() const
    {
        if (!IsActive())
            return {};
        float elapsed = GameConfig::HitReactionDuration - timeLeft;
        int step = static_cast<int>(elapsed / GameConfig::HitShakeStep);
        float x = step % 2 == 0 ? GameConfig::HitShakePixels : -GameConfig::HitShakePixels;
        return {x, 0.0f}; // 只左右轻抖，结束后返回零，不缩放或变形模型。
    }
};

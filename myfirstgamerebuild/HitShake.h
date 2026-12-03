#pragma once

namespace HitShake
{
    // 仅用于绘制，四次交替偏移逐渐减小，不修改实际坐标。
    inline float GetOffsetX(float elapsed)
    {
        constexpr float step = 0.025f;
        constexpr float duration = 4.0f * step;
        if (elapsed < 0.0f || elapsed >= duration)
            return 0.0f;
        constexpr float offsets[] = {4.0f, -3.0f, 2.0f, -1.0f};
        return offsets[static_cast<int>(elapsed / step)];
    }
}

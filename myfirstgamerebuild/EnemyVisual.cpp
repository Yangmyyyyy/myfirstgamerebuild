#include "EnemyVisual.h"
#include <algorithm>
#include <filesystem>

namespace
{
    constexpr float FrameSize = 150.0f; // 原包每格150×150，透明留白也在格内。
    constexpr float Scale = 2.0f; // Goblin本体约36像素高，2倍约72，与玩家接近。
    constexpr float HurtDuration = 0.24f; // 三张原色受击姿势，每张0.08秒。
    constexpr float DeathDuration = 0.48f; // 死亡4帧，播放一次后隐藏。
}

void EnemyVisual::Load(const char* resourceDirectory)
{
    Unload();
    const auto folder = std::filesystem::path(resourceDirectory) / "enemies" / "goblin";
    const char* files[] = { "Idle.png", "Run.png", "Take Hit.png", "Death.png" };
    for (int i = 0; i < 4; ++i)
    {
        textures[i] = LoadTexture((folder / files[i]).string().c_str());
        if (textures[i].id != 0) SetTextureFilter(textures[i], TEXTURE_FILTER_POINT);
    }
}

void EnemyVisual::OnDamage(bool dead)
{
    motion = dead ? Motion::Dead : Motion::Hurt;
    animationTime = 0.0f; // 结算发生在Draw前，命中当帧就能显示首帧。
    hurtTimeLeft = dead ? 0.0f : HurtDuration;
}

void EnemyVisual::Update(float deltaTime, bool moving, bool dead, float facing)
{
    facingDirection = facing;
    Motion next = Motion::Idle;
    if (dead) next = Motion::Dead; // 死亡优先，不能被走路或受击覆盖。
    else if (hurtTimeLeft > 0.0f) next = Motion::Hurt;
    else if (moving) next = Motion::Walk;

    if (motion != next) { motion = next; animationTime = 0.0f; }
    animationTime += deltaTime;
    hurtTimeLeft = std::max(0.0f, hurtTimeLeft - deltaTime);
}

void EnemyVisual::Draw(const Rectangle& body) const
{
    const int animation = static_cast<int>(motion);
    if (motion == Motion::Dead && animationTime >= DeathDuration) return;
    if (textures[animation].id == 0)
    {
        if (motion != Motion::Dead) DrawRectangleRec(body, BLUE);
        return; // 资源缺失时保留原测试方块。
    }

    int frame = 0;
    if (motion == Motion::Hurt)
    {
        // 原图第2张是纯白闪光：明确跳过，只读原色的第1、3、4张。
        const int originalFrames[] = { 0, 2, 3 };
        const int step = std::min(2, static_cast<int>(animationTime / 0.08f));
        frame = originalFrames[step];
    }
    else if (motion == Motion::Dead)
        frame = std::min(3, static_cast<int>(animationTime / 0.12f));
    else if (motion == Motion::Walk)
        frame = static_cast<int>(animationTime / 0.09f) % 8; // Goblin跑步原图8帧，不能沿用骷髅4帧。
    else
        frame = static_cast<int>(animationTime / 0.18f) % 4; // 待机4帧。

    Rectangle source = { frame * FrameSize, 0, FrameSize, FrameSize };
    const float centerX = body.x + body.width / 2.0f;
    const float footY = body.y + body.height;
    float x = centerX - 75.0f * Scale; // 固定身体参考点，不跟随武器和摆动脚左右跳。
    if (facingDirection < 0.0f)
    {
        source.width = -source.width;
        x = centerX - (FrameSize - 75.0f) * Scale;
    }
    // WHITE是保留贴图原色的乘色，不是闪白；未使用变白Shader或白色覆盖层。
    DrawTexturePro(textures[animation], source,
        { x, footY - 101.0f * Scale, FrameSize * Scale, FrameSize * Scale }, {0,0}, 0, WHITE);
}

void EnemyVisual::Unload()
{
    for (auto& texture : textures)
    {
        if (texture.id != 0) UnloadTexture(texture);
        texture = {};
    }
    motion = Motion::Idle;
    animationTime = hurtTimeLeft = 0.0f;
    facingDirection = 1.0f;
}

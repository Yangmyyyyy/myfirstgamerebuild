#pragma once
#include "raylib.h"

// 助手代做：只管理哥布林外观；巡逻、索敌和血量仍由Enemy管理。
class EnemyVisual
{
public:
    EnemyVisual() = default;
    EnemyVisual(const EnemyVisual&) = delete; // 纹理独占，避免复制后重复释放。
    EnemyVisual& operator=(const EnemyVisual&) = delete;
    void Load(const char* resourceDirectory);
    void Unload();
    void OnDamage(bool dead); // 扣血后通知：普通受击或死亡。
    void Update(float deltaTime, bool moving, bool dead, float facing);
    void Draw(const Rectangle& body) const;
    bool IsHurt() const { return hurtTimeLeft > 0.0f; }

private:
    enum class Motion { Idle, Walk, Hurt, Dead };
    Texture2D textures[4] = {};
    Motion motion = Motion::Idle;
    float animationTime = 0.0f;
    float hurtTimeLeft = 0.0f;
    float facingDirection = 1.0f;
};

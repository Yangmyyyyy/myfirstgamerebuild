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
    void Update(float deltaTime, bool moving, bool dead, float facing,
        bool attacking, float timeLeft); // 新增：是否出刀、出刀剩余秒数
    void Draw(const Rectangle& body) const;
    bool IsHurt() const { return hurtTimeLeft > 0.0f; }

private:
    enum class Motion { Idle, Walk, Hurt, Dead, Attack }; // 追加攻击，保留旧动作顺序
    Texture2D textures[5] = {}; // 保存5套动作纹理：待机、跑步、受击、死亡、攻击
    Motion motion = Motion::Idle;
    float animationTime = 0.0f;
    float hurtTimeLeft = 0.0f;
    float facingDirection = 1.0f;
    float attackElapsed = 0.0f; // 保存出刀已过去的时间，供Update写入、Draw读取
};

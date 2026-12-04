#pragma once
#include "raylib.h"

// 助手代做：只管理哥布林外观；巡逻、索敌、韧性和存亡仍由Enemy管理。
class EnemyVisual
{
public:
    EnemyVisual() = default;
    EnemyVisual(const EnemyVisual&) = delete; // 纹理独占，避免复制后重复释放。
    EnemyVisual& operator=(const EnemyVisual&) = delete;
    void Load(const char* resourceDirectory);
    void Unload();
    void Reset(); // 重置动画状态，保留已经加载的图片
    void OnDamage(bool dead); // 扣血后通知：普通受击或死亡。
    void OnStaggered(); // 进入破防时当帧启动受击过渡，不修改生命或韧性
    bool Update(float deltaTime, bool moving, bool dead, float facing, bool attacking, float timeLeft,
                float staggerLeft); // 本帧跨过步态落脚帧时返回true
    void Draw(const Rectangle& body) const;
    void DrawHorizontal(const Rectangle& body) const; // 横躺时只循环现有眩晕第5～8帧
    bool IsHurt() const { return hurtTimeLeft > 0.0f; }

private:
    enum class Motion
    {
        Idle,
        Walk,
        Hurt,
        Dead,
        Attack,
        Staggered
    }; // 最后追加破防动作，保留旧动作编号
    Texture2D textures[6] = {}; // 保存6张动作图集，下标为0到5
    Motion motion = Motion::Idle;
    float animationTime = 0.0f;
    float hurtTimeLeft = 0.0f;
    float facingDirection = 1.0f;
    float attackElapsed = 0.0f; // 保存出刀已过去的时间，供Update写入、Draw读取
    float staggerTimeLeft = 0.0f; // 保存玩法传来的剩余现实秒数，Draw据此选择破防阶段
};

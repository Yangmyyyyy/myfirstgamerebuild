#pragma once
#include "BossVisual.h"
#include "GameConfig.h"
class World;
enum class BossState { Idle, CastWindup, CastRelease, Spell, Interrupted, Dead };

class Boss
{
public:
    void Load(const char* resourceDirectory);
    void Unload();
    void Reset(Vector2 spawn);
    void Update(float deltaTime, const World& world, const Rectangle& player);
    void TakeDamage(int damage); // 普攻可扣血，但非致命伤不能切走施法状态
    bool TryInterruptCast(); // 只在前摇返回true；释放后踢中也不能取消法术
    void Draw() const;
    void DrawSpell(const Rectangle& player) const;
    const Rectangle& GetBounds() const { return body; }
    int GetHealth() const { return health; }
    bool IsDead() const { return health<=0; }
    bool IsReady() const { return visual.IsReady(); }
    BossState GetState() const { return state; }
    int GetCastFrame() const; // 返回0～7，下标0就是图片第1帧
    int GetSpellFrame() const;
    bool IsRedWarning() const;
private:
    BossVisual visual;
    Rectangle body={0,0,GameConfig::BossBodyWidth,GameConfig::BossBodyHeight};
    int health=GameConfig::BossMaxHealth;
    float velocityY=0.0f;
    float facing=-1.0f;
    BossState state=BossState::Idle;
    float stateTime=0.0f; // 当前阶段已经经过多少秒，切阶段时从0重新开始
    float castCooldown=GameConfig::BossCastCooldown;
};

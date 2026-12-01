#pragma once
#include "BossVisual.h"
#include "GameConfig.h"
class World;

enum class BossState { Idle, CastWindup, CastRelease, Spell, Interrupted, Dead, Chase, Melee, Recovery };
enum class BossAction { Melee, Cast }; // 下一招：砍击和施法交替，不按随机数选择

class Boss
{
public:
    void Load(const char* resourceDirectory);
    void Unload();
    void Reset(Vector2 spawn);
    void Update(float deltaTime, const World& world, const Rectangle& player);
    void TakeDamage(int damage); // 普攻可扣血，施法或挥刀中不被非致命普攻打断
    bool TryInterruptCast(); // 只有红光施法前摇可踢断
    void OnParried(); // 蓝光砍击实际接触弹反时，结束这刀并播放受击
    bool IsMeleeActive() const;
    bool HasHitPlayer() const { return hasHitPlayer; }
    void MarkPlayerHit() { hasHitPlayer = true; } // 同一刀只结算一次
    Rectangle GetAttackBox() const;
    bool IsEngaged() const { return engaged; }
    void Draw() const;
    void DrawSpell(const Rectangle& player) const;
    const Rectangle& GetBounds() const { return body; }
    int GetHealth() const { return health; }
    bool IsDead() const { return health<=0; }
    bool IsReady() const { return visual.IsReady(); }
    BossState GetState() const { return state; }
    int GetCastFrame() const;
    int GetSpellFrame() const;
    int GetMeleeFrame() const;
    bool IsRedWarning() const;
    bool IsBlueWarning() const;
private:
    void FinishAction(); // 结束本招，进入短暂收招；下一招已在发动时记好
    BossVisual visual;
    Rectangle body={0,0,GameConfig::BossBodyWidth,GameConfig::BossBodyHeight};
    int health=GameConfig::BossMaxHealth;
    float velocityY=0.0f;
    float facing=-1.0f;
    BossState state=BossState::Idle;
    BossAction nextAction=BossAction::Melee;
    float stateTime=0.0f;
    bool engaged=false; // 玩家跳下入场高台后锁存true，不因跑远/跳高而脱战
    bool hasHitPlayer=false;
};

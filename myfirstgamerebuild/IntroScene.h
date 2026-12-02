#pragma once
class KeyPrompts; // 只声明类型，实际图标绘制在.cpp中调用
#include "PlayerVisual.h"
#include "BossVisual.h"
class World;

// 开场按阶段排动作；这里的演员不执行正式Player/Enemy AI或真实伤害。
enum class IntroStage
{
    BossEnter, BossTurn, HeroEnter, Faceoff, Windup, Dash, WaitForKick,
    Kick, AttackOne, AttackTwo, StunHold, BossEscape, HeroHesitate,
    HeroChase, FadeOut, Finished
};
struct IntroEvents
{
    bool heroStep=false, bossStep=false, slide=false, swing=false, hit=false;
};
class IntroScene
{
public:
    void Load(const char* resourceDirectory);
    void Unload();
    void Reset();
    void Update(float deltaTime, bool kickPressed);
    void Draw(const World& world, const Font& font, const KeyPrompts& prompts) const;
    IntroEvents ConsumeEvents();
    bool IsWaiting() const { return stage==IntroStage::WaitForKick; }
    bool IsFinished() const { return stage==IntroStage::Finished; }
    bool IsCharging() const { return stage==IntroStage::Windup || stage==IntroStage::Dash; }
    IntroStage GetStage() const { return stage; } // 供调试和演出回归检查读取
    const Rectangle& GetHeroBounds() const { return hero; }
    Vector2 GetBossFeet() const { return bossFeet; }
    float GetStageTime() const { return stageTime; }
    float GetStaggerTimeLeft() const;
    int GetCastFrame() const;
private:
    void Enter(IntroStage next);
    void Step(float seconds);
    void UpdateVisuals(float seconds);
    PlayerVisual heroVisual;
    BossVisual bossVisual;
    Rectangle hero={-100,460,40,40};
    Vector2 bossFeet={-180,500};
    IntroStage stage=IntroStage::BossEnter;
    float stageTime=0.0f, castTime=0.0f;
    float bossFacing=1.0f;
    float staggerElapsed=0.0f, bossHurtLeft=0.0f;
    float heroStepTime=0.0f, bossStepTime=0.0f;
    float attackStartX=0.0f;
    float kickStartX=0.0f; // 演出也使用同一份踢击前踏曲线
    bool staggering=false, strikeConnected=false;
    IntroEvents events;
};

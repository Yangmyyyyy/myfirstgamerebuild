#include "IntroScene.h"
#include "KeyPrompts.h"
#include "World.h"
#include "GameConfig.h"
#include "GameText.h"
#include "KickMotion.h"
#include <algorithm>
#include <cmath>

namespace
{
    constexpr float FloorY=500.0f;
    constexpr float BossStopX=610.0f;
    constexpr float HeroStopX=300.0f;
    constexpr float DashStopX=520.0f-GameConfig::KickStepDistance; // 给新前踏留出空间，踢完仍停在原来的交战位置
    constexpr float ExitX=1250.0f; // 连透明画布和武器都离开镜头后，再结束跑位
    constexpr float BossRunSpeed=240.0f;
    constexpr float EscapeSpeed=360.0f;
    constexpr float HesitateSeconds=1.5f;
    constexpr float LookBackSeconds=0.35f; // BOSS停在中间，向左看一小会
    constexpr float FaceoffSeconds=0.30f; // 主角跑到后，先让双方对峙一下
    constexpr float WindupBeforeDashSeconds=GameConfig::BossCastWindup*0.28f; // 先看见红光，再自动冲到跟前
    constexpr float HeroStepInterval=0.25f;
    constexpr float BossStepInterval=0.28f;
    constexpr float PauseShade=0.62f;
    constexpr float FadeSeconds=0.45f;
    constexpr float StepSeconds=1.0f/120.0f;
    float Smooth(float value){value=std::clamp(value,0.0f,1.0f);return value*value*(3.0f-2.0f*value);}
    void CenterText(const Font& font,const char* text,float y,float size,Color color)
    {
        float width=MeasureTextEx(font,text,size,0).x;
        DrawTextEx(font,text,{std::round((GameConfig::ScreenWidth-width)/2.0f),y},size,0,color);
    }
}
void IntroScene::Load(const char* directory)
{
    heroVisual.Load(directory);
    bossVisual.Load(directory);
    Reset(); // 素材只在应用启动时载入，重新观看只复位演员和计时
}
void IntroScene::Unload(){heroVisual.Unload();bossVisual.Unload();}
void IntroScene::Reset()
{
    hero={-100,FloorY-GameConfig::PlayerHeight,GameConfig::PlayerWidth,GameConfig::PlayerHeight};
    bossFeet={-180,FloorY};bossFacing=1.0f;
    castTime=0;staggerElapsed=0;bossHurtLeft=0;heroStepTime=0;bossStepTime=0;
    staggering=false;strikeConnected=false;kickStartX=0;events={};
    Enter(IntroStage::BossEnter);
    UpdateVisuals(0);
}
void IntroScene::Enter(IntroStage next)
{
    stage=next;stageTime=0.0f;strikeConnected=false;
    if(next==IntroStage::BossEnter || next==IntroStage::BossEscape)
    {
        bossFacing=1.0f;bossVisual.SetMotion(BossMotion::Walk,true);bossStepTime=0;
    }
    if(next==IntroStage::BossTurn)
    {
        bossFacing=-1.0f;bossVisual.SetMotion(BossMotion::Idle,true);
    }
    if(next==IntroStage::Windup)castTime=0;
    if(next==IntroStage::Dash)events.slide=true;
    if(next==IntroStage::Kick)kickStartX=hero.x;
    if(next==IntroStage::AttackOne || next==IntroStage::AttackTwo)attackStartX=hero.x;
    if(next==IntroStage::BossEscape){staggering=false;bossHurtLeft=0;}
}
float IntroScene::GetStaggerTimeLeft() const
{
    return staggering?std::max(0.0f,GameConfig::BossStaggerDuration-staggerElapsed):0.0f;
}
int IntroScene::GetCastFrame() const
{
    if(castTime<GameConfig::BossCastFirstFrame)return 0;
    return 1+static_cast<int>((castTime-GameConfig::BossCastFirstFrame)/GameConfig::BossCastLoopFrame)%3;
}
IntroEvents IntroScene::ConsumeEvents()
{
    IntroEvents result=events;events={};return result;
}
void IntroScene::Update(float deltaTime,bool kickPressed)
{
    if(IsFinished())return;
    if(IsWaiting())
    {
        if(!kickPressed)return; // 不推进任何动作/计时，也不会因等得太久自动继续
        Enter(IntroStage::Kick); // 只接受等待阶段新按下的L，之前的按键不预约
    }
    float remaining=std::clamp(deltaTime,0.0f,0.25f); // 窗口卡顿后不一帧跳过整段演出
    while(remaining>0.000001f && !IsWaiting() && !IsFinished())
    {
        float seconds=std::min(remaining,StepSeconds);
        Step(seconds);
        UpdateVisuals(seconds);
        remaining-=seconds;
    }
}
void IntroScene::Step(float seconds)
{
    float before=stageTime;
    stageTime+=seconds;
    bossHurtLeft=std::max(0.0f,bossHurtLeft-seconds);
    if(staggering)staggerElapsed+=seconds;
    float oldHeroX=hero.x,oldBossX=bossFeet.x;
    switch(stage)
    {
    case IntroStage::BossEnter:
        bossFeet.x=std::min(BossStopX,bossFeet.x+BossRunSpeed*seconds);
        if(bossFeet.x>=BossStopX)Enter(IntroStage::BossTurn);
        break;
    case IntroStage::BossTurn:
        if(stageTime>=LookBackSeconds)Enter(IntroStage::HeroEnter);
        break;
    case IntroStage::HeroEnter:
        hero.x=std::min(HeroStopX,hero.x+GameConfig::RunSpeed*seconds);
        if(hero.x>=HeroStopX)Enter(IntroStage::Faceoff);
        break;
    case IntroStage::Faceoff:
        if(stageTime>=FaceoffSeconds)Enter(IntroStage::Windup);
        break;
    case IntroStage::Windup:
        castTime+=seconds;
        if(stageTime>=WindupBeforeDashSeconds)Enter(IntroStage::Dash);
        break;
    case IntroStage::Dash:
        castTime+=seconds;
        hero.x=HeroStopX+(DashStopX-HeroStopX)*std::min(1.0f,stageTime/GameConfig::DashDuration);
        if(stageTime>=GameConfig::DashDuration){hero.x=DashStopX;Enter(IntroStage::WaitForKick);}
        break;
    case IntroStage::Kick:
        hero.x=kickStartX+KickMotion::GetDistance(stageTime); // 与正式操作共用48像素前踏
        if(!strikeConnected && stageTime>=GameConfig::KickActiveStart)
        {
            strikeConnected=true;staggering=true;staggerElapsed=0;
            bossHurtLeft=GameConfig::BossHurtDuration;bossVisual.SetMotion(BossMotion::Hurt,true);
            events.hit=true; // 演出指定一次踢击直接眩晕，不修改正式200韧性规则
        }
        if(stageTime>=GameConfig::KickDuration)Enter(IntroStage::AttackOne);
        break;
    case IntroStage::AttackOne:
    case IntroStage::AttackTwo:
    {
        bool first=stage==IntroStage::AttackOne;
        float activeStart=first?GameConfig::AttackActiveStart:GameConfig::AttackSlashActiveStart;
        float distance=first?GameConfig::AttackChopStepDistance:GameConfig::AttackSlashStepDistance;
        hero.x=attackStartX+distance*Smooth((stageTime-GameConfig::AttackStepStart)/(GameConfig::AttackStepEnd-GameConfig::AttackStepStart));
        if(before<activeStart && stageTime>=activeStart)
        {
            events.swing=true;events.hit=true;
            bossHurtLeft=GameConfig::BossHurtDuration;bossVisual.SetMotion(BossMotion::Hurt,true);
        }
        if(stageTime>=GameConfig::AttackDuration)Enter(first?IntroStage::AttackTwo:IntroStage::StunHold);
        break;
    }
    case IntroStage::StunHold:
        if(GetStaggerTimeLeft()<=0.0f)Enter(IntroStage::BossEscape);
        break;
    case IntroStage::BossEscape:
        bossFeet.x=std::min(ExitX,bossFeet.x+EscapeSpeed*seconds);
        if(bossFeet.x>=ExitX)Enter(IntroStage::HeroHesitate);
        break;
    case IntroStage::HeroHesitate:
        if(stageTime>=HesitateSeconds)Enter(IntroStage::HeroChase);
        break;
    case IntroStage::HeroChase:
        hero.x=std::min(ExitX,hero.x+EscapeSpeed*seconds);
        if(hero.x>=ExitX)Enter(IntroStage::FadeOut);
        break;
    case IntroStage::FadeOut:
        if(stageTime>=FadeSeconds)Enter(IntroStage::Finished);
        break;
    default:break;
    }
    if(hero.x!=oldHeroX && (stage==IntroStage::HeroEnter || stage==IntroStage::HeroChase))
    {
        heroStepTime+=seconds;
        if(heroStepTime>=HeroStepInterval){heroStepTime-=HeroStepInterval;events.heroStep=true;}
    }
    else heroStepTime=0;
    if(bossFeet.x!=oldBossX)
    {
        bossStepTime+=seconds;
        if(bossStepTime>=BossStepInterval){bossStepTime-=BossStepInterval;events.bossStep=true;}
    }
}
void IntroScene::UpdateVisuals(float seconds)
{
    PlayerVisualState state;state.grounded=true;state.facingDirection=1;state.dashDirection=1;
    state.moving=stage==IntroStage::HeroEnter || stage==IntroStage::HeroChase;
    state.running=state.moving;
    if(stage==IntroStage::Dash)state.dashTimeLeft=std::max(0.0001f,GameConfig::DashDuration-stageTime);
    if(IsWaiting())state.dashTimeLeft=0.0001f; // 暂停保持冲刺末姿势，不能用归零后的stageTime重播第一帧
    if(stage==IntroStage::Kick)state.kickTimeLeft=std::max(0.0001f,GameConfig::KickDuration-stageTime);
    if(stage==IntroStage::AttackOne || stage==IntroStage::AttackTwo)
    {
        state.attacking=true;state.comboStep=stage==IntroStage::AttackOne?1:2;
        state.attackTimeLeft=std::max(0.0001f,GameConfig::AttackDuration-stageTime);
    }
    heroVisual.Update(seconds,state);
    bossVisual.Update(seconds*(stage==IntroStage::BossEnter || stage==IntroStage::BossEscape?1.5f:1.0f));
}
void IntroScene::Draw(const World& world,const Font& font,const KeyPrompts& prompts) const
{
    ClearBackground(SKYBLUE);world.DrawBackground();
    Camera2D camera={{GameConfig::ScreenWidth/2.0f,GameConfig::ScreenHeight/2.0f},{500,300},0,GameConfig::CameraZoom};
    BeginMode2D(camera);
    world.DrawIntroPlatform({-300,FloorY,1700,130});
    if(IsCharging() || IsWaiting() || (stage==IntroStage::Kick && !staggering))
        bossVisual.DrawCast(bossFeet,-1,GetCastFrame(),GetCastFrame()>0);
    else if(staggering && bossHurtLeft<=0)
        bossVisual.DrawStaggered(bossFeet,bossFacing,GetStaggerTimeLeft());
    else bossVisual.Draw(bossFeet,bossFacing);
    heroVisual.Draw(hero);
    EndMode2D();
    DrawRectangle(0,0,GameConfig::ScreenWidth,28,Fade(BLACK,0.65f));
    DrawRectangle(0,GameConfig::ScreenHeight-22,GameConfig::ScreenWidth,22,Fade(BLACK,0.65f));
    if(IsWaiting())
    {
        DrawRectangle(0,0,GameConfig::ScreenWidth,GameConfig::ScreenHeight,Fade(BLACK,PauseShade));
        prompts.DrawCentered(font,GameText::IntroKickTitle,{500,180},48,{255,230,157,255});
        CenterText(font,GameText::IntroKickHint,248,24,RAYWHITE);
        prompts.DrawCentered(font,GameText::IntroReturnTitle,{500,554},24,{210,215,221,255});
    }
    if(stage==IntroStage::FadeOut || IsFinished())
        DrawRectangle(0,0,GameConfig::ScreenWidth,GameConfig::ScreenHeight,Fade(BLACK,IsFinished()?1.0f:std::min(1.0f,stageTime/FadeSeconds)));
    if(!bossVisual.IsReady())CenterText(font,GameText::BossMissingAssets,60,24,RAYWHITE);
}

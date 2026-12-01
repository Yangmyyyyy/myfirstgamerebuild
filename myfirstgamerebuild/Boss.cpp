#include "Boss.h"
#include "World.h"
#include "Collision.h"
#include <algorithm>
#include <cmath>

void Boss::Load(const char* directory){visual.Load(directory);}
void Boss::Unload(){visual.Unload();}
void Boss::Reset(Vector2 spawn)
{
    body={spawn.x,spawn.y,GameConfig::BossBodyWidth,GameConfig::BossBodyHeight};
    health=GameConfig::BossMaxHealth;
    velocityY=0.0f; facing=-1.0f;
    state=BossState::Idle; stateTime=0.0f;
    castCooldown=GameConfig::BossCastCooldown;
    visual.SetMotion(BossMotion::Idle,true); // 重开清法术进度，不重新加载图片
}
void Boss::Update(float deltaTime, const World& world, const Rectangle& player)
{
    if (!IsReady()) return;
    float seconds=std::max(0.0f,deltaTime);
    if (!IsDead())
    {
        const auto& platforms=world.GetPlatforms();
        velocityY+=GameConfig::Gravity*seconds;
        auto result=Collision::MoveY(body,velocityY*seconds,platforms.data(),static_cast<int>(platforms.size()));
        if(result.hit)velocityY=0.0f;
    }
    visual.Update(seconds); // 死亡后仍推进消散动画
    if (IsDead()) return;
    if (state==BossState::Interrupted)
    {
        if (visual.IsFinished()) {state=BossState::Idle;visual.SetMotion(BossMotion::Idle,true);}
        return;
    }
    if (state==BossState::Idle)
    {
        if (visual.GetMotion()==BossMotion::Hurt && !visual.IsFinished()) return;
        visual.SetMotion(BossMotion::Idle);
        castCooldown=std::max(0.0f,castCooldown-seconds);
        float dx=(player.x+player.width/2.0f)-(body.x+body.width/2.0f);
        float feetDifference=std::fabs(player.y+player.height-body.y-body.height);
        if (visual.IsMagicReady() && castCooldown<=0.0f && std::fabs(dx)<=GameConfig::BossCastRange && feetDifference<=140.0f)
        {
            facing=dx<0.0f ? -1.0f : 1.0f; // 开始施法时锁定朝向，手部红星随这一方向翻转
            state=BossState::CastWindup;
            stateTime=0.0f;
        }
        return;
    }
    stateTime+=seconds;
    // 用减去已用阶段时长保留掉帧余量，避免每次切阶段都额外延长一帧。
    if (state==BossState::CastWindup && stateTime>=GameConfig::BossCastWindup)
    {
        stateTime-=GameConfig::BossCastWindup;
        state=BossState::CastRelease; // 从这里开始不再接受踢击打断
    }
    if (state==BossState::CastRelease && stateTime>=4*GameConfig::BossCastReleaseFrame)
    {
        stateTime-=4*GameConfig::BossCastReleaseFrame;
        state=BossState::Spell; // 第8帧播完才生成头顶Spell，不能提前出现
        visual.SetMotion(BossMotion::Idle,true);
    }
    if (state==BossState::Spell && stateTime>=16*GameConfig::BossSpellFrame)
    {
        state=BossState::Idle;
        stateTime=0.0f;
        castCooldown=GameConfig::BossCastCooldown;
    }
}
bool Boss::TryInterruptCast()
{
    if (IsDead() || state!=BossState::CastWindup) return false;
    state=BossState::Interrupted;
    stateTime=0.0f;
    castCooldown=GameConfig::BossCastCooldown;
    visual.SetMotion(BossMotion::Hurt,true); // 播原受击动画，不扣血、不闪白、不生成Spell
    return true;
}
void Boss::TakeDamage(int damage)
{
    if (IsDead()||!IsReady()||damage<=0)return;
    health=std::max(0,health-damage);
    if (IsDead())
    {
        state=BossState::Dead; stateTime=0.0f;
        visual.SetMotion(BossMotion::Death,true); // 死亡优先于施法，清掉尚未出现/正在播放的Spell
    }
    else if (state==BossState::Idle)
        visual.SetMotion(BossMotion::Hurt,true); // 施法中不切受击，普攻不能造成施法中断
}
int Boss::GetCastFrame() const
{
    if (state==BossState::CastRelease)
        return 4+std::min(3,static_cast<int>(stateTime/GameConfig::BossCastReleaseFrame));
    if (stateTime<GameConfig::BossCastFirstFrame)return 0;
    return 1+static_cast<int>((stateTime-GameConfig::BossCastFirstFrame)/GameConfig::BossCastLoopFrame)%3;
}
int Boss::GetSpellFrame() const {return std::min(15,static_cast<int>(stateTime/GameConfig::BossSpellFrame));}
bool Boss::IsRedWarning() const {return state==BossState::CastWindup && GetCastFrame()>0;}
void Boss::Draw() const
{
    if (IsDead()&&visual.IsFinished())return;
    Vector2 feet={body.x+body.width/2.0f,body.y+body.height};
    if (state==BossState::CastWindup || state==BossState::CastRelease)
        visual.DrawCast(feet,facing,GetCastFrame(),IsRedWarning());
    else visual.Draw(feet,facing);
}
void Boss::DrawSpell(const Rectangle& player) const
{
    if (state==BossState::Spell)visual.DrawSpell(player,GetSpellFrame());
    // 当前只接动画跟随；法术伤害和生效范围由下一次玩法约定决定。
}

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
    poise=GameConfig::BossMaxPoise;
    staggerTimeLeft=0.0f;staggerHurtTimeLeft=0.0f;walkStepTime=0.0f;
    audioEvents={};
    velocityY=0.0f;facing=-1.0f;
    state=BossState::Idle;stateTime=0.0f;
    hasSpellHitPlayer=false;
    engaged=false;hasHitPlayer=false;nextAction=BossAction::Melee;
    visual.SetMotion(BossMotion::Idle,true); // 重试清追击、下一招和未结束的法术
}
void Boss::FinishAction()
{
    hasSpellHitPlayer=true; // 本招结束，不能留下可继续结算的法术
    state=BossState::Recovery;
    stateTime=0.0f;
    visual.SetMotion(BossMotion::Idle,true);
}
void Boss::Update(float deltaTime,const World& world,const Rectangle& player)
{
    if(!IsReady())return;
    float seconds=std::max(0.0f,deltaTime);
    staggerHurtTimeLeft=std::max(0.0f,staggerHurtTimeLeft-seconds);
    visual.Update(seconds); // 死亡时仍需推进原消散动画
    if(IsDead())return;
    const auto& platforms=world.GetPlatforms();
    if(!engaged && world.IsBossArena())
    {
        bool insideArena=player.x+player.width>GameConfig::BossArenaLedgeWidth &&
            player.x<world.GetWidth()-GameConfig::BossArenaLedgeWidth;
        bool belowLedge=player.y+player.height>GameConfig::BossArenaLedgeY+24.0f;
        if(insideArena && belowLedge)
        {
            engaged=true;state=BossState::Chase; // 只激活一次，之后没有索敌超时
        }
    }
    if(state==BossState::Idle && visual.GetMotion()==BossMotion::Hurt && visual.IsFinished())visual.SetMotion(BossMotion::Idle);
    float moveX=0.0f;
    float dx=player.x+player.width/2.0f-body.x-body.width/2.0f;
    if(state==BossState::Chase)
    {
        if(visual.GetMotion()!=BossMotion::Hurt || visual.IsFinished())
        {
            if(dx!=0.0f)facing=dx<0.0f?-1.0f:1.0f;
            float feetDifference=std::fabs(player.y+player.height-body.y-body.height);
            bool near=std::fabs(dx)<=GameConfig::BossMeleeDistance;
            if(nextAction==BossAction::Melee && near && feetDifference<=90.0f)
            {
                state=BossState::Melee;stateTime=0.0f;hasHitPlayer=false;
                nextAction=BossAction::Cast; // 这一刀空挥或被弹反，都算用过，下次轮到法术
                visual.SetMotion(BossMotion::Attack,true);
            }
            else if(nextAction==BossAction::Cast && visual.IsMagicReady() && std::fabs(dx)<=GameConfig::BossCastRange)
            {
                state=BossState::CastWindup;stateTime=0.0f;
                nextAction=BossAction::Melee; // 被踢断也消耗本次施法，不连续重复施法
                visual.SetMotion(BossMotion::Idle,true);
            }
            else if(std::fabs(dx)>4.0f)
                moveX=facing*GameConfig::BossChaseSpeed*seconds;
        }
    }
    else if(state==BossState::Staggered)
    {
        staggerTimeLeft=std::max(0.0f,staggerTimeLeft-seconds); // 受击照常走时，不重新延长2秒
        if(staggerTimeLeft<=0.0f)
        {
            poise=GameConfig::BossMaxPoise; // 眩晕结束恢复完整韧性，再继续下一招
            staggerHurtTimeLeft=0.0f;
            FinishAction();
        }
    }
    else if(state==BossState::Melee)
    {
        float previousTime=stateTime;
        stateTime+=seconds;
        if(previousTime<GameConfig::BossMeleeActiveStart && stateTime>=GameConfig::BossMeleeActiveStart)
            audioEvents.swing=true; // 跨进挥刀生效时响一次，不在亮蓝光时提前响
        if(stateTime>=GameConfig::BossMeleeDuration)FinishAction();
    }
    else if(state==BossState::CastWindup || state==BossState::CastRelease || state==BossState::Spell)
    {
        stateTime+=seconds;
        if(state==BossState::CastWindup && stateTime>=GameConfig::BossCastWindup)
        {
            stateTime-=GameConfig::BossCastWindup;state=BossState::CastRelease;
        }
        if(state==BossState::CastRelease && stateTime>=4*GameConfig::BossCastReleaseFrame)
        {
            stateTime-=4*GameConfig::BossCastReleaseFrame;state=BossState::Spell;
            hasSpellHitPlayer=false; // 每次真正生成新法术，才重新允许一次命中
            audioEvents.spell=true; // Spell真正出现时触发一次法术声音
            visual.SetMotion(BossMotion::Idle,true); // 第8帧完整播完才生成Spell
        }
        if(state==BossState::Spell && stateTime>=16*GameConfig::BossSpellFrame)FinishAction();
    }
    else if(state==BossState::Recovery)
    {
        stateTime+=seconds;
        if(stateTime>=GameConfig::BossActionRecovery){state=BossState::Chase;stateTime=0.0f;}
    }
    else if(state==BossState::Interrupted && visual.IsFinished())FinishAction();
    // 动作中停步，空闲时追击；横向位移仍通过平台碰撞，不能穿两侧高墙。
    float oldX=body.x;
    Collision::MoveX(body,moveX,platforms.data(),static_cast<int>(platforms.size()));
    body.x=std::clamp(body.x,0.0f,world.GetWidth()-body.width);
    if(state==BossState::Chase && (visual.GetMotion()!=BossMotion::Hurt || visual.IsFinished()))
        visual.SetMotion(body.x!=oldX?BossMotion::Walk:BossMotion::Idle);
    if(state==BossState::Chase && body.x!=oldX)
    {
        walkStepTime+=seconds;
        if(walkStepTime>=GameConfig::BossWalkStepInterval)
        {
            walkStepTime=std::fmod(walkStepTime,GameConfig::BossWalkStepInterval);
            audioEvents.step=true; // 实际走动才有脚步，贴墙空走不会响
        }
    }
    else walkStepTime=0.0f;
    velocityY+=GameConfig::Gravity*seconds;
    auto vertical=Collision::MoveY(body,velocityY*seconds,platforms.data(),static_cast<int>(platforms.size()));
    if(vertical.hit)velocityY=0.0f;
}
void Boss::ApplyPoiseDamage(int damage)
{
    poise=std::max(0,poise-damage);
    audioEvents.hurt=true;
    hasHitPlayer=true; // 打断或破防立即关闭这刀的后续结算
    stateTime=0.0f;
    if(poise==0)
    {
        state=BossState::Staggered;
        staggerTimeLeft=GameConfig::BossStaggerDuration;
        staggerHurtTimeLeft=0.0f;
        visual.SetMotion(BossMotion::Idle,true); // 完整眩晕改由指定12帧绘制
    }
    else
    {
        state=BossState::Interrupted;
        visual.SetMotion(BossMotion::Hurt,true); // 还有韧性时，仅短暂受击打断
    }
}
bool Boss::TryInterruptCast()
{
    if(IsDead() || state!=BossState::CastWindup)return false;
    ApplyPoiseDamage(GameConfig::KickPoiseDamage); // 只有踢断施法前摇成功才扣韧性
    return true;
}
void Boss::OnParried()
{
    if(!IsMeleeActive())return;
    ApplyPoiseDamage(GameConfig::ParryPoiseDamage); // 与小怪共用当前弹反削韧100
}
BossAudioEvents Boss::ConsumeAudioEvents()
{
    BossAudioEvents result=audioEvents; // 先复制本轮已经发生的声音事件
    audioEvents={}; // 再清空，下次取不会重复
    return result;
}
void Boss::TakeDamage(int damage)
{
    if(IsDead()||!IsReady()||damage<=0)return;
    health=std::max(0,health-damage);
    if(IsDead())
    {
        state=BossState::Dead;stateTime=0.0f;hasHitPlayer=true;hasSpellHitPlayer=true;
        staggerTimeLeft=0.0f;staggerHurtTimeLeft=0.0f;
        audioEvents={};audioEvents.death=true; // 致命伤只响死亡，不再补这一帧的挥刀/受击声
        visual.SetMotion(BossMotion::Death,true); // 死亡立即取消刀框及Spell
    }
    else
    {
        audioEvents.hurt=true; // 每次实际扣血响一次，即使施法中不打断动作
        if(state==BossState::Staggered)
        {
            staggerHurtTimeLeft=GameConfig::BossHurtDuration;
            visual.SetMotion(BossMotion::Hurt,true); // 眩晕中挨打插播受击，不刷新眩晕时间
        }
        else if(state==BossState::Idle || state==BossState::Chase)
            visual.SetMotion(BossMotion::Hurt,true);
    }
}
bool Boss::IsMeleeActive() const
{
    return !IsDead() && state==BossState::Melee && stateTime>=GameConfig::BossMeleeActiveStart &&
        stateTime<GameConfig::BossMeleeActiveEnd;
}
bool Boss::IsSpellActive() const
{
    return !IsDead() && state==BossState::Spell && stateTime>=GameConfig::BossSpellActiveStart &&
        stateTime<GameConfig::BossSpellActiveEnd;
}
Rectangle Boss::GetSpellAttackBox(const Rectangle& player) const
{
    float centerX=player.x+player.width/2.0f;
    float footY=player.y+player.height;
    return {centerX+GameConfig::BossSpellHitOffsetX-GameConfig::BossSpellHitWidth/2.0f,
        footY-GameConfig::BossSpellHitHeight,GameConfig::BossSpellHitWidth,GameConfig::BossSpellHitHeight};
    // 图片和判定都跟随本帧角色脚底；范围只包含柱体主体，不包含装饰光圈。
}
Rectangle Boss::GetAttackBox() const
{
    Rectangle box={body.x+body.width/2.0f,body.y+body.height*0.35f,GameConfig::BossMeleeReach+body.width/2.0f,body.height*0.65f}; // 包含身体前半，贴身重叠也能命中
    if(facing<0.0f)box.x=body.x-GameConfig::BossMeleeReach; // 左右都从身体中心向前覆盖，包含贴身范围
    return box;
}
int Boss::GetMeleeFrame() const
{
    float progress=stateTime/GameConfig::BossMeleeDuration,frameEnd=0.0f;
    for(int i=0;i<10;++i){frameEnd+=GameConfig::BossMeleeFrameWeights[i];if(progress<frameEnd)return i;}
    return 9;
}
int Boss::GetCastFrame() const
{
    if(state==BossState::CastRelease)return 4+std::min(3,static_cast<int>(stateTime/GameConfig::BossCastReleaseFrame));
    if(stateTime<GameConfig::BossCastFirstFrame)return 0;
    return 1+static_cast<int>((stateTime-GameConfig::BossCastFirstFrame)/GameConfig::BossCastLoopFrame)%3;
}
int Boss::GetSpellFrame() const{return std::min(15,static_cast<int>(stateTime/GameConfig::BossSpellFrame));}
bool Boss::IsRedWarning() const{return state==BossState::CastWindup && GetCastFrame()>0;}
bool Boss::IsBlueWarning() const
{
    return state==BossState::Melee && stateTime>=GameConfig::BossMeleeWarningStart && stateTime<GameConfig::BossMeleeActiveStart;
}
void Boss::Draw() const
{
    if(IsDead()&&visual.IsFinished())return;
    Vector2 feet={body.x+body.width/2.0f,body.y+body.height};
    if(state==BossState::Staggered && staggerHurtTimeLeft<=0.0f)
        visual.DrawStaggered(feet,facing,staggerTimeLeft);
    else if(state==BossState::Melee)visual.DrawMelee(feet,facing,GetMeleeFrame(),IsBlueWarning());
    else if(state==BossState::CastWindup || state==BossState::CastRelease)
        visual.DrawCast(feet,facing,GetCastFrame(),IsRedWarning());
    else visual.Draw(feet,facing);
}
void Boss::DrawSpell(const Rectangle& player) const
{
    if(state==BossState::Spell)visual.DrawSpell(player,GetSpellFrame());
    // Combat使用同一个本帧玩家位置求判定框，不让显示与伤害错开一帧。
}

// 重做Day14日末复习：HP500与Poise200分开，普攻扣HP，成功弹反/踢断各削韧100。
// engaged记住玩家已跳进入口低地；持续追击。nextAction在开招时切换，保证一刀一法。
// 被打断也消耗该招；不反复重试同一招。韧性归零锁行动2秒，结束恢复200，随后继续下一招。
// 眩晕中受击只插播0.27秒原Hurt，staggerTimeLeft照常走，不从2秒重新开始。
// Spell只有生成时才清hasSpellHitPlayer；本发和近战hasHitPlayer是两份独立记录。
// 死亡优先取消旧刀框/法术及声音事件；Reset恢复血量/韧性/初始招式，资源不重复加载。
// ConsumeAudioEvents先复制再清空，表示一次事件已取走，不是自动判断动作的魔法函数。

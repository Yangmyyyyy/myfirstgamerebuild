#include "Combat.h"
#include "Player.h"
#include "Enemy.h"
#include "Boss.h"
#include "GameConfig.h"
#include <algorithm> // std::clamp限制踏步进度

void Combat::UpdateTimers(float deltaTime)
{
    if (attackTimeLeft > 0)
    {
        attackTimeLeft -= deltaTime; // 正在攻击时，减少剩余时间

        if (attackTimeLeft <= 0)
        {
            if (attackQueued && comboStep < 3)
            {
                comboStep += 1; // 当前段数加1：第一段接第二段，第二段接第三段
                attackTimeLeft = GameConfig::AttackDuration; // 为新的一段重新设置攻击时间
                attackQueued = false; // 这次预约已经用掉，下一次接招需要再次按J
                hitEnemies.clear(); // 新的一段可以重新对敌人造成一次伤害
                hasHitBoss = false; // 新段也重新允许命中BOSS
                swingSoundPlayed = false; // 新的一刀也有一次自己的挥剑声
            }
            else
            {
                Cancel(); // 没有预约，或者第三段已经结束，就清理本轮连击
            }
        }
    }
}

void Combat::TryStart(bool pressed, bool playerAlive, float dashTimeLeft, float facingDirection)
{
    if (pressed && playerAlive && dashTimeLeft <= 0 && attackTimeLeft <= 0)
    {
        attackTimeLeft = GameConfig::AttackDuration;
        attackDirection = facingDirection; // 发动瞬间锁方向
        hitEnemies.clear(); // 新的一剑开始，重新允许命中一次
        hasHitBoss = false;
        swingSoundPlayed = false;
        comboStep = 1;        // 发动第一段；只有Cancel才把段数清成0
        attackQueued = false; // 清除下一段攻击的预约
    swingSoundPlayed = false; // 取消后不残留待播放的挥剑声
    }
    else if (pressed && playerAlive && dashTimeLeft <= 0 &&
        IsAttacking() && comboStep < 3)
    {
        attackQueued = true; // 正在攻击时再次按J，记住要接下一段
    }
}
void Combat::Cancel()
{
    parryImpacts.clear(); // 取消/重开/切图不保留上一帧尚未取走的表现通知
    hitEnemies.clear(); // 取消、死亡、重开或切图后不残留本段命中名单
    hasHitBoss = false;
    attackTimeLeft = 0.0f; // 清除攻击剩余时间
    comboStep = 0;         // 清除当前攻击段数
    attackQueued = false; // 清除下一段攻击的预约
    swingSoundPlayed = false; // 取消后不残留待播放的挥剑声
}
bool Combat::IsAttacking() const { return attackTimeLeft > 0; }
bool Combat::ConsumeParryImpact(ParryImpact& impact)
{
    if (parryImpacts.empty()) return false; // 没有成功接触，就不能产生火花
    impact = parryImpacts.back(); // 把这次位置交给调用者
    parryImpacts.pop_back(); // 取走后删除，避免同一次弹反每帧重播
    return true;
}
bool Combat::ConsumeSwingStarted()
{
    if (!IsAttackActive() || swingSoundPlayed) return false;
    swingSoundPlayed = true; // 先记住已经报告过，后续帧不重复响
    return true;
}
float Combat::GetTimeLeft() const { return attackTimeLeft; }
int Combat::GetComboStep() const
{
    return comboStep; // 返回Combat保存的当前攻击段数
}
float Combat::GetAttackMoveX(float deltaTime) const
{
    if (!IsAttacking() || deltaTime <= 0.0f) return 0.0f; // 不攻击/没有经过时间，就没有前踏

    float distance = GameConfig::AttackChopStepDistance;
    if (comboStep == 2) distance = GameConfig::AttackSlashStepDistance;
    else if (comboStep == 3) distance = GameConfig::AttackThrustStepDistance;

    float elapsed = GameConfig::AttackDuration - attackTimeLeft; // 本段攻击已经进行多久
    float duration = GameConfig::AttackStepEnd - GameConfig::AttackStepStart;
    if (duration <= 0.0f) return 0.0f; // 配置区间无效时不移动，避免除以0

    float current = std::clamp((elapsed - GameConfig::AttackStepStart) / duration, 0.0f, 1.0f);
    float previous = std::clamp((elapsed - deltaTime - GameConfig::AttackStepStart) / duration, 0.0f, 1.0f);
    // 平滑曲线：起步和停步速度接近0，中段较快，避免匀速滑着走。
    float currentDistance = current * current * (3.0f - 2.0f * current);
    float previousDistance = previous * previous * (3.0f - 2.0f * previous);
    return attackDirection * distance * (currentDistance - previousDistance); // 只返回本帧增量，不重复加总距离
}

bool Combat::IsAttackActive() const
{
    if (!IsAttacking())
    {
        return false; // 根本没在攻击，当然不能造成攻击伤害
    }

    float elapsed = GameConfig::AttackDuration - attackTimeLeft; // 总时长减剩余时间，得到已经攻击多久

    float activeStart = GameConfig::AttackActiveStart; // 第一段仍用你已经确认的竖劈窗口
    float activeEnd = GameConfig::AttackActiveEnd;
    if (comboStep == 2)
    {
        activeStart = GameConfig::AttackSlashActiveStart; // 第二段匹配横劈出剑
        activeEnd = GameConfig::AttackSlashActiveEnd;
    }
    else if (comboStep == 3)
    {
        activeStart = GameConfig::AttackThrustActiveStart; // 第三段匹配下蹲横扫（Thrust为保留的历史变量名）
        activeEnd = GameConfig::AttackThrustActiveEnd;
    }
    bool reachedStart = elapsed >= activeStart; // 比较产生true/false
    bool beforeEnd = elapsed < activeEnd;

    return reachedStart && beforeEnd; // 两个条件都成立，才返回true
}

Rectangle Combat::GetAttackBox(const Rectangle& player) const
{
    // 向右时从身体左边开始：覆盖身体本身，再向面前延伸AttackReach。
    Rectangle box = { player.x, player.y, player.width + GameConfig::AttackReach, player.height };
    if (attackDirection < 0)
    {
        box.x = player.x - GameConfig::AttackReach; // 向左延伸，右边仍保留到身体右边
    }
    return box; // 绘制调试框和实际扣血共用；贴身敌人不再落进身体内部的空档
}

void Combat::DrawAttackBox(const Player& player) const
{
    if (IsAttackActive() && !player.IsDead() && player.GetDashTimeLeft() <= 0)
    {
        Rectangle box = GetAttackBox(player.GetBounds());
        DrawRectangleRec(box, Fade(ORANGE, 0.35f));
        DrawRectangleLinesEx(box, 2.0f, ORANGE);
    }
}

bool Combat::ResolvePlayerAttack(const Player& player, Enemy& enemy)
{
    if (!IsAttackActive() || player.IsDead() ||
        player.GetDashTimeLeft() > 0 || enemy.GetHealth() <= 0)
    {
        return false; // 当前不能造成伤害，直接结束本次函数调用
    }

    if (std::find(hitEnemies.begin(), hitEnemies.end(), &enemy) != hitEnemies.end())
        return false; // 这一段已经伤过这个敌人，其他敌人仍可各受伤一次

    Rectangle box = GetAttackBox(player.GetBounds());
    // 根据玩家最新位置和本次锁定方向，计算攻击框

    if (CheckCollisionRecs(box, enemy.GetBounds()))
    {
        int beforeHealth = enemy.GetHealth();
        enemy.TakeDamage(GameConfig::PlayerAttackDamage);
        // 攻击框碰到敌人，扣除配置中的伤害

        hitEnemies.push_back(&enemy); // 记住本次命中的是谁；同一段后续帧不再伤它
        return enemy.GetHealth() < beforeHealth; // 真的减少血量，才报告受击
    }
    return false;
}
bool Combat::ResolvePlayerAttack(const Player& player,Boss& boss)
{
    if(!IsAttackActive()||hasHitBoss||player.IsDead()||player.GetDashTimeLeft()>0||
        !boss.IsReady()||boss.IsDead())return false;
    if(!CheckCollisionRecs(GetAttackBox(player.GetBounds()),boss.GetBounds()))return false;
    int before=boss.GetHealth();
    boss.TakeDamage(GameConfig::PlayerAttackDamage);
    hasHitBoss=true; // 实际碰到才记住，没打中时后续生效帧仍可继续检查
    return boss.GetHealth()<before; // 只在真实扣血时通知播放武器命中声
}
bool Combat::ResolvePlayerKick(Player& player, Boss& boss)
{
    if (player.IsDead() || !player.IsKickActive() || player.HasKickConnected() ||
        !boss.IsReady() || boss.IsDead()) return false;
    if (!CheckCollisionRecs(player.GetKickBox(), boss.GetBounds())) return false;
    player.MarkKickConnected(); // 踢到身体才消耗本次接触机会，空踢不能远程打断
    return boss.TryInterruptCast(); // BOSS自己检查是否仍在第1～4帧前摇
}
bool Combat::ResolveBossSpell(Player& player, Boss& boss)
{
    if(player.IsDead() || !boss.IsSpellActive() || boss.HasSpellHitPlayer())return false;
    Rectangle spellBox=boss.GetSpellAttackBox(player.GetBounds());
    if(!CheckCollisionRecs(spellBox,player.GetBounds()))return false;
    int beforeHealth=player.GetHealth();
    player.TakeDamage(GameConfig::BossSpellDamage); // 复用冲刺无敌与受伤冷却，K不能挡红光法术
    boss.MarkSpellPlayerHit(); // 无敌挡住也算躲过本次，不在无敌结束后同一法术补扣血
    return player.GetHealth()<beforeHealth; // 只有真的扣血，main才播放玩家受伤声
}
bool Combat::ResolveBossAttack(Player& player, Boss& boss)
{
    if(player.IsDead()||!boss.IsMeleeActive()||boss.HasHitPlayer())return false;
    Rectangle attackBox=boss.GetAttackBox();
    if(!CheckCollisionRecs(attackBox,player.GetBounds()))return false;
    int before=player.GetHealth();
    if(player.IsParrying())
    {
        const Rectangle& body=player.GetBounds();
        const Rectangle& enemyBody=boss.GetBounds();
        float direction=enemyBody.x+enemyBody.width/2>=body.x+body.width/2?1.0f:-1.0f;
        float x=direction>0?std::min(body.x+body.width,attackBox.x+attackBox.width):std::max(body.x,attackBox.x);
        float top=std::max(body.y,attackBox.y),bottom=std::min(body.y+body.height,attackBox.y+attackBox.height);
        parryImpacts.push_back({{x,top+(bottom-top)*.2f},direction});
        boss.OnParried(); // 普通砍击可弹反；没有把红光施法接进这个分支
    }
    else player.TakeDamage(GameConfig::BossMeleeDamage);
    boss.MarkPlayerHit(); // 无敌挡住伤害也消耗本刀接触，避免结束无敌后同刀补扣血
    return player.GetHealth()<before;
}
bool Combat::ResolveEnemyAttack(Player& player, Enemy& enemy)
{
    if (player.IsDead() || !enemy.IsAttackActive() || enemy.HasHitPlayer())
    {
        return false; // 玩家已死、敌人不在生效阶段，或者这刀已经命中过，就不再检查
    }

    int beforeHealth = player.GetHealth();
    Rectangle attackBox = enemy.GetAttackBox(); // 取得敌人这一刀的攻击范围

    if (CheckCollisionRecs(attackBox, player.GetBounds())) // 先确认敌人攻击真正接触玩家
    {
        if (player.IsParrying())
        {
            enemy.OnParried(); // 通知这个敌人：你的这一刀被弹反了
            const Rectangle& body = player.GetBounds();
            const Rectangle& enemyBody = enemy.GetBounds();
            float direction = enemyBody.x+enemyBody.width/2 >= body.x+body.width/2 ? 1.0f : -1.0f;
            float x = direction > 0 ? std::min(body.x+body.width,attackBox.x+attackBox.width)
                                     : std::max(body.x,attackBox.x); // 选择靠近武器一侧的实际重叠边缘
            float top = std::max(body.y,attackBox.y);
            float bottom = std::min(body.y+body.height,attackBox.y+attackBox.height);
            parryImpacts.push_back({{x,top+(bottom-top)*0.2f},direction}); // 接触当帧通知，不与破防奖励绑定
            TraceLog(LOG_INFO, "PARRY SUCCESS"); // 保留成功日志
        }
        else
        {
            player.TakeDamage(GameConfig::EnemyAttackDamage); // 没在弹反，按原规则尝试扣血
        }

        enemy.MarkPlayerHit(); // 两种情况都算这一刀已结算，避免后续帧重复触发
        return player.GetHealth() < beforeHealth; // 弹反/冲刺无敌/冷却挡住伤害时返回false
    }
    return false;
}

// Day08 日末复盘：每次新攻击重置hasHitEnemy，真正命中后设true，不能每帧清零。
// return;只结束当前void函数，不退出整个游戏；未攻击/已命中/死亡/冲刺时提前返回。
// Cancel清攻击计时；只有成功发动Dash才调用，冷却中按C不会取消；死亡和R也显式清理。
// 历史Day08：当时还有身体接触伤害；Day12已删除该入口，当前仅挥刀攻击框结算。
// 历史Day08待学项：生效窗口/连击/基础AI/弹反现已逐步接入；以各功能最新注释为准。

// 重做Day11复盘（2026-11-26）：用户按提示亲写攻击生效窗口和三连击预约。
// IsAttacking只问“攻击是否还没结束”；IsAttackActive进一步问“现在能否造成伤害”。
// elapsed >= start会当场比较并产生bool，不是函数；&&要求开始已到且结束未到。
// TryStart第一次按J设comboStep=1；else if处理第二次按键，避免首次同时预约。
// UpdateTimers先减时间，段结束且有预约才+1；清预约、重开时间、重置本段命中记录。
// Cancel清时间/段数/预约，和仅减deltaTime不同；冲刺、死亡、重开也清连击。
// 第三段当前显示原版下蹲横扫。AttackThrust是历史名称，不能据此认定外观是突刺。
// GetAttackMoveX由助手代写：地面前踏12/18/28像素，返回本帧增量；数学按用户意愿待学。

// Day12最终：身体接触伤害已删除；玩家挥剑与敌人主动挥刀都有独立接触结算。

// 重做Day12复盘（2026-11-29至30）：先确认有效刀框接触，再按弹反/受伤分支二选一。
// 窗口内接触只报PARRY SUCCESS而不调用TakeDamage；没在窗口就沿用原无敌/冷却伤害规则。
// 两个分支后都MarkPlayerHit，防同一刀跨帧重复结算；未接触不会凭空弹反成功。
// 当前防御接触范围用玩家身体矩形，没有独立盾框/面向限制；韧性、破防、处决尚未实现。
// 旧IsParryWindow仍保留为未使用查询；不能再把当前K发动解释成必须先亮蓝光。

// 重做Day14日末复习：这里负责真正接触和伤害，绘制动作不等于已经命中。
// 蓝光近战：敌人存活/有效刀框/本刀未结算，再查刀框与玩家身体是否相交，最后查IsParrying。
// 无独立盾牌矩形和玩家防御面向限制；盾沿坐标只安排火花位置，不参与成功判定。
// 红光法术不走弹反分支；第8～12帧碰到身体时尝试20伤害，C无敌/受伤冷却仍有效。
// 近战10和法术20各自只结算一次；无敌免伤也消耗这一发接触，不在保护结束后补扣。
// L只有实际踢中且BOSS仍处于施法前摇才打断/削韧100；普通攻击只扣HP，不削韧。
// 用户反馈非正面弹反奇怪，明日先复现面向/范围/计时，不把现状当作手感验收完成。

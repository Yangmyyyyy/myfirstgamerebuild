#include "Combat.h"
#include "Player.h"
#include "Enemy.h"
#include "Boss.h"
#include "GameConfig.h"
#include <algorithm> // std::clamp限制踏步进度

namespace
{
float HitDirection(const Rectangle& attacker, const Rectangle& target, float fallback)
{
    float dx = (target.x + target.width / 2.0f) - (attacker.x + attacker.width / 2.0f);
    if (dx < 0.0f)
        return -1.0f;
    if (dx > 0.0f)
        return 1.0f;
    return fallback; // 中心重合时，使用本次锁定的攻击方向
}
} // namespace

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
        comboStep = 1; // 发动第一段；只有Cancel才把段数清成0
        attackQueued = false; // 清除下一段攻击的预约
    }
    else if (pressed && playerAlive && dashTimeLeft <= 0 && IsAttacking() && comboStep < 3)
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
    comboStep = 0; // 清除当前攻击段数
    attackQueued = false; // 清除下一段攻击的预约
    swingSoundPlayed = false; // 取消后不残留待播放的挥剑声
}
bool Combat::IsAttacking() const
{
    return attackTimeLeft > 0;
}
bool Combat::ConsumeParryImpact(ParryImpact& impact)
{
    if (parryImpacts.empty())
        return false; // 没有成功接触，就不能产生火花
    impact = parryImpacts.back(); // 把这次位置交给调用者
    parryImpacts.pop_back(); // 取走后删除，避免同一次弹反每帧重播
    return true;
}
bool Combat::ConsumeSwingStarted()
{
    if (!IsAttackActive() || swingSoundPlayed)
        return false;
    swingSoundPlayed = true; // 先记住已经报告过，后续帧不重复响
    return true;
}
float Combat::GetTimeLeft() const
{
    return attackTimeLeft;
}
int Combat::GetComboStep() const
{
    return comboStep; // 返回Combat保存的当前攻击段数
}
float Combat::GetAttackMoveX(float deltaTime) const
{
    if (!IsAttacking() || deltaTime <= 0.0f)
        return 0.0f; // 不攻击/没有经过时间，就没有前踏

    float distance = GameConfig::AttackChopStepDistance;
    if (comboStep == 2)
        distance = GameConfig::AttackSlashStepDistance;
    else if (comboStep == 3)
        distance = GameConfig::AttackThrustStepDistance;

    float elapsed = GameConfig::AttackDuration - attackTimeLeft; // 本段攻击已经进行多久
    float duration = GameConfig::AttackStepEnd - GameConfig::AttackStepStart;
    if (duration <= 0.0f)
        return 0.0f; // 配置区间无效时不移动，避免除以0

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
    Rectangle box = {player.x, player.y, player.width + GameConfig::AttackReach, player.height};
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
    if (!IsAttackActive() || player.IsCarrying() || player.IsDead() || player.GetDashTimeLeft() > 0 || enemy.IsDead() || enemy.IsCarried())
    {
        return false; // 当前不能造成伤害，直接结束本次函数调用
    }

    if (std::find(hitEnemies.begin(), hitEnemies.end(), &enemy) != hitEnemies.end())
        return false; // 这一段已经伤过这个敌人，其他敌人仍可各受伤一次

    Rectangle box = GetAttackBox(player.GetBounds());
    // 根据玩家最新位置和本次锁定方向，计算攻击框

    if (CheckCollisionRecs(box, enemy.GetBounds()))
    {
        bool accepted = enemy.TakePoiseDamage(GameConfig::PlayerAttackPoiseDamage,
                                              HitDirection(player.GetBounds(), enemy.GetBounds(), attackDirection));
        // 攻击框碰到小怪，只扣配置中的韧性，不存在普通小怪HP

        hitEnemies.push_back(&enemy); // 记住本次命中的是谁；同一段后续帧不再伤它
        return accepted; // 小怪没有HP，接收到一次剑击就播放原命中声
    }
    return false;
}
bool Combat::ResolvePlayerAttack(const Player& player, Boss& boss)
{
    if (!IsAttackActive() || hasHitBoss || player.IsCarrying() || player.IsDead() || player.GetDashTimeLeft() > 0 || !boss.IsReady() ||
        boss.IsDead())
        return false;
    if (!CheckCollisionRecs(GetAttackBox(player.GetBounds()), boss.GetBounds()))
        return false;
    int before = boss.GetHealth();
    boss.TakeDamage(GameConfig::PlayerAttackDamage);
    hasHitBoss = true; // 实际碰到才记住，没打中时后续生效帧仍可继续检查
    return boss.GetHealth() < before; // 只在真实扣血时通知播放武器命中声
}
bool Combat::ResolvePlayerKick(Player& player, Enemy& enemy)
{
    if (player.IsCarrying() || player.IsDead() || !player.IsKickActive() || player.HasKickConnected() ||
        !enemy.IsStaggered() || enemy.IsCarried())
        return false;
    if (!CheckCollisionRecs(player.GetKickBox(), enemy.GetBounds()))
        return false;
    float direction = player.GetKickDirection();
    enemy.Launch({direction * GameConfig::EnemyKickSpeed, -GameConfig::EnemyKickLift});
    player.MarkKickConnected(); // 同一脚最多踢飞一只，不每帧重设初速度
    return true;
}
bool Combat::ResolvePlayerKick(Player& player, Boss& boss)
{
    if (player.IsCarrying() || player.IsDead() || !player.IsKickActive() || player.HasKickConnected() || !boss.IsReady() || boss.IsDead())
        return false;
    if (!CheckCollisionRecs(player.GetKickBox(), boss.GetBounds()))
        return false;
    player.MarkKickConnected(); // 踢到身体才消耗本次接触机会，空踢不能远程打断
    return boss.TryInterruptCast(); // BOSS自己检查是否仍在第1～4帧前摇
}
bool Combat::ResolveBossSpell(Player& player, Boss& boss)
{
    if (player.IsDead() || !boss.IsSpellActive() || boss.HasSpellHitPlayer())
        return false;
    Rectangle spellBox = boss.GetSpellAttackBox(player.GetBounds());
    if (!CheckCollisionRecs(spellBox, player.GetBounds()))
        return false;
    int beforeHealth = player.GetHealth();
    player.TakeDamage(GameConfig::BossSpellDamage,
                      HitDirection(boss.GetBounds(), player.GetBounds(),
                                   -player.GetFacingDirection())); // 复用冲刺无敌与受伤冷却，K不能挡红光法术
    boss.MarkSpellPlayerHit(); // 无敌挡住也算躲过本次，不在无敌结束后同一法术补扣血
    return player.GetHealth() < beforeHealth; // 只有真的扣血，main才播放玩家受伤声
}
bool Combat::ResolveBossAttack(Player& player, Boss& boss)
{
    if (player.IsDead() || !boss.IsMeleeActive() || boss.HasHitPlayer())
        return false;
    Rectangle attackBox = boss.GetAttackBox();
    if (!CheckCollisionRecs(attackBox, player.GetBounds()))
        return false;
    int before = player.GetHealth();
    if (player.IsParrying())
    {
        const Rectangle& body = player.GetBounds();
        const Rectangle& enemyBody = boss.GetBounds();
        float direction = enemyBody.x + enemyBody.width / 2 >= body.x + body.width / 2 ? 1.0f : -1.0f;
        float x = direction > 0 ? std::min(body.x + body.width, attackBox.x + attackBox.width)
                                : std::max(body.x, attackBox.x);
        float top = std::max(body.y, attackBox.y),
              bottom = std::min(body.y + body.height, attackBox.y + attackBox.height);
        parryImpacts.push_back({{x, top + (bottom - top) * .2f}, direction});
        boss.OnParried(); // 普通砍击可弹反；没有把红光施法接进这个分支
    }
    else
        player.TakeDamage(GameConfig::BossMeleeDamage,
                          HitDirection(boss.GetBounds(), player.GetBounds(), -player.GetFacingDirection()));
    boss.MarkPlayerHit(); // 无敌挡住伤害也消耗本刀接触，避免结束无敌后同刀补扣血
    return player.GetHealth() < before;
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
            float direction = enemyBody.x + enemyBody.width / 2 >= body.x + body.width / 2 ? 1.0f : -1.0f;
            float x = direction > 0 ? std::min(body.x + body.width, attackBox.x + attackBox.width)
                                    : std::max(body.x, attackBox.x); // 选择靠近武器一侧的实际重叠边缘
            float top = std::max(body.y, attackBox.y);
            float bottom = std::min(body.y + body.height, attackBox.y + attackBox.height);
            parryImpacts.push_back({{x, top + (bottom - top) * 0.2f}, direction}); // 接触当帧通知，不与破防奖励绑定
            TraceLog(LOG_INFO, "PARRY SUCCESS"); // 保留成功日志
        }
        else
        {
            player.TakeDamage(GameConfig::EnemyAttackDamage,
                              HitDirection(enemy.GetBounds(), player.GetBounds(),
                                           -player.GetFacingDirection())); // 没在弹反，按原规则尝试扣血
        }

        enemy.MarkPlayerHit(); // 两种情况都算这一刀已结算，避免后续帧重复触发
        return player.GetHealth() < beforeHealth; // 弹反/冲刺无敌/冷却挡住伤害时返回false
    }
    return false;
}

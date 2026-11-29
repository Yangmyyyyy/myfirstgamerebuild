#include "Combat.h"
#include "Player.h"
#include "Enemy.h"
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
                hasHitEnemy = false; // 新的一段可以重新对敌人造成一次伤害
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
        hasHitEnemy = false; // 新的一剑开始，重新允许命中一次
        comboStep = 1;        // 发动第一段；只有Cancel才把段数清成0
        attackQueued = false; // 清除下一段攻击的预约
    }
    else if (pressed && playerAlive && dashTimeLeft <= 0 &&
        IsAttacking() && comboStep < 3)
    {
        attackQueued = true; // 正在攻击时再次按J，记住要接下一段
    }
}
void Combat::Cancel()
{
    attackTimeLeft = 0.0f; // 清除攻击剩余时间
    comboStep = 0;         // 清除当前攻击段数
    attackQueued = false; // 清除下一段攻击的预约
}
bool Combat::IsAttacking() const { return attackTimeLeft > 0; }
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
        activeStart = GameConfig::AttackThrustActiveStart; // 第三段匹配突刺伸剑
        activeEnd = GameConfig::AttackThrustActiveEnd;
    }
    bool reachedStart = elapsed >= activeStart; // 比较产生true/false
    bool beforeEnd = elapsed < activeEnd;

    return reachedStart && beforeEnd; // 两个条件都成立，才返回true
}

Rectangle Combat::GetAttackBox(const Rectangle& player) const
{
    Rectangle box = { player.x + player.width, player.y, GameConfig::AttackReach, player.height };
    if (attackDirection < 0) box.x = player.x - box.width;
    return box; // 根据最新玩家坐标计算，不在这里修改玩家位置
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

void Combat::ResolvePlayerAttack(const Player& player, Enemy& enemy)
{
    if (!IsAttackActive() || hasHitEnemy || player.IsDead() ||
        player.GetDashTimeLeft() > 0 || enemy.GetHealth() <= 0)
    {
        return; // 当前不能造成伤害，直接结束本次函数调用
    }

    Rectangle box = GetAttackBox(player.GetBounds());
    // 根据玩家最新位置和本次锁定方向，计算攻击框

    if (CheckCollisionRecs(box, enemy.GetBounds()))
    {
        enemy.TakeDamage(GameConfig::PlayerAttackDamage);
        // 攻击框碰到敌人，扣除配置中的伤害

        hasHitEnemy = true; // 记住这一剑已经命中，后续帧不再扣血
    }
}
void Combat::ResolveEnemyAttack(Player& player, Enemy& enemy) const
{
    if (player.IsDead() || !enemy.IsAttackActive() || enemy.HasHitPlayer())
    {
        return; // 玩家已死、敌人不在生效阶段，或者这刀已经命中过，就不再检查
    }

    Rectangle attackBox = enemy.GetAttackBox(); // 取得敌人这一刀的攻击范围

    if (CheckCollisionRecs(attackBox, player.GetBounds())) // 攻击框与玩家身体重叠
    {
        player.TakeDamage(GameConfig::EnemyAttackDamage); // 尝试扣血，仍由玩家受伤函数检查无敌与冷却
        enemy.MarkPlayerHit(); // 记录本刀已经结算过一次接触，后续帧不再重复
    }
}

// Day08 日末复盘：每次新攻击重置hasHitEnemy，真正命中后设true，不能每帧清零。
// return;只结束当前void函数，不退出整个游戏；未攻击/已命中/死亡/冲刺时提前返回。
// Cancel清攻击计时；只有成功发动Dash才调用，冷却中按C不会取消；死亡和R也显式清理。
// 不画敌人不等于删除数据，所以接触伤害还要检查敌人HP>0；存活敌人的旧接触伤害暂时保留。
// 待学：前摇抬剑不伤、生效窗口能伤一次、后摇收招不伤；连击/弹反/AI只是设计，尚未实现。

// 重做Day11复盘（2026-11-26）：用户按提示亲写攻击生效窗口和三连击预约。
// IsAttacking只问“攻击是否还没结束”；IsAttackActive进一步问“现在能否造成伤害”。
// elapsed >= start会当场比较并产生bool，不是函数；&&要求开始已到且结束未到。
// TryStart第一次按J设comboStep=1；else if处理第二次按键，避免首次同时预约。
// UpdateTimers先减时间，段结束且有预约才+1；清预约、重开时间、重置本段命中记录。
// Cancel清时间/段数/预约，和仅减deltaTime不同；冲刺、死亡、重开也清连击。
// 第三段当前显示原版下蹲横扫。AttackThrust是历史名称，不能据此认定外观是突刺。
// GetAttackMoveX由助手代写：地面前踏12/18/28像素，返回本帧增量；数学按用户意愿待学。

// Day12：接触伤害入口已删除。玩家挥剑伤害保留；敌人主动挥刀伤害还未接入。

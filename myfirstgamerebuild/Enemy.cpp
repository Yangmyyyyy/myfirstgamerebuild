#include "Enemy.h"
#include "Collision.h" // 使用已经写好的平台碰撞功能
#include "World.h" // 引入完整定义，为后续读取平台做准备
#include <cmath> // std::fabs检查脚底是否与平台顶面同高

const Rectangle& Enemy::GetBounds() const
{
    return body;
}
bool Enemy::HasHitPlayer() const
{
    return hasHitPlayer; // 返回已经保存的真假，不改变它
}
void Enemy::Reset(Vector2 spawn, bool stationary)
{
    hitFeedback.Reset();
    stationaryTraining = stationary; // 每次开局/切图重新选择行为，不继承上一张地图
    body = {spawn.x, spawn.y, 40, 40}; // 当前关卡的出生点；碰撞体尺寸保持不变
    alive = true;
    carried = launched = false;
    velocityX = 0.0f;
    fallPeakFeet = body.y + body.height; // 重置时不要继承上一局的落差
    poise = GameConfig::EnemyMaxPoise; // 恢复满韧性

    staggerTimeLeft = 0.0f; // 清除眩晕
    staggerStarted = false; // 清除尚未播放的破防音效事件
    velocityY = 0.0f; // 清除之前的下落速度

    facingDirection = stationaryTraining ? -1.0f : 1.0f; // 教学怪初始朝左迎接玩家；普通怪保持原规则
    patrolTimeLeft = GameConfig::EnemyPatrolDuration; // 从一段完整巡逻开始
    isPatrolWaiting = false; // 初始正在巡逻，不在等待

    canSeePlayer = false; // 清除上一次的索敌结果
    isChasing = false; // 退出追击
    chaseTimeLeft = 0.0f; // 清除追击剩余时间

    isWindingUp = false; // 退出攻击准备
    windupTimeLeft = 0.0f; // 清除准备时间
    isAttacking = false; // 结束出刀
    attackTimeLeft = 0.0f; // 清除攻击时间
    swingSoundPlayed = false;
    hasHitPlayer = false; // 清除上一刀的命中记录

    visual.Reset(); // 调用你刚写的外观重置，清除死亡、受击或眩晕动作
}
void Enemy::MarkPlayerHit()
{
    hasHitPlayer = true; // 记住这一刀已经命中过
}
void Enemy::StopAttack()
{
    isWindingUp = isAttacking = false;
    windupTimeLeft = attackTimeLeft = 0.0f;
    swingSoundPlayed = false;
    hasHitPlayer = true; // 被打断的旧刀不能再生成伤害
}
void Enemy::BeginStagger()
{
    StopAttack();
    poise = 0;
    staggerTimeLeft = GameConfig::EnemyStaggerDuration;
    staggerStarted = true;
    visual.OnStaggered();
}
void Enemy::OnParried()
{
    if (!alive || carried || IsStaggered())
        return;
    StopAttack();
    poise = std::max(0, poise - GameConfig::ParryPoiseDamage);
    if (poise == 0)
        BeginStagger();
    else
        visual.OnDamage(false);
}
bool Enemy::ConsumeSwingStarted()
{
    if (!IsAttackActive() || swingSoundPlayed)
        return false;
    swingSoundPlayed = true; // 先记住已经响过，后续生效帧不能反复报告
    return true;
}
bool Enemy::ConsumeStaggerStarted()
{
    bool started = staggerStarted; // 先保存本次要返回的事件
    staggerStarted = false; // 取走后清除，下帧不会重复播放声音
    return started;
}

void Enemy::Load(const char* resourceDirectory)
{
    visual.Load(resourceDirectory);
}
Rectangle Enemy::GetAttackBox() const
{
    Rectangle box = {}; // 创建临时矩形，各项先初始化为0

    box.width = 60.0f; // 攻击范围向前延伸60像素
    box.height = body.height; // 暂时与敌人身体等高
    box.y = body.y; // 顶部与身体顶部对齐
    box.x = body.x + body.width; // 默认从身体右边缘开始

    if (facingDirection < 0.0f) // 面向左边时，改放到身体左侧
    {
        box.x = body.x - box.width;
    }

    return box; // 把算好的矩形交给调用者
}
bool Enemy::IsAttackActive() const
{
    if (!alive || carried || launched || staggerTimeLeft > 0.0f || !isAttacking || visual.IsHurt())
    {
        return false; // 死亡、没有出刀或正在受击，都不能造成攻击伤害
    }

    float elapsed = GameConfig::EnemyAttackDuration - attackTimeLeft; // 出刀已经过的时间
    float activeStart = GameConfig::EnemyAttackDuration * 0.75f; // 后25%时间开始生效
    float activeEnd = GameConfig::EnemyAttackDuration; // 出刀结束时关闭

    bool reachedStart = elapsed >= activeStart; // 是否已经到达生效开始点
    bool beforeEnd = elapsed < activeEnd; // 是否还没有到结束点

    return reachedStart && beforeEnd; // 两个条件都成立，才返回true
}
void Enemy::Unload()
{
    visual.Unload();
}
void Enemy::Draw() const
{
    if (carried || launched)
    {
        visual.DrawHorizontal(body);
        return;
    }
    Rectangle displayBody = body;
    Vector2 offset = hitFeedback.GetDrawOffset();
    displayBody.x += offset.x;
    displayBody.y += offset.y;
    visual.Draw(displayBody); // 只让模型轻抖，真实碰撞框不跟着抖动
    if (IsAttackActive()) // 只在伤害生效阶段显示红框
    {
        Rectangle attackBox = GetAttackBox(); // 调用刚写的函数，接收它返回的矩形
        DrawRectangleLinesEx(attackBox, 1.0f, RED); // 按这个范围画红框，线宽1像素
    }
}
bool Enemy::TakePoiseDamage(int amount, float pushDirection)
{
    if (!alive || carried || amount <= 0)
        return false;
    bool wasStaggered = IsStaggered();
    StopAttack();
    if (!wasStaggered)
        poise = std::max(0, poise - amount);
    if (!launched) hitFeedback.Start(pushDirection == 0 ? -facingDirection : pushDirection, GameConfig::EnemyHitBackDistance);
    else hitFeedback.Reset(); // 飞行中的剑击不积攒落地后才补出的后退
    if (!wasStaggered && poise == 0)
        BeginStagger();
    else
        visual.OnDamage(false); // 眩晕中再挨打仍播受击，但不延长眩晕
    return true;
}
bool Enemy::TryCarry()
{
    if (!IsStaggered() || carried)
        return false;
    carried = true;
    launched = false;
    velocityX = velocityY = 0.0f;
    hitFeedback.Reset();
    StopAttack();
    return true;
}
void Enemy::FollowCarrier(Vector2 center)
{
    if (!carried)
        return;
    body.x = center.x - body.width / 2;
    body.y = center.y - body.height / 2;
    fallPeakFeet = body.y + body.height; // 搬运本身不累计摔落距离
}
void Enemy::Launch(Vector2 initialVelocity)
{
    if (!alive)
        return;
    carried = false;
    launched = true;
    velocityX = initialVelocity.x;
    velocityY = initialVelocity.y;
    fallPeakFeet = body.y + body.height;
    hitFeedback.Reset();
    StopAttack();
}
void Enemy::ReleaseAt(Vector2 position, Vector2 initialVelocity)
{
    body.x = position.x;
    body.y = position.y;
    Launch(initialVelocity);
}
void Enemy::DieFromFall()
{
    alive = false;
    carried = launched = false;
    velocityX = velocityY = staggerTimeLeft = 0.0f;
    staggerStarted = false;
    hitFeedback.Reset();
    StopAttack();
    visual.OnDamage(true); // 只让地形致死走原死亡动画，不伪装成扣HP
}
void Enemy::UpdateLaunched(float deltaTime, const World& world)
{
    const auto& platforms = world.GetPlatforms();
    float remaining = std::max(0.0f, deltaTime);
    // 物理细分，较低帧率也不让快速投掷穿过20像素平台。
    while (remaining > 0.0f && alive && launched)
    {
        float dt = std::min(remaining, 1.0f / 120.0f);
        remaining -= dt;
        if (Collision::MoveX(body, velocityX * dt, platforms.data(), static_cast<int>(platforms.size())))
            velocityX = 0;
        if (body.x < 0 || body.x > world.GetWidth() - body.width)
        {
            body.x = std::clamp(body.x, 0.0f, world.GetWidth() - body.width);
            velocityX = 0; // 世界两端同样是实墙，不允许飞出水平边界
        }
        float drag = GameConfig::EnemyAirDrag * dt;
        velocityX = velocityX > 0 ? std::max(0.0f, velocityX - drag) : std::min(0.0f, velocityX + drag);
        velocityY += GameConfig::Gravity * dt;
        fallPeakFeet = std::min(fallPeakFeet, body.y + body.height);
        auto result = Collision::MoveY(body, velocityY * dt, platforms.data(), static_cast<int>(platforms.size()));
        fallPeakFeet = std::min(fallPeakFeet, body.y + body.height);
        if (result.hit)
            velocityY = 0;
        if (result.landed)
        {
            float fallHeight = body.y + body.height - fallPeakFeet;
            if (fallHeight >= GameConfig::EnemyFatalFallHeight)
                DieFromFall();
            else
            {
                launched = false;
                velocityX = 0;
                fallPeakFeet = body.y + body.height;
            }
        }
        if (body.y > world.GetHeight() + 120.0f)
            DieFromFall(); // 深坑没有落地点，也要结束敌人生命
    }
}
bool Enemy::Update(float deltaTime, const World& world,
                   const Rectangle& playerBounds) // 与头文件声明的参数保持一致
{
    if (!alive)
    {
        visual.Update(deltaTime, false, true, facingDirection, false, 0.0f,
                      0.0f); // 最后的0表示：死亡时不提供有效眩晕时间
        return false; // 死亡动画仍推进，没有脚步，也不执行下面的巡逻逻辑
    }
    if (carried)
    {
        visual.Update(deltaTime, false, false, facingDirection, false, 0, staggerTimeLeft);
        return false; // 动画照常推进；不减眩晕deltaTime，不执行AI、重力和碰撞
    }
    if (staggerTimeLeft > 0.0f) // 比较剩余时间是否大于0，大于0表示眩晕尚未结束
    {
        staggerTimeLeft -= deltaTime; // 当前没有时间缩放，直接按正常现实秒数倒计时

        if (staggerTimeLeft <= 0.0f) // 时间减到0或负数，表示本次眩晕结束
        {
            staggerTimeLeft = 0.0f; // 归零，避免保留负数
            poise = GameConfig::EnemyMaxPoise; // 眩晕结束，恢复最大韧性
        }
    }
    if (launched)
    {
        UpdateLaunched(deltaTime, world);
        visual.Update(deltaTime, false, !alive, facingDirection, false, 0, staggerTimeLeft);
        return false; // 受投掷物理控制时不运行巡逻，也不使用防掉崖规则
    }
    bool wasRecoiling = hitFeedback.IsActive();
    float hitMoveX = hitFeedback.Advance(deltaTime);
    const auto& platforms = world.GetPlatforms(); // 引用地图已有的平台数组，只读取，不复制
    float enemyMoveSpeed = 0.0f; // 本帧默认不移动，单位像素/秒
    if (staggerTimeLeft <= 0.0f) // 剩余时间小于或等于0，才允许执行行动逻辑
    {
        float enemyCenterX = body.x + body.width / 2.0f; // 敌人左边坐标加一半宽度，得到中心横坐标
        float playerCenterX = playerBounds.x + playerBounds.width / 2.0f; // 玩家中心横坐标
        float distanceX = playerCenterX - enemyCenterX; // 玩家中心减敌人中心，保留左右方向
        if (!stationaryTraining && !isChasing && !isWindingUp && !isAttacking) // 没追击、没准备、没出刀，才更新巡逻
        {
            patrolTimeLeft -= deltaTime; // 每帧减去实际经过的时间

            if (patrolTimeLeft <= 0.0f)
            {
                if (isPatrolWaiting)
                {
                    isPatrolWaiting = false; // 等待结束，恢复行走
                    facingDirection = -facingDirection; // 开始下一段巡逻时，反转方向
                }
                else
                {
                    isPatrolWaiting = true; // 行走结束，进入原地等待
                }

                patrolTimeLeft = isPatrolWaiting ? GameConfig::EnemyPatrolWaitDuration // true：刚进入等待，设置1.5秒
                                                 : GameConfig::EnemyPatrolDuration; // false：刚恢复行走，设置2秒
            }
        } // 结束“没有追击才更新巡逻”的判断
        float forwardDistance = distanceX * facingDirection; // 把横向间距转换为相对朝向的间距：前方为正，后方为负
        bool isPlayerInFront = forwardDistance > 0.0f; // 大于0得到true，表示玩家中心在敌人面前
        const float detectionRange = 300.0f; // 索敌的水平距离，单位像素
        bool isPlayerInRange =
            isPlayerInFront && forwardDistance <= detectionRange; // 玩家在前方，并且距离不超过300像素

        bool playerBottomBelowEnemyTop = playerBounds.y + playerBounds.height > body.y; // 玩家底部是否低于敌人顶部

        bool playerTopAboveEnemyBottom = playerBounds.y < body.y + body.height; // 玩家顶部是否高于敌人底部

        bool isPlayerNearHeight =
            playerBottomBelowEnemyTop && playerTopAboveEnemyBottom; // 两个条件都成立，身体才在高度上重叠
        if (isChasing) // 只有正在追击，才减少追击剩余时间
        {
            chaseTimeLeft -= deltaTime; // 减去这一帧经过的秒数

            if (chaseTimeLeft <= 0.0f) // 比较得到true，表示时间已用完
            {
                chaseTimeLeft = 0.0f; // 归零，避免保留负数
                isChasing = false; // 放弃本次追击
                isPatrolWaiting = true; // 先原地等待
                patrolTimeLeft = GameConfig::EnemyPatrolWaitDuration; // 设置1.5秒等待
            }
        }
        canSeePlayer =
            !stationaryTraining && isPlayerInRange && isPlayerNearHeight; // 用本帧的距离和高度，重新计算是否看见玩家

        if (canSeePlayer && !isChasing && !isPatrolWaiting) // 看见玩家、尚未追击、也不在等待
        {
            isChasing = true; // 开始追击
            chaseTimeLeft = 5.0f; // 为本次追击设置5秒
        }
        if ((isChasing || stationaryTraining) && !isWindingUp && !isAttacking) // 正在追击，且没有准备或出刀，才调整朝向
        {
            if (distanceX > 0.0f) // 比较得到true，表示玩家在右边
            {
                facingDirection = 1.0f; // 改为朝右
            }
            else if (distanceX < 0.0f) // 比较得到true，表示玩家在左边
            {
                facingDirection = -1.0f; // 改为朝左
            }
        }
        const float chaseStopDistance = 60.0f; // 停止追近的中心距离，单位像素

        bool isPlayerFar =
            distanceX > chaseStopDistance || distanceX < -chaseStopDistance; // 左右任一方向超过60像素，都算远
        if (isAttacking) // 正在出刀，减少攻击剩余时间
        {
            attackTimeLeft -= deltaTime;

            if (attackTimeLeft <= 0.0f) // 出刀时间用完
            {
                attackTimeLeft = 0.0f; // 时间归零
                isAttacking = false; // 结束本次出刀
            }
        }
        else if (isWindingUp) // 没在出刀，但正在准备攻击
        {
            windupTimeLeft -= deltaTime;

            if (windupTimeLeft <= 0.0f) // 准备结束，切换到出刀阶段
            {
                windupTimeLeft = 0.0f;
                isWindingUp = false; // 离开准备阶段

                isAttacking = true; // 进入出刀阶段
                attackTimeLeft = GameConfig::EnemyAttackDuration; // 使用集中配置的出刀时长
                swingSoundPlayed = false; // 新的一刀重新允许播放一次空挥声
                hasHitPlayer = false; // 新的一刀开始，清除上一刀的命中记录
            }
        }
        else if ((isChasing || stationaryTraining) && !isPlayerFar && isPlayerNearHeight &&
                 !visual.IsHurt()) // 既没出刀也没准备，靠近后才开始准备
        {
            isWindingUp = true;
            windupTimeLeft = 0.5f; // 开始一次新的准备
        }

        if (isChasing) // 正在追击
        {
            if (isPlayerFar) // 距离还远，才继续靠近
            {
                enemyMoveSpeed = 120.0f; // 追击速度
            }
            // 距离够近时不赋值，保留前面设置的0，停止移动
        }
        else if (!stationaryTraining && !isPatrolWaiting) // 教学怪始终原地；普通怪保留原巡逻
        {
            enemyMoveSpeed = 60.0f; // 正常巡逻速度
        }

        if (visual.IsHurt() || isWindingUp || isAttacking) // 受击、准备或出刀时，都停止横移
        {
            enemyMoveSpeed = 0.0f; // 这两种情况下都停止横移，重力照常
        }
    } // 新增：结束“没有眩晕才允许行动”的判断
    float oldX = body.x; // 用实际位移选行走；被墙或悬崖挡住时显示待机。
    float moveX = wasRecoiling ? hitMoveX : facingDirection * enemyMoveSpeed * deltaTime;
    // 受击后退仍通过下面的前脚支撑/墙体检测，碰到边缘不积攒位移。
    bool standingOnPlatform = false;
    bool nextFootSupported = false;
    float feetY = body.y + body.height;
    float probeX = moveX > 0.0f ? body.x + body.width + moveX + 2.0f : body.x + moveX - 2.0f;
    for (const Rectangle& platform : platforms)
    {
        // 先确认现在确实踩地，再检查前脚下一步的落点。空中仍正常下落，不凭空悬停。
        bool sameTop = std::fabs(feetY - platform.y) < 1.0f;
        if (sameTop && body.x < platform.x + platform.width && body.x + body.width > platform.x)
            standingOnPlatform = true;
        if (sameTop && probeX >= platform.x && probeX < platform.x + platform.width)
            nextFootSupported = true;
    }
    bool blockedByEdge = moveX != 0.0f && standingOnPlatform && !nextFootSupported;
    if (blockedByEdge)
        moveX = 0.0f; // 追击也不能跳下悬崖；没有新增跨平台寻路。
    bool blockedByWall = Collision::MoveX(body, moveX, platforms.data(), static_cast<int>(platforms.size()));
    if (!wasRecoiling && (blockedByEdge || blockedByWall) && !isChasing && !stationaryTraining && !isPatrolWaiting)
    {
        isPatrolWaiting = true;
        patrolTimeLeft = GameConfig::EnemyPatrolWaitDuration; // 巡逻走到边缘/墙边，等1.5秒后沿用原规则反向。
    }

    fallPeakFeet = std::min(fallPeakFeet, body.y + body.height);
    velocityY += GameConfig::Gravity * deltaTime; // 重力让向下的速度逐渐增加

    Collision::VerticalResult vertical =
        Collision::MoveY(body, // 要移动并修正位置的敌人矩形
                         velocityY * deltaTime, // 本帧纵向位移，单位为像素
                         platforms.data(), // 平台数组的首地址，供函数逐个读取
                         static_cast<int>(platforms.size()) // 平台数量，转换成函数要求的int
        );

    if (vertical.hit)
    {
        velocityY = 0.0f; // 碰到平台后停止纵向运动，避免速度持续累积
    }
    bool footstep =
        visual.Update(deltaTime, !wasRecoiling && body.x != oldX, !alive, facingDirection, isAttacking, attackTimeLeft,
                      staggerTimeLeft); // 动画仍用实际横移，并报告是否经过落脚帧
    return vertical.landed && footstep; // 脚下有平台而且步态踩地，才向主循环报告脚步
}

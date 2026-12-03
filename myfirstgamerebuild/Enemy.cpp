#include "Enemy.h"
#include "Collision.h" // 使用已经写好的平台碰撞功能
#include "World.h" // 引入完整定义，为后续读取平台做准备
#include <cmath> // std::fabs检查脚底是否与平台顶面同高

const Rectangle& Enemy::GetBounds() const { return body; }
int Enemy::GetHealth() const { return health; }
bool Enemy::HasHitPlayer() const
{
    return hasHitPlayer; // 返回已经保存的真假，不改变它
}
void Enemy::Reset(Vector2 spawn, bool stationary)
{
    stationaryTraining = stationary; // 每次开局/切图重新选择行为，不继承上一张地图
    body = {spawn.x, spawn.y, 40, 40}; // 当前关卡的出生点；碰撞体尺寸保持不变
    health = GameConfig::EnemyMaxHealth; // 恢复满血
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
void Enemy::OnParried()
{
    if (health <= 0 || staggerTimeLeft > 0.0f)
    {
        return; // 死亡或已经眩晕，不重复触发或刷新破防时间
    }

    isWindingUp = false;    // 退出攻击准备状态
    poise -= GameConfig::ParryPoiseDamage; // 扣除配置中指定的韧性

    if (poise < 0) // 比较当前韧性是否小于0；小于得到true，否则得到false
    {
        poise = 0; // 不允许韧性出现负数，最低保留0点
    }
    windupTimeLeft = 0.0f;  // 清除剩余准备时间

    isAttacking = false;   // 退出出刀状态，关闭伤害生效条件
    attackTimeLeft = 0.0f;  // 清除这一刀的剩余时间
    if (poise == 0) // 比较当前韧性是否等于0，等于得到true
    {
        staggerTimeLeft = GameConfig::EnemyStaggerDuration; // 从成功弹反当刻开始计算2秒现实时间
        staggerStarted = true; // 记录一次事件，不能在每帧更新里反复设置
        visual.OnStaggered(); // 当帧开始受击过渡，之后按眩晕时间播放整套动作
    }
    else
    {
        visual.OnDamage(false); // 未耗尽韧性时，仍只播放普通受击
    }
}
bool Enemy::ConsumeSwingStarted()
{
    if (!IsAttackActive() || swingSoundPlayed) return false;
    swingSoundPlayed = true; // 先记住已经响过，后续生效帧不能反复报告
    return true;
}
bool Enemy::ConsumeStaggerStarted()
{
    bool started = staggerStarted; // 先保存本次要返回的事件
    staggerStarted = false; // 取走后清除，下帧不会重复播放声音
    return started;
}

void Enemy::Load(const char* resourceDirectory) { visual.Load(resourceDirectory); }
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
    if (health <= 0 || staggerTimeLeft > 0.0f || !isAttacking || visual.IsHurt())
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
void Enemy::Unload() { visual.Unload(); }
bool Enemy::IsParryWindow() const
{
    if (health <= 0 || !isAttacking || visual.IsHurt() || hasHitPlayer)
    {
        return false; // 死亡、没出刀、正在受击或这一刀已结算，都不接受弹反输入
    }

    float elapsed = GameConfig::EnemyAttackDuration - attackTimeLeft; // 算出这一刀已经经过多少秒
    float warningStart = GameConfig::EnemyAttackDuration * 0.25f; // 第3帧开始亮蓝光，对应总时长的25%

    bool reachedStart = elapsed >= warningStart; // 已经到达蓝光开始时间，得到true
    bool beforeEnd = elapsed < GameConfig::EnemyAttackDuration; // 这一刀还没有结束，得到true

    return reachedStart && beforeEnd; // 两项都成立，才允许接受弹反输入
}
void Enemy::Draw() const
{
    visual.Draw(body); // 零血时允许播放一次死亡，结束后隐藏。
    if (IsAttackActive()) // 只在伤害生效阶段显示红框
    {
        Rectangle attackBox = GetAttackBox(); // 调用刚写的函数，接收它返回的矩形
        DrawRectangleLinesEx(attackBox, 1.0f, RED); // 按这个范围画红框，线宽1像素
    }
}
void Enemy::TakeDamage(int damage) // 实现敌人的受伤功能
{
    if (health <= 0 || damage <= 0) return; // 死亡后不重新启动受击/死亡动画。
    health -= damage; // 从当前血量中减去传进来的伤害

    if (health < 0)
    {
        health = 0; // 血量最低为0，避免显示负数
    }
    if (health <= 0)
    {
        staggerTimeLeft = 0.0f; // 死亡后不保留破防计时或未消费事件
        staggerStarted = false;
    }
    visual.OnDamage(health <= 0); // 眩晕中也短播原色受击；Enemy的眩晕倒计时不刷新
}
bool Enemy::Update(float deltaTime, const World& world,
    const Rectangle& playerBounds) // 与头文件声明的参数保持一致
{
    if (health <= 0)
    {
        visual.Update(deltaTime, false, true, facingDirection,
            false, 0.0f, 0.0f); // 最后的0表示：死亡时不提供有效眩晕时间
        return false; // 死亡动画仍推进，没有脚步，也不执行下面的巡逻逻辑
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
            isPatrolWaiting = false;         // 等待结束，恢复行走
            facingDirection = -facingDirection; // 开始下一段巡逻时，反转方向
        }
        else
        {
            isPatrolWaiting = true; // 行走结束，进入原地等待
        }

        patrolTimeLeft = isPatrolWaiting
            ? GameConfig::EnemyPatrolWaitDuration // true：刚进入等待，设置1.5秒
            : GameConfig::EnemyPatrolDuration;    // false：刚恢复行走，设置2秒
    }
    } // 结束“没有追击才更新巡逻”的判断
    float forwardDistance = distanceX * facingDirection; // 把横向间距转换为相对朝向的间距：前方为正，后方为负
    bool isPlayerInFront = forwardDistance > 0.0f; // 大于0得到true，表示玩家中心在敌人面前
    const float detectionRange = 300.0f; // 索敌的水平距离，单位像素
    bool isPlayerInRange = isPlayerInFront && forwardDistance <= detectionRange; // 玩家在前方，并且距离不超过300像素
    float enemyCenterY = body.y + body.height / 2.0f; // 敌人中心纵坐标
    float playerCenterY = playerBounds.y + playerBounds.height / 2.0f; // 玩家中心纵坐标
    float distanceY = playerCenterY - enemyCenterY; // 正数表示玩家在下方，负数表示在上方

    bool playerBottomBelowEnemyTop =
        playerBounds.y + playerBounds.height > body.y; // 玩家底部是否低于敌人顶部

    bool playerTopAboveEnemyBottom =
        playerBounds.y < body.y + body.height; // 玩家顶部是否高于敌人底部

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
    canSeePlayer = !stationaryTraining && isPlayerInRange && isPlayerNearHeight; // 用本帧的距离和高度，重新计算是否看见玩家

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
            attackTimeLeft = GameConfig::EnemyAttackDuration; // 使用集中配置的0.72秒出刀时长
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
    float moveX = facingDirection * enemyMoveSpeed * deltaTime;
    bool standingOnPlatform = false;
    bool nextFootSupported = false;
    float feetY = body.y + body.height;
    float probeX = moveX > 0.0f ? body.x + body.width + moveX + 2.0f : body.x + moveX - 2.0f;
    for (const Rectangle& platform : platforms)
    {
        // 先确认现在确实踩地，再检查前脚下一步的落点。空中仍正常下落，不凭空悬停。
        bool sameTop = std::fabs(feetY-platform.y) < 1.0f;
        if (sameTop && body.x < platform.x+platform.width && body.x+body.width > platform.x)
            standingOnPlatform = true;
        if (sameTop && probeX >= platform.x && probeX < platform.x+platform.width)
            nextFootSupported = true;
    }
    bool blockedByEdge = moveX != 0.0f && standingOnPlatform && !nextFootSupported;
    if (blockedByEdge) moveX = 0.0f; // 追击也不能跳下悬崖；没有新增跨平台寻路。
    bool blockedByWall = Collision::MoveX(body,moveX,platforms.data(),static_cast<int>(platforms.size()));
    if ((blockedByEdge || blockedByWall) && !isChasing && !stationaryTraining && !isPatrolWaiting)
    {
        isPatrolWaiting = true;
        patrolTimeLeft = GameConfig::EnemyPatrolWaitDuration; // 巡逻走到边缘/墙边，等1.5秒后沿用原规则反向。
    }

    velocityY += GameConfig::Gravity * deltaTime; // 重力让向下的速度逐渐增加

    Collision::VerticalResult vertical = Collision::MoveY(
        body,                              // 要移动并修正位置的敌人矩形
        velocityY * deltaTime,             // 本帧纵向位移，单位为像素
        platforms.data(),                  // 平台数组的首地址，供函数逐个读取
        static_cast<int>(platforms.size())  // 平台数量，转换成函数要求的int
    );

    if (vertical.hit)
    {
        velocityY = 0.0f; // 碰到平台后停止纵向运动，避免速度持续累积
    }
    bool footstep = visual.Update(deltaTime, body.x != oldX, false, facingDirection,
        isAttacking, attackTimeLeft, staggerTimeLeft); // 动画仍用实际横移，并报告是否经过落脚帧
    return vertical.landed && footstep; // 脚下有平台而且步态踩地，才向主循环报告脚步
}

// Day09复盘（2026-11-24，本段是学习注释，不增加玩法）：
// 1. facingDirection记住朝向：1向右，-1向左；取负实现换向，不是修改函数名称。
// 2. patrolTimeLeft和isPatrolWaiting是对象成员，跨帧保存，不能每帧重新初始化。
// 3. 先用deltaTime递减计时，再切换阶段，最后根据新状态决定本帧是否移动。
// 4. 行走2秒后等待1.5秒；等待结束才转向。等待期间只停止位移，计时仍继续。
// 5. 条件 ? 真值 : 假值按切换后的等待状态选择时长；初始值也要设为行走2秒。
// 6. 死亡后的return只结束本次Update调用，不结束游戏主循环。
// 7. Enemy.h声明接口，Enemy::Update定义行为，main的enemy.Update(...)每帧调用。
// 8. class World;仅声明类型名，不是完整类定义，也不创建新的地图对象。
// 9. const World& world引用调用处已有地图；const表示这里不能通过它修改地图。
// 10. #include "World.h"提供完整定义；要使用GetPlatforms等成员时需要它。
// 11. 声明/定义/调用的参数要对应。增加World前置声明不会自动增加Update参数。
// 12. //后直到换行都属于注释，不能把结束用的}接在注释后面。
// Day09历史记录：当时world只接入；Day10已读取平台并接入重力与碰撞。
// 当前：平台碰撞与前向范围已写入；追击与主动攻击仍待实现。

// 重做Day10复盘：用户亲写平台读取、重力、分轴碰撞和前向范围，已反馈平台碰撞正常。
// GetBounds只是函数名；return body决定提供敌人矩形，变量body才保存数据。
// playerBounds是Update参数的名字；main用player.GetBounds()提供玩家矩形，名字不必相同。
// distanceX乘朝向后前方为正；前方300像素与上下100像素的条件用&&同时限制。
// canSeePlayer放private供成员函数共享；Update赋值不能再加bool遮蔽成员。
// 当前仅计算索敌，Draw仍蓝色；追击、墙壁遮挡、主动攻击尚未实现。

// Day12 助手接入Goblin：EnemyVisual负责加载/选帧/绘制/释放，AI由用户原代码继续管理。
// TakeDamage实际扣血后通知外观；受击期间暂停横移，重力仍运行，死亡停止AI但播完死亡图。
// 原Take Hit第2张自带纯白，已从播放序列排除；原图保留，未做白色覆盖或闪白Shader。

// 重做Day12复盘（2026-11-29至30）：用户按提示编写追击、攻击状态与单刀一次伤害。
// canSeePlayer每帧更新；isChasing记住持续行为。同高/前方300用于首次发现，追击最多5秒。
// 追击超时等待1.5秒，之后可重新发现；巡逻仍为走2秒/停1.5秒；没有新增寻路或跨平台追击。
// distanceX是玩家中心减敌人中心；>60或<-60时才继续追近；比较直接产生bool，不是函数。
// 0.5秒准备后开始0.72秒出刀；后25%才伤人，方向在准备和出刀期间锁定。
// 新刀清hasHitPlayer；实际接触结算后置true。视觉受击会暂停当前生效，但未完整取消原攻击状态。

// 重做Day13 助手代做：在用户已有削韧/2秒眩晕上接音效与受击过渡，语法待逐步学习。
// 用户决定移除慢动作；Update恢复只接一种deltaTime，追击、重力、攻击与眩晕均正常推进。
// OnParried归零时只记录一次staggerStarted；Consume读取后清除，主循环据此播放声音。
// 死亡清计时/事件；普通挨打不延长2秒眩晕，眩晕结束仍由用户原代码恢复满韧性。

// Day13助手代做：stationaryTraining关闭巡逻/索敌追击，复用原攻击准备、蓝光、伤害与眩晕。
// 教学怪空闲时面向玩家，中心水平距离不超过60且身体同高才开始准备；准备/出刀期间锁方向。
// 一刀结束后若玩家仍在范围内就继续下一刀，离开后待机；教学怪血量归零照常死亡，不自动复活。

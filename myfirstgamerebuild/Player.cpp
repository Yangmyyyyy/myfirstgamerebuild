#include "Player.h"
#include "World.h"
#include "Collision.h"
#include "Combat.h"
#include "KickMotion.h"

void Player::Update(float deltaTime, const PlayerInput& input, const World& world, Combat& combat)
{
    jumpStarted = false;
    landed = false; // 每帧先清旧事件，只有实际动作发生才重新置true
    bool wasGrounded = isGrounded; // 保存本帧移动前是否落地，后面用来识别空中→地面
    dashStarted = false; // 每帧清除旧通知，只有下面成功发动时才设为true
    const auto& platforms = world.GetPlatforms(); // 引用地图，不复制所有平台
    UpdateRunInput(deltaTime, input); // 先识别本帧双击，再决定走路/跑步速度
    float playercurSpeed = IsRunning() ? GameConfig::RunSpeed : GameConfig::WalkSpeed;
    bool wasRecoiling = hitFeedback.IsActive();
    float hitMoveX = hitFeedback.Advance(deltaTime); // 与帧率无关，最后一帧也只消费剩余距离
    float previousKickTimeLeft = kickTimeLeft; // 先保存本帧计时减少前的值，稍后算这一帧应走的距离
    frameStartX = player.x; // 用实际位移区分行走和推墙，不只看有没有按键
    // 方向每帧从零开始。左右两个独立 if 可以同时成立，屏幕 x 向右增大，y 向下增大。
    if (isGrounded)
    {
        coyoteTimeLeft = GameConfig::CoyoteTime; // 站在地面上，持续准备好 0.1 秒宽限
    }
    else if (coyoteTimeLeft > 0)
    {
        coyoteTimeLeft -= deltaTime; // 已经离地，逐帧消耗宽限时间
    }
    if (damageCooldown > 0)
    {
        damageCooldown -= deltaTime; // 每帧减少冷却时间
    }
    if (hurtTimeLeft > 0.0f)
    {
        hurtTimeLeft -= deltaTime; // 此计时只控制受伤外观。
        if (hurtTimeLeft < 0.0f)
            hurtTimeLeft = 0.0f;
    }
    directionX = 0.0f;
    if (dashTimeLeft > 0)
    {
        dashTimeLeft -= deltaTime;
    }
    if (dashCooldown > 0)
    {
        dashCooldown -= deltaTime;
    }
    if (dashInvincibleTime > 0)
    {
        dashInvincibleTime -= deltaTime;
    }
    if (dashInvincibleTime <= 0)
        dashInvincibleTime = 0.0f; // 避免负数，方便后续判断
    if (parryTimeLeft > 0.0f)
    {
        parryTimeLeft -= deltaTime; // 每帧减少旧的弹反剩余时间

        if (parryTimeLeft < 0.0f)
        {
            parryTimeLeft = 0.0f; // 时间最低为0
        }
    }

    if (kickTimeLeft > 0.0f)
    {
        kickTimeLeft -= deltaTime; // 先减少旧动作时间，再处理本帧的新输入
        if (kickTimeLeft < 0.0f)
            kickTimeLeft = 0.0f;
    }
    if (playerHealth <= 0)
    {
        kickTimeLeft = 0.0f;
        previousKickTimeLeft = 0.0f; // 死亡后不再应用本帧踢击位移
        parryTimeLeft = 0.0f; // 死亡后清除弹反
    }
    else if (!carrying && input.parryPressed && parryTimeLeft <= 0.0f && dashTimeLeft <= 0.0f)
    {
        kickTimeLeft = 0.0f; // 弹反成功发动时，先关掉踢击判定，动作不叠加
        previousKickTimeLeft = 0.0f; // 同时取消踢击前踏，不留下待补位移
        parryTimeLeft = GameConfig::ParryDuration; // 按K开启一次弹反，不要求敌人亮蓝光
        combat.Cancel(); // 弹反发动时，取消普通攻击和连击预约
    }

    if (!carrying && playerHealth > 0 && input.kickPressed && kickTimeLeft <= 0.0f && parryTimeLeft <= 0.0f &&
        dashTimeLeft <= 0.0f)
    {
        kickTimeLeft = GameConfig::KickDuration;
        previousKickTimeLeft = kickTimeLeft; // 新踢击从进度0开始，不拿上一脚的时间相减
        kickDirection = facingDirection;
        kickConnected = false;
        combat.Cancel(); // 踢击与冲刺/弹反一样，可以取消普通攻击和连击预约
    }
    if (!carrying && parryTimeLeft <= 0.0f && kickTimeLeft <= 0.0f)
    {
        combat.TryStart(input.attackPressed, playerHealth > 0, dashTimeLeft, facingDirection);
        // 没在弹反时，才允许处理普通攻击输入
    }
    if (playerHealth > 0 && !combat.IsAttacking() && parryTimeLeft <= 0.0f && kickTimeLeft <= 0.0f)
    // 活着且没有攻击/弹反/踢击时，才接受移动、转向和跳跃输入
    {
        if (input.jumpPressed && (isGrounded || coyoteTimeLeft > 0 || airJumpsLeft > 0))
        {
            if (!isGrounded && coyoteTimeLeft <= 0)
            {
                airJumpsLeft -= 1; // 已离地且宽限结束，才消耗空中跳跃次数
            }

            jumpStarted = true; // 已通过存活/状态/跳跃次数检查，这次起跳确实成功
            velocityY = -GameConfig::JumpSpeed; // 设置起跳速度
            isGrounded = false; // 起跳后进入空中状态
            coyoteTimeLeft = 0.0f; // 本次起跳用完地面机会，避免再次免费跳
        }
        if (input.jumpReleased && velocityY < 0)
            velocityY *= 0.5f; // 上升中松开空格，把剩余向上速度减半
        if (input.left)
            directionX -= 1.0f;
        if (input.right)
            directionX += 1.0f;
        if (directionX != 0)
            facingDirection = directionX; // 有左右输入才更新，松手后保留最后朝向
    }
    if (!carrying && input.dashPressed && dashCooldown <= 0 && playerHealth > 0)
    {
        kickTimeLeft = 0.0f; // 冲刺取消踢击，清掉它的生效窗口
        previousKickTimeLeft = 0.0f; // 冲刺独占横移，不能再叠加踢击前踏
        parryTimeLeft = 0.0f; // 同一帧只保留一个高优先级动作；同时按C/K/L时C优先
        directionX = 0.0f;
        hitFeedback.Reset(); // 成功发动C可以摆脱短促后退，不留下下一帧的残余位移
        wasRecoiling = false;
        dashStarted = true; // 冷却结束且活着，确实发动这次滑铲，才通知播放声音
        dashTimeLeft = GameConfig::DashDuration; // 设置冲刺持续时间
        dashCooldown = GameConfig::DashCooldown; // 设置冲刺冷却时间
        dashInvincibleTime = GameConfig::DashInvincibleTime; // 设置冲刺无敌时间
        dashDirection = facingDirection; // 发动时复制当前面向，锁定本次冲刺方向
        combat.Cancel(); // 冲刺成功发动，调用这个对象的取消攻击功能
    }
    // 每轴先尝试移动，再将矩形贴到挡路平台的表面。
    float moveX = directionX * playercurSpeed * deltaTime; // 默认使用普通横移

    if (dashTimeLeft > 0 && playerHealth > 0)
        moveX = dashDirection * GameConfig::DashSpeed * deltaTime; // 冲刺时改用锁定方向的位移
    else if (wasRecoiling && playerHealth > 0)
        moveX = hitMoveX; // 短促后退独占本帧横移，不与方向输入或攻击前踏叠加
    else if (previousKickTimeLeft > 0.0f && playerHealth > 0)
    {
        float previousKickElapsed = GameConfig::KickDuration - previousKickTimeLeft;
        float currentKickElapsed = GameConfig::KickDuration - kickTimeLeft;
        float previousDistance = KickMotion::GetDistance(previousKickElapsed);
        float currentDistance = KickMotion::GetDistance(currentKickElapsed);
        moveX = kickDirection * (currentDistance - previousDistance);
        // 只移动本帧新增距离，不每帧再加48；被墙挡住的部分直接消耗，不积攒后补。
    }
    else if (combat.IsAttacking() && playerHealth > 0 && isGrounded)
    {
        moveX = combat.GetAttackMoveX(deltaTime); // 地面攻击时自动前踏；普通方向输入仍锁定
    }

    float carryHeadroom = carrying ? GameConfig::CarryHeight - 20.0f : 0.0f;
    Rectangle movementBody = {player.x,player.y-carryHeadroom,player.width,player.height+carryHeadroom};
    // 搬运时物理包围骑士和头顶小怪；伤害判定仍用原来的骑士身体。
    bool hitWallOnX = Collision::MoveX(movementBody, moveX, platforms.data(), static_cast<int>(platforms.size()));
    player.x = movementBody.x;
    if (hitWallOnX && moveX != 0)
        dashTimeLeft = 0.0f; // 碰撞工具报告结果，玩法决定停止冲刺
    velocityY += GameConfig::Gravity * deltaTime; // 重力先改变纵向速度
    float impactSpeed = velocityY; // 碰撞会把速度清零，所以先保存接触前的下落速度
    Collision::VerticalResult vertical =
        Collision::MoveY(movementBody, velocityY * deltaTime, platforms.data(), static_cast<int>(platforms.size()));
    player.y = movementBody.y + carryHeadroom;
    isGrounded = vertical.landed;
    landed = playerHealth > 0 && !wasGrounded && vertical.landed &&
             impactSpeed >= GameConfig::LandSoundMinSpeed; // 下落后首次踩地才响；顶头不算落地
    if (vertical.hit)
        velocityY = 0.0f;
    if (isGrounded)
        airJumpsLeft = GameConfig::AirJumps;
    // 矩形用左上角定位：右边是 x+width，脚底是 y+height。
    if (player.x < 0)
        player.x = 0;
    if (player.x > world.GetWidth() - player.width)
        player.x = world.GetWidth() - player.width; // 限制在关卡右端
    if (player.y < carryHeadroom)
    {
        player.y = carryHeadroom;
        if (velocityY < 0)
            velocityY = 0.0f; // 顶到窗口顶部，停止上升
    }
    if (!world.HasFallRespawn() && player.y >= world.GetHeight() - player.height) // 有真实坑的关卡不托底，由主循环复位
    {
        player.y = GameConfig::ScreenHeight - player.height;
        velocityY = 0.0f; // 底部边界也必须同时修正速度
        isGrounded = true;
        airJumpsLeft = GameConfig::AirJumps; // 剩余空中跳跃次数，落地后恢复为 1
    }
    if (playerHealth <= 0)
        playerHealth = 0;
    bool isDead = (playerHealth <= 0);
    if (isDead)
    {
        combat.Cancel(); // 玩家死亡，立即结束攻击
        dashTimeLeft = 0.0f; // 这一帧扣血后若已死亡，结束剩余冲刺
        dashInvincibleTime = 0.0f; // 同时结束冲刺无敌
    }
}

void Player::Reset(Vector2 spawn)
{
    carrying = false;
    ClearRunInput();
    hitFeedback.Reset();
    playerHealth = GameConfig::PlayerMaxHealth; // 恢复已有复位规则，不重新加载图片
    kickTimeLeft = 0.0f;
    kickDirection = 1.0f;
    kickConnected = false; // 重开/切图不沿用上一脚的命中记录
    parryTimeLeft = 0.0f; // 重开后清除上一局的弹反剩余时间
    player.x = spawn.x; // 从当前关卡取得出生坐标，教学图与正式图互不混用
    player.y = spawn.y;
    frameStartX = spawn.x;
    directionX = 0.0f;
    facingDirection = 1.0f;
    dashDirection = 1.0f;
    isGrounded = false;
    damageCooldown = 0.0f;
    hurtTimeLeft = 0.0f; // 重开清掉上一次受击外观
    velocityY = 0.0f;
    dashTimeLeft = 0.0f;
    dashCooldown = 0.0f;
    jumpStarted = false;
    landed = false; // 复位不能携带上一局尚未取走的落地声
    dashStarted = false; // 重开或跌落复位不沿用旧的发动通知
    dashInvincibleTime = 0.0f;
    airJumpsLeft = GameConfig::AirJumps;
    coyoteTimeLeft = 0.0f;
}

void Player::TakeDamage(int amount, float pushDirection)
{
    if (playerHealth <= 0 || amount <= 0)
        return; // 没有实际伤害就不启动受击反馈
    if (damageCooldown <= 0 && dashInvincibleTime == 0)
    {
        playerHealth -= amount;
        if (playerHealth < 0)
            playerHealth = 0;
        if (playerHealth == 0)
        {
            ClearRunInput();
            hitFeedback.Reset(); // 死亡用原Death动画，不让停止更新的尸体卡在抖动偏移
            kickTimeLeft = 0.0f;
            parryTimeLeft = 0.0f; // 致命伤当帧就清除，不能靠死亡后的Update才清理
        }
        if (playerHealth > 0)
            hitFeedback.Start(pushDirection == 0.0f ? -facingDirection : pushDirection,
                              GameConfig::PlayerHitBackDistance);
        damageCooldown = GameConfig::DamageCooldown;
        hurtTimeLeft = playerHealth > 0 && amount > 0 ? GameConfig::PlayerHurtDuration : 0.0f;
        // 只有这次伤害通过无敌/冷却检查且未死亡，才触发原版受击姿势。
    }
}

const Rectangle& Player::GetBounds() const
{
    return player;
}
int Player::GetHealth() const
{
    return playerHealth;
}
bool Player::IsDead() const
{
    return playerHealth <= 0;
}
bool Player::IsKicking() const
{
    return kickTimeLeft > 0.0f;
}
bool Player::IsKickActive() const
{
    float elapsed = GameConfig::KickDuration - kickTimeLeft; // 已经过多久=总时长减剩余时间
    bool reachedStart = elapsed >= GameConfig::KickActiveStart; // 比较当场产生true或false
    bool beforeEnd = elapsed < GameConfig::KickActiveEnd;
    return IsKicking() && reachedStart && beforeEnd; // 三个条件全成立才有踢击判定
}
Rectangle Player::GetKickBox() const
{
    // 包含完整身体，再向踢出的方向延伸44像素，避免贴身重叠时漏判。
    Rectangle box = {player.x, player.y, player.width + GameConfig::KickReach, player.height};
    if (kickDirection < 0.0f)
    {
        box.x = player.x - GameConfig::KickReach; // 左踢时向左扩展，右边仍覆盖身体右沿
    }
    return box; // 跟随身体位置；方向仍使用发动瞬间锁定的kickDirection
}
bool Player::IsParrying() const
{
    return parryTimeLeft > 0.0f; // 剩余时间大于0返回true，否则返回false
}
bool Player::IsGrounded() const
{
    return isGrounded;
}
float Player::GetDashTimeLeft() const
{
    return dashTimeLeft;
}
bool Player::ConsumeJumpStarted()
{
    bool started = jumpStarted;
    jumpStarted = false; // 同一事件第二次读取返回false，避免一帧多次播放
    return started;
}
bool Player::ConsumeLanded()
{
    bool touchedGround = landed;
    landed = false;
    return touchedGround;
}
bool Player::ConsumeDashStarted()
{
    bool started = dashStarted; // 先保存这一次要返回的结果
    dashStarted = false; // 通知取走后清除，后面再次查询不会重复播放
    return started;
}
float Player::GetVelocityY() const
{
    return velocityY;
}
float Player::GetFacingDirection() const
{
    return facingDirection;
}

PlayerVisualState Player::GetVisualState() const
{
    PlayerVisualState state;
    state.dead = IsDead();
    state.grounded = isGrounded;
    state.moving = directionX != 0 && player.x != frameStartX;
    state.running = IsRunning();
    state.carrying = carrying;
    state.hitOffset = hitFeedback.GetDrawOffset();
    state.velocityY = velocityY;
    state.facingDirection = facingDirection;
    state.dashDirection = dashDirection;
    state.dashTimeLeft = dashTimeLeft;
    state.dashInvincibleTime = dashInvincibleTime;
    state.damageCooldown = damageCooldown;
    state.hurtTimeLeft = hurtTimeLeft; // 将真实受伤产生的外观计时交给PlayerVisual
    state.kickTimeLeft = kickTimeLeft;
    state.parryTimeLeft = parryTimeLeft; // 把玩家的弹反剩余时间复制到外观信息中
    return state; // 只给外观一份快照，它不能通过这份数据改玩家
}

void Player::RespawnAt(Vector2 position)
{
    int savedHealth = playerHealth; // 切图/跌落先记住真实HP，再用Reset统一清动作，最后还原HP
    Reset(position);
    playerHealth = savedHealth;
}

void Player::ClearRunInput()
{
    lastTapDirection = tapTimeLeft = runningDirection = 0.0f;
    previousLeft = previousRight = false;
}

void Player::UpdateRunInput(float deltaTime, const PlayerInput& input)
{
    tapTimeLeft = std::max(0.0f, tapTimeLeft - std::max(0.0f, deltaTime));
    if (playerHealth <= 0)
    {
        ClearRunInput();
        return;
    }
    if (input.left && input.right)
    {
        lastTapDirection = tapTimeLeft = runningDirection = 0.0f; // 两个方向同时按下不猜测跑向哪里
    }
    else
    {
        if ((runningDirection < 0 && !input.left) || (runningDirection > 0 && !input.right))
            runningDirection = 0.0f; // 松开第二次按住的方向键，就结束跑步
        float pressed = 0.0f;
        if (input.leftPressed && input.left && !previousLeft)
            pressed = -1.0f;
        if (input.rightPressed && input.right && !previousRight)
            pressed = 1.0f;
        if (pressed != 0.0f)
        {
            bool sameDirection = pressed == lastTapDirection;
            runningDirection = sameDirection && tapTimeLeft > 0.0f ? pressed : 0.0f;
            lastTapDirection = pressed;
            tapTimeLeft = GameConfig::RunDoubleTapWindow;
        }
    }
    previousLeft = input.left;
    previousRight = input.right; // A和左箭头都按住时，另按同向别名不会被当成第二次点击
}

void Player::SetCarrying(bool value)
{
    carrying = value;
    if (!value)
        return;
    kickTimeLeft = parryTimeLeft = dashTimeLeft = dashInvincibleTime = 0.0f;
    kickConnected = false; // 举怪时关闭旧脚框/盾窗/滑铲，不影响跳跃、重力和双击跑步
}

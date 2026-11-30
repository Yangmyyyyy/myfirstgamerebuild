#include "Player.h"
#include "World.h"
#include "Collision.h"
#include "Combat.h"
#include "Enemy.h"

void Player::Update(float deltaTime, const PlayerInput& input, const World& world, Combat& combat, const Enemy& enemy)
{
    const auto& platforms = world.GetPlatforms(); // 引用地图，不复制所有平台
    float playercurSpeed = GameConfig::WalkSpeed;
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
        hurtTimeLeft -= deltaTime; // 此计时只管外观；红块的控制限制由knockbackTimeLeft决定。
        if (hurtTimeLeft < 0.0f) hurtTimeLeft = 0.0f;
    }
    directionX = 0.0f;
    if (knockbackTimeLeft > 0.0f)
    {
        knockbackTimeLeft -= deltaTime;
        if (knockbackTimeLeft <= 0.0f)
        {
            knockbackTimeLeft = 0.0f;
            knockbackSpeedX = 0.0f;
        }
    }

    if (input.running)
        playercurSpeed = GameConfig::RunSpeed;
    else
        playercurSpeed = GameConfig::WalkSpeed;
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

    if (playerHealth <= 0)
    {
        parryTimeLeft = 0.0f; // 死亡后清除弹反
    }
    else if (input.parryPressed && parryTimeLeft <= 0.0f && knockbackTimeLeft <= 0.0f)
    {
        parryTimeLeft = GameConfig::ParryDuration; // 按K开启一次弹反，不要求敌人亮蓝光
        combat.Cancel(); // 弹反发动时，取消普通攻击和连击预约
    }

    if (parryTimeLeft <= 0.0f && knockbackTimeLeft <= 0.0f)
    {
        combat.TryStart(input.attackPressed, playerHealth > 0, dashTimeLeft, facingDirection);
        // 没在弹反时，才允许处理普通攻击输入
    }
    if (playerHealth > 0 && !combat.IsAttacking() && parryTimeLeft <= 0.0f && knockbackTimeLeft <= 0.0f)
        // 活着且没有攻击/弹反/击飞时，才接受移动、转向和跳跃输入
    {
        if (input.jumpPressed &&
            (isGrounded || coyoteTimeLeft > 0 || airJumpsLeft > 0))
        {
            if (!isGrounded && coyoteTimeLeft <= 0)
            {
                airJumpsLeft -= 1; // 已离地且宽限结束，才消耗空中跳跃次数
            }

            velocityY = -GameConfig::JumpSpeed;  // 设置起跳速度
            isGrounded = false;   // 起跳后进入空中状态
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
    if (input.dashPressed && dashCooldown <= 0 && playerHealth > 0 && knockbackTimeLeft <= 0.0f)
    {
        dashTimeLeft = GameConfig::DashDuration; // 设置冲刺持续时间
        dashCooldown = GameConfig::DashCooldown; // 设置冲刺冷却时间
        dashInvincibleTime = GameConfig::DashInvincibleTime; // 设置冲刺无敌时间
        dashDirection = facingDirection; // 发动时复制当前面向，锁定本次冲刺方向
        combat.Cancel(); // 冲刺成功发动，调用这个对象的取消攻击功能
    }
    // 每轴先尝试移动，再将矩形贴到挡路平台的表面。
    float moveX = directionX * playercurSpeed * deltaTime; // 默认使用普通横移

    if (knockbackTimeLeft > 0.0f && playerHealth > 0)
        moveX = knockbackSpeedX * deltaTime; // 红块击飞短暂接管横移，按住方向键也不会抵消
    else if (dashTimeLeft > 0 && playerHealth > 0)
        moveX = dashDirection * GameConfig::DashSpeed * deltaTime; // 冲刺时改用锁定方向的位移
    else if (combat.IsAttacking() && playerHealth > 0 && isGrounded)
    {
        moveX = combat.GetAttackMoveX(deltaTime); // 地面攻击时自动前踏；普通方向输入仍锁定
    }

    bool hitWallOnX = Collision::MoveX(player, moveX, platforms.data(), static_cast<int>(platforms.size()));
    if (hitWallOnX && moveX != 0) dashTimeLeft = 0.0f; // 碰撞工具报告结果，玩法决定停止冲刺
    velocityY += GameConfig::Gravity * deltaTime; // 重力先改变纵向速度
    Collision::VerticalResult vertical = Collision::MoveY(player, velocityY * deltaTime,
        platforms.data(), static_cast<int>(platforms.size()));
    isGrounded = vertical.landed;
    if (vertical.hit) velocityY = 0.0f;
    if (isGrounded) airJumpsLeft = GameConfig::AirJumps;
    // 矩形用左上角定位：右边是 x+width，脚底是 y+height。
    if (player.x < 0)
        player.x = 0;
    if (player.x > world.GetWidth() - player.width)
        player.x = world.GetWidth() - player.width; // 限制在关卡右端
    if (player.y < 0)
    {
        player.y = 0;
        if (velocityY < 0)
            velocityY = 0.0f; // 顶到窗口顶部，停止上升
    }
    if (!world.IsTutorial() && player.y >= GameConfig::ScreenHeight - player.height) // 教学图允许掉出屏幕，由安全点复位处理
    {
        player.y = GameConfig::ScreenHeight - player.height;
        velocityY = 0.0f; // 底部边界也必须同时修正速度
        isGrounded = true;
        airJumpsLeft = GameConfig::AirJumps; // 剩余空中跳跃次数，落地后恢复为 1
    }
    if (playerHealth <= 0 )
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
    playerHealth = GameConfig::PlayerMaxHealth; // 恢复已有复位规则，不重新加载图片
    parryTimeLeft = 0.0f; // 重开后清除上一局的弹反剩余时间
    player.x = spawn.x; // 从当前关卡取得出生坐标，教学图与正式图互不混用
    player.y = spawn.y;
    frameStartX = spawn.x;
    knockbackTimeLeft = 0.0f;
    knockbackSpeedX = 0.0f;
    directionX = 0.0f;
    facingDirection = 1.0f;
    dashDirection = 1.0f;
    isGrounded = false;
    damageCooldown = 0.0f;
    hurtTimeLeft = 0.0f; // 重开清掉上一次受击外观
    velocityY = 0.0f;
    dashTimeLeft = 0.0f;
    dashCooldown = 0.0f;
    dashInvincibleTime = 0.0f;
    airJumpsLeft = GameConfig::AirJumps;
    coyoteTimeLeft = 0.0f;
}

void Player::TakeDamage(int amount)
{
    if (damageCooldown <= 0 && dashInvincibleTime == 0)
    {
        playerHealth -= amount;
        if (playerHealth < 0) playerHealth = 0;
        damageCooldown = GameConfig::DamageCooldown;
        hurtTimeLeft = playerHealth > 0 && amount > 0 ? GameConfig::PlayerHurtDuration : 0.0f;
        // 只有这次伤害通过无敌/冷却检查且未死亡，才触发原版受击姿势。
    }
}

const Rectangle& Player::GetBounds() const { return player; }
int Player::GetHealth() const { return playerHealth; }
bool Player::IsDead() const { return playerHealth <= 0; }
bool Player::IsParrying() const
{
    return parryTimeLeft > 0.0f; // 剩余时间大于0返回true，否则返回false
}
bool Player::IsGrounded() const { return isGrounded; }
float Player::GetDashTimeLeft() const { return dashTimeLeft; }
float Player::GetVelocityY() const { return velocityY; }
float Player::GetFacingDirection() const { return facingDirection; }

PlayerVisualState Player::GetVisualState(bool running) const
{
    PlayerVisualState state;
    state.dead = IsDead();
    state.grounded = isGrounded;
    state.moving = directionX != 0 && player.x != frameStartX;
    state.running = running;
    state.velocityY = velocityY;
    state.facingDirection = facingDirection;
    state.dashDirection = dashDirection;
    state.dashTimeLeft = dashTimeLeft;
    state.dashInvincibleTime = dashInvincibleTime;
    state.damageCooldown = damageCooldown;
    state.hurtTimeLeft = hurtTimeLeft; // 将真实受伤产生的外观计时交给PlayerVisual
    state.parryTimeLeft = parryTimeLeft; // 把玩家的弹反剩余时间复制到外观信息中
    return state; // 只给外观一份快照，它不能通过这份数据改玩家
}

// Day11 助手代做：攻击前踏是实际碰撞矩形位移，复用MoveX挡墙；冲刺取消后不会叠加前踏。
// 空中不额外推动，重力/跳跃继续按原规则；每段结束/取消后不保留待补偿的前踏距离。

// Day12：已移除身体接触敌人时的扣血调用；平台碰撞仍正常，TakeDamage留给真正攻击命中。

// 重做Day12复盘（2026-11-29至30）：用户按提示编写弹反计时与查询，原受击图由助手接入。
// hurtTimeLeft只控制0.18秒受击姿势；damageCooldown控制1秒受伤保护，没有新增受击禁止位移。
// parryTimeLeft是成员，保存跨帧的剩余秒数；先减旧时间，再接受K的新发动，进行中不刷新。
// K不要求敌人亮蓝光；存活时启动0.5秒窗口并Cancel普通攻击，窗口内不接J。
// IsParrying只返回“剩余时间>0”的比较结果，不启动动作、不自动检测武器。
// GetVisualState把真实计时复制给外观快照；Reset和死亡更新清除计时。
// 当前弹反没有禁止左右移动/转向/跳跃，和冲刺同时输入的最终互斥规则留待下一阶段。


bool Player::IsDashInvincible() const { return dashInvincibleTime > 0.0f; }
bool Player::IsBeingKnockedBack() const { return knockbackTimeLeft > 0.0f; }

void Player::ApplyTutorialKnockback(float direction)
{
    if (IsDead() || IsDashInvincible() || IsBeingKnockedBack()) return;
    knockbackTimeLeft = GameConfig::TutorialKnockbackDuration;
    knockbackSpeedX = direction * GameConfig::TutorialKnockbackSpeed;
    velocityY = -GameConfig::TutorialKnockbackUpSpeed;
    isGrounded = false;
    coyoteTimeLeft = 0.0f;
    dashTimeLeft = 0.0f;
    parryTimeLeft = 0.0f;
    hurtTimeLeft = GameConfig::PlayerHurtDuration; // 复用受击姿势，但完全不扣血
}

void Player::RespawnAt(Vector2 position)
{
    int savedHealth = playerHealth; // 跌落只重置运动，不恢复满血，也不扣血
    Reset(position);
    playerHealth = savedHealth;
}

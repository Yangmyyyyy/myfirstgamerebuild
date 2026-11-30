#pragma once
#include "raylib.h"
#include "GameConfig.h"
#include "PlayerInput.h"
#include "PlayerVisual.h"
class World;
class Combat;
class Enemy;

// 保存玩法状态：输入响应、重力、跳跃、冲刺、受伤和复位。动画交给PlayerVisual。
class Player
{
public:
    void Update(float deltaTime, const PlayerInput& input, const World& world, Combat& combat, const Enemy& enemy);
    void Reset(Vector2 spawn = {(GameConfig::ScreenWidth - GameConfig::PlayerWidth) / 2.0f,
        (GameConfig::ScreenHeight - GameConfig::PlayerHeight) / 2.0f}); // 按当前关卡出生点重开；省略参数仍用原出生点
    void TakeDamage(int amount);
    void ApplyTutorialKnockback(float direction); // 只击飞，不调用TakeDamage
    void RespawnAt(Vector2 position); // 跌落复位保留当前血量
    bool IsDashInvincible() const;
    bool IsBeingKnockedBack() const;
    const Rectangle& GetBounds() const;
    int GetHealth() const;
    bool IsDead() const;
    bool IsParrying() const; // 查询玩家当前是否处于弹反有效时间内，不修改玩家数据
    bool IsGrounded() const;
    float GetDashTimeLeft() const;
    float GetVelocityY() const;
    float GetFacingDirection() const;
    PlayerVisualState GetVisualState(bool running) const;
private:
    Rectangle player = { (GameConfig::ScreenWidth - GameConfig::PlayerWidth) / 2,
        (GameConfig::ScreenHeight - GameConfig::PlayerHeight) / 2,
        GameConfig::PlayerWidth, GameConfig::PlayerHeight };
    int playerHealth = GameConfig::PlayerMaxHealth;
    float parryTimeLeft = 0.0f; // 弹反有效时间还剩多少秒，0表示当前没有弹反
    float facingDirection = 1.0f;
    float velocityY = 0.0f;
    bool isGrounded = false;
    int airJumpsLeft = GameConfig::AirJumps;
    float coyoteTimeLeft = 0.0f;
    float hurtTimeLeft = 0.0f; // 普通受伤或红块击飞时短暂显示原版受击姿势
    float damageCooldown = 0.0f;
    float dashTimeLeft = 0.0f;
    float dashCooldown = 0.0f;
    float dashDirection = 1.0f;
    float dashInvincibleTime = 0.0f;
    float knockbackTimeLeft = 0.0f; // 红块击飞的剩余控制时间
    float knockbackSpeedX = 0.0f; // 击飞横向速度，不与普通输入或冲刺叠加
    float directionX = 0.0f; // 本帧输入结果，用于动画判断
    float frameStartX = 0.0f;
};

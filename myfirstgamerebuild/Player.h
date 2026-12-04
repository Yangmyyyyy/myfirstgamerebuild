#pragma once
#include "raylib.h"
#include "GameConfig.h"
#include "PlayerInput.h"
#include "PlayerVisual.h"
#include "HitFeedback.h"
class World;
class Combat;

// 保存玩法状态：输入响应、重力、跳跃、冲刺、受伤和复位。动画交给PlayerVisual。
class Player
{
public:
    void Update(float deltaTime, const PlayerInput& input, const World& world, Combat& combat);
    void Reset(Vector2 spawn = {(GameConfig::ScreenWidth - GameConfig::PlayerWidth) / 2.0f,
                                (GameConfig::ScreenHeight - GameConfig::PlayerHeight) /
                                    2.0f}); // 按当前关卡出生点重开；省略参数仍用原出生点
    void TakeDamage(int amount, float pushDirection = 0.0f); // 方向由实际来袭者提供，0时退向当前面向的反方向
    void ClearRunInput(); // 暂停/切图/死亡时清双击记录，避免跨场景误触发
    bool IsRunning() const { return runningDirection != 0.0f; }
    bool IsCarrying() const { return carrying; }
    void SetCarrying(bool value);
    float GetKickDirection() const { return kickDirection; }
    void RespawnAt(Vector2 position); // 切图或跌落复位：清动作、换位置，保留当前血量
    const Rectangle& GetBounds() const;
    int GetHealth() const;
    bool IsDead() const;
    bool IsKicking() const; // 查询踢击是否还在进行
    bool IsKickActive() const; // 只有腿伸出的短窗口允许打断施法
    Rectangle GetKickBox() const; // 按发动时锁定的方向，取得当前踢击矩形
    bool HasKickConnected() const { return kickConnected; }
    void MarkKickConnected() { kickConnected = true; } // 同一次踢击只结算一次接触
    bool IsParrying() const; // 查询玩家当前是否处于弹反有效时间内，不修改玩家数据
    bool IsGrounded() const;
    float GetDashTimeLeft() const;
    bool ConsumeJumpStarted(); // 取走一次成功起跳通知，不是查询是否按住Space
    bool ConsumeLanded(); // 取走一次真正落地通知，站着不重复产生
    bool ConsumeDashStarted(); // 取走本帧成功发动滑铲的通知；同一次发动只返回一次true
    float GetVelocityY() const;
    float GetFacingDirection() const;
    PlayerVisualState GetVisualState() const; // 跑步和受击偏移都读取真实玩家状态

private:
    bool carrying = false; // 动作限制来自搬运状态，不来自某张动画图
    void UpdateRunInput(float deltaTime, const PlayerInput& input);
    float lastTapDirection = 0.0f;
    float tapTimeLeft = 0.0f;
    float runningDirection = 0.0f;
    bool previousLeft = false;
    bool previousRight = false;
    HitFeedback hitFeedback;
    Rectangle player = {(GameConfig::ScreenWidth - GameConfig::PlayerWidth) / 2,
                        (GameConfig::ScreenHeight - GameConfig::PlayerHeight) / 2, GameConfig::PlayerWidth,
                        GameConfig::PlayerHeight};
    int playerHealth = GameConfig::PlayerMaxHealth;
    float kickTimeLeft = 0.0f; // 成员变量跨帧保存，Reset/死亡/取消时清零
    float kickDirection = 1.0f; // 踢击开始时锁定方向，过程中不转身
    bool kickConnected = false;
    float parryTimeLeft = 0.0f; // 弹反有效时间还剩多少秒，0表示当前没有弹反
    float facingDirection = 1.0f;
    float velocityY = 0.0f;
    bool isGrounded = false;
    int airJumpsLeft = GameConfig::AirJumps;
    float coyoteTimeLeft = 0.0f;
    float hurtTimeLeft = 0.0f; // 普通受伤时短暂显示原版受击姿势
    float damageCooldown = 0.0f;
    bool jumpStarted = false;
    bool landed = false;
    bool dashStarted = false; // 只记录发动事件，不代表整段滑铲持续状态
    float dashTimeLeft = 0.0f;
    float dashCooldown = 0.0f;
    float dashDirection = 1.0f;
    float dashInvincibleTime = 0.0f;
    float directionX = 0.0f; // 本帧输入结果，用于动画判断
    float frameStartX = 0.0f;
};

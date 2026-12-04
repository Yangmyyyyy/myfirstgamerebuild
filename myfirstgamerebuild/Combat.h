#pragma once
#include "raylib.h"
#include <vector> // 保存本段已经命中过的敌人，支持多只同时在场
class Player; // 前置声明：这里只需要知道有这个类型，避免头文件互相包含
class Enemy;
class Boss; // 这里只声明类型，实际受伤功能在Boss.cpp实现

// 成功弹反当刻的表现通知：位置属于世界坐标，不保存玩家或敌人的引用。
struct ParryImpact
{
    Vector2 position = {};
    float direction = 1.0f; // 火花朝向：从玩家指向被弹开的敌人
};

// 保存三连击计时、方向、预约和每段一次命中；已有生效窗口与敌人命中时的弹反分支。
class Combat
{
public:
    void UpdateTimers(float deltaTime);
    void TryStart(bool pressed, bool playerAlive, float dashTimeLeft, float facingDirection);
    void Cancel(); // 声明一个取消攻击的功能，不返回结果
    bool IsAttacking() const;
    bool ConsumeParryImpact(ParryImpact& impact); // 取出一次成功弹反的接触位置，供火花使用
    bool ConsumeSwingStarted(); // 本段首次进入生效窗口时返回true，第二次读取就是false
    bool IsAttackActive() const; // 声明：判断攻击是否处于伤害生效阶段，返回true或false
    float GetTimeLeft() const;
    float GetAttackMoveX(float deltaTime) const; // 查询本帧攻击前踏位移，沿发动时锁定的方向
    int GetComboStep() const; // 声明：返回当前攻击段数，查询时不修改状态
    Rectangle GetAttackBox(const Rectangle& player) const;
    void DrawAttackBox(const Player& player) const;
    bool ResolvePlayerAttack(const Player& player, Enemy& enemy);
    bool ResolvePlayerAttack(const Player& player, Boss& boss); // 同名重载：Boss参数走BOSS的扣血规则
    bool ResolvePlayerKick(Player& player, Enemy& enemy); // 只有眩晕普通怪可以被踢飞
    bool ResolvePlayerKick(Player& player, Boss& boss); // 只踢断施法前摇，不扣血、不弹反蓝光
    bool ResolveBossSpell(Player& player, Boss& boss); // 红光法术不能弹反，实际接触才尝试20点伤害
    bool ResolveBossAttack(Player& player, Boss& boss); // BOSS蓝光砍击：实际接触后弹反/扣血二选一
    bool ResolveEnemyAttack(Player& player, Enemy& enemy); // 检查敌人挥刀，修改玩家血量和敌人命中记录
    // 普通小怪返回是否接收削韧命中；玩家/BOSS仍返回实际扣血，主循环据此播放音效
private:
    std::vector<ParryImpact> parryImpacts; // 一帧内两只怪都被弹反时，各自保留一次通知
    float attackTimeLeft = 0.0f;
    float attackDirection = 1.0f;
    std::vector<const Enemy*> hitEnemies; // 只记对象地址，不复制敌人或纹理；新段/取消时清空
    bool hasHitBoss = false; // 当前只有一个BOSS，每段攻击只允许伤它一次
    bool swingSoundPlayed = false; // 每一段只报告一次空挥音效，和是否命中分开记录
    int comboStep = 0; // 当前攻击段数：0表示没有连击，1第一刀、2横劈、3下蹲横扫
    bool attackQueued = false; // 是否已经预约下一段攻击：初始没有预约
};

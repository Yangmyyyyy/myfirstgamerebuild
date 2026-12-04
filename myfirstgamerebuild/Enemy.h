#pragma once
#include "raylib.h"
#include "GameConfig.h"
#include "HitFeedback.h"
#include "EnemyVisual.h" // 独立的哥布林动画模块
class World; // 前置声明：告诉编译器，World是一个类

// Day12：巡逻、限时追击、主动攻击与单刀一次结算已接入；视觉由EnemyVisual负责。
class Enemy
{
public:
    void Load(const char* resourceDirectory); // 窗口创建后加载哥布林素材
    void Unload(); // 窗口关闭前释放纹理
    void Reset(Vector2 spawn = {250, 350}, bool stationary = false); // 传入当前关卡出生点；省略参数仍使用原关卡位置
    const Rectangle& GetBounds() const;
    bool IsDead() const { return !alive; }
    bool IsStaggered() const { return alive && staggerTimeLeft > 0.0f; }
    int GetPoise() const { return poise; }
    float GetStaggerTimeLeft() const { return staggerTimeLeft; }
    bool IsCarried() const { return carried; }
    bool IsLaunched() const { return launched; }
    bool TryCarry();
    void FollowCarrier(Vector2 center);
    void Launch(Vector2 initialVelocity); // 扔出/踢飞只给予初速度，后续由物理推进
    void ReleaseAt(Vector2 position, Vector2 initialVelocity);
    Rectangle GetAttackBox() const; // 返回攻击矩形，查询时不修改敌人状态
    bool IsAttackActive() const; // 返回当前是否处于伤害生效阶段
    bool HasHitPlayer() const; // 查询：这一刀是否已经命中过玩家
    void MarkPlayerHit(); // 修改：把这一刀记为已经命中过
    bool TakePoiseDamage(int amount, float pushDirection = 0.0f); // 普攻只削韧，返回是否真实接收这次攻击
    void OnParried(); // 敌人被成功弹反后，停止当前攻击并播放受击反应
    bool ConsumeSwingStarted(); // 这一刀首次进入真正出刀生效阶段，报告一次空挥
    bool ConsumeStaggerStarted(); // 取出一次破防开始事件，并立即清除，避免每帧重播音效
    void Draw() const;
    bool Update(float deltaTime, const World& world,
                const Rectangle& playerBounds); // 更新敌人；地面步态跨过落脚帧时返回true
private:
    void StopAttack();
    void BeginStagger();
    void DieFromFall();
    void UpdateLaunched(float deltaTime, const World& world);
    bool alive = true;
    bool carried = false;
    bool launched = false;
    float velocityX = 0.0f;
    float fallPeakFeet = 390.0f; // 默认身体(250,350,40,40)的脚底；Reset按出生点重设
    bool stationaryTraining = false; // 教学怪不巡逻、不追击，仅在近距离反复出刀
    HitFeedback hitFeedback;
    EnemyVisual visual; // 助手代做：外观不混进用户写的巡逻/追击判断
    Rectangle body = {250, 350, 40, 40};

    int poise = GameConfig::EnemyMaxPoise; // 当前韧性：创建敌人时，从最大韧性开始
    float staggerTimeLeft = 0.0f; // 剩余眩晕现实秒数，初始0表示没有眩晕
    bool staggerStarted = false; // 只在进入破防时置true，交给主循环播放一次声音
    float facingDirection = 1.0f; // 敌人面向：1向右，-1向左
    float patrolTimeLeft = GameConfig::EnemyPatrolDuration; // 出生后先行走2秒
    bool isPatrolWaiting = false; // false表示正在走，true表示原地等待
    float velocityY = 0.0f; // 敌人的纵向速度，单位像素/秒；初始没有向上或向下的速度
    bool canSeePlayer = false; // 保存索敌结果，让Update更新、Draw读取；初始未发现玩家
    bool isChasing = false; // 是否正在追击；初始没有追击
    float chaseTimeLeft = 0.0f; // 本次追击还剩多少秒，初始没有追击
    bool isWindingUp = false; // 是否正在准备攻击，初始没有准备
    float windupTimeLeft = 0.0f; // 攻击准备还剩多少秒，初始为0
    bool isAttacking = false; // 是否正在出刀，初始没有攻击
    float attackTimeLeft = 0.0f; // 本次出刀剩余秒数
    bool swingSoundPlayed = false; // 每刀自己的声音记录，与这一刀是否命中玩家分开
    bool hasHitPlayer = false; // 当前这一刀是否已经命中过玩家，初始没有
};

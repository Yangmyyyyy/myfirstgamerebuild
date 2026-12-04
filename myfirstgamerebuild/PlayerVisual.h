#pragma once // 防止头文件在一个编译单元内重复定义
#include "raylib.h"

// 主循环提供的“外观快照”：只告诉动画现在发生了什么，不负责修改玩法。
struct PlayerVisualState
{
    Vector2 hitOffset = {}; // 只传给绘制的抖动，不修改真实身体矩形
    bool carrying = false;
    bool dead = false; // 玩家是否死亡
    bool grounded = false; // 脚下是否有支撑
    bool moving = false; // 有移动输入，并且这一帧真的产生了横移
    bool running = false; // 是否双击方向后保持跑步
    float velocityY = 0.0f; // 判断空中是在上升还是下落
    float facingDirection = 1.0f;
    float dashDirection = 1.0f; // 冲刺发动时锁定的方向
    float dashTimeLeft = 0.0f;
    float dashInvincibleTime = 0.0f;
    float hurtTimeLeft = 0.0f; // 受击姿势剩余显示时间
    float kickTimeLeft = 0.0f; // 真实玩法计时的副本，外观不自己发动踢击
    float parryTimeLeft = 0.0f; // 供动画模块读取的弹反剩余时间，0表示没有弹反
    float damageCooldown = 0.0f;
    bool attacking = false; // 是否正在攻击，供动画模块选择攻击动作
    float attackTimeLeft = 0.0f; // 本次攻击剩余时间，后面用于计算播放到哪一帧
    int comboStep = 0; // 外观快照里的攻击段数，用来选择第一刀、第二刀或下蹲横扫
};

// 只管理角色外观；移动、碰撞、血量与攻击由Player和Combat处理。
class PlayerVisual
{
public: // 外部使用这些函数；main不需要知道内部怎样截帧和选图
    PlayerVisual() = default; // 使用下面各成员的默认初始值创建对象
    PlayerVisual(const PlayerVisual&) = delete; // 纹理由这个对象独有，避免复制后重复释放
    PlayerVisual& operator=(const PlayerVisual&) = delete;

    void Load(const char* resourceDirectory); // InitWindow之后调用一次，加载图片
    bool Update(float deltaTime, const PlayerVisualState& state); // 推进动画；本帧跨过落脚帧时返回true
    void Draw(const Rectangle& player) const; // 镜头模式内绘制，只读取玩家位置
    Vector2 GetParrySparkOrigin(const Rectangle& player, Vector2 contact, float direction) const;
    void Unload(); // CloseWindow之前释放；清空句柄，重复调用也不会再次释放
    const char* GetMotionName() const; // F1调试文字使用
    int GetFrameCount() const; // 调试界面读取当前动作的实际总帧数
    int GetFrame() const; // 当前帧从0开始；行走/跑步12帧，其余已接入动作8帧

private: // 数据归对象自己管理，类外通过函数使用它们
    enum class Motion
    {
        Idle,
        Walk,
        Run,
        Dash,
        Rise,
        Fall,
        Land,
        Dead,
        AttackChop,
        AttackSlash,
        AttackThrust,
        Hurt,
        Parry,
        Kick // 新增踢击动作值，不改变旧动作编号
    };
    Texture2D heroTextures[13] = {}; // 保存13张动作图集，下标0～12；11为弹反，12为踢击
    Shader paletteShader = {}; // 只负责外观颜色统一，不改原始图集
    bool paletteReady = false;
    int clothGainLocation = -1;
    int leatherGainLocation = -1;
    int skinGainLocation = -1;
    int referenceModeLocation = -1; // 行走保留原色，其余映射到同一色板
    float animationTime = 0.0f;
    float locomotionPhase = 0.0f; // 行走/跑步共用0到1的步态进度，切换时不重新迈第一步
    float landingTimeLeft = 0.0f; // 仅控制落地缓冲外观，不锁定玩家操作
    Motion motion = Motion::Idle;
    Motion previousAnimation = Motion::Idle;
    int animation = 0;
    int frame = 0;
    bool grounded = false;
    float lookDirection = 1.0f;
    bool carrying = false;
    void DrawCarryPose(const Rectangle& player) const;
    Vector2 hitOffset = {};
    Color tint = WHITE;
};

#pragma once
#include "raylib.h"

enum class BossMotion { Idle, Walk, Attack, Hurt, Death }; // 原有五动作枚举保留；施法由BossState独立计时

// 当前只接外观：帧播放、左右翻转和固定脚底；不在这里处理AI、HP或伤害。
class BossVisual
{
public:
    BossVisual() = default;
    BossVisual(const BossVisual&) = delete;
    BossVisual& operator=(const BossVisual&) = delete; // 纹理只由这个对象释放一次
    bool Load(const char* resourceDirectory);
    void Unload();
    void SetMotion(BossMotion next, bool restart = false);
    void Update(float deltaTime);
    void Draw(Vector2 feet, float facing) const;
    bool IsMagicReady() const { return magicReady; }
    void DrawCast(Vector2 feet, float facing, int frame, bool warning) const;
    void DrawMelee(Vector2 feet, float facing, int frame, bool warning) const;
    void DrawStaggered(Vector2 feet, float facing, float timeLeft) const; // 原12帧+头顶星星
    void DrawSpell(const Rectangle& player, int frame) const; // 全动画可见底边对齐当前玩家脚底
    Vector2 GetSpellAnchor() const { return spellAnchor; } // 原图内固定锚点，预览/检查使用
    bool IsFinished() const; // 查询非循环动作是否已经完整播完
    bool IsReady() const { return ready; }
    BossMotion GetMotion() const { return motion; }
    int GetFrame() const;
    int GetFrameCount() const;
private:
    Texture2D textures[5][10] = {}; // 每个动作最多10帧，保留原单帧图，不重新生成角色
    Texture2D castTextures[8] = {}; // 第9帧不用，按用户指定的1～8帧播放
    Texture2D spellTextures[16] = {};
    Texture2D staggerTexture = {}; // 用户指定图集，12格140×93
    bool magicReady = false;
    Vector2 spellAnchor={70.0f,93.0f}; // Load时按16帧透明边界求全动画固定中心/底部
    BossMotion motion = BossMotion::Idle;
    float elapsed = 0.0f;
    bool ready = false;
};

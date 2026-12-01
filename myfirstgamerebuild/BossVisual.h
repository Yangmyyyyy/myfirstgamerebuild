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
    void DrawSpell(const Rectangle& player, int frame) const; // 每帧读最新玩家头顶，不存施法时的旧坐标
    bool IsFinished() const; // 查询非循环动作是否已经完整播完
    bool IsReady() const { return ready; }
    BossMotion GetMotion() const { return motion; }
    int GetFrame() const;
    int GetFrameCount() const;
private:
    Texture2D textures[5][10] = {}; // 每个动作最多10帧，保留原单帧图，不重新生成角色
    Texture2D castTextures[8] = {}; // 第9帧不用，按用户指定的1～8帧播放
    Texture2D spellTextures[16] = {};
    bool magicReady = false;
    BossMotion motion = BossMotion::Idle;
    float elapsed = 0.0f;
    bool ready = false;
};

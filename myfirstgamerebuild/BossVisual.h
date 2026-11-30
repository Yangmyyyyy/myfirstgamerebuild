#pragma once
#include "raylib.h"

enum class BossMotion { Idle, Walk, Attack, Hurt, Death }; // 暂不加入Cast/Spell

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
    bool IsReady() const { return ready; }
    BossMotion GetMotion() const { return motion; }
    int GetFrame() const;
    int GetFrameCount() const;
private:
    Texture2D textures[5][10] = {}; // 每个动作最多10帧，保留原单帧图，不重新生成角色
    BossMotion motion = BossMotion::Idle;
    float elapsed = 0.0f;
    bool ready = false;
};

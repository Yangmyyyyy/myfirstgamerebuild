#pragma once
class KeyPrompts; // 只声明类型，实际图标绘制在.cpp中调用
#include "BossVisual.h"
#include "PlayerVisual.h"
class World;
struct BossPreviewInput
{
    int action = -1; // -1不切换；0～4分别是五个动作
    float facing = 0.0f; // 0保留朝向，-1向左，1向右
    bool replay = false;
};
BossPreviewInput ReadBossPreviewInput();

// 独立动作预览：暂停原战斗，不移动真实玩家，不修改敌人状态。
class BossPreview
{
public:
    void Load(const char* resourceDirectory);
    void Unload();
    void Reset();
    void Update(float deltaTime,const BossPreviewInput& input);
    void Draw(const World& world,const Font& font,const KeyPrompts& prompts) const;
private:
    BossVisual visual;
    PlayerVisual referencePlayer; // 独立待机参照，不能改掉游戏中玩家正在播放的动作
    float facing=-1.0f;
};

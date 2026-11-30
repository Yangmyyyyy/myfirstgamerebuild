#pragma once
#include "raylib.h"
#include <array>

// 助手代做：用少量像素粒子表现钢铁相碰，不加载图片，也不改变角色模型。
class ParryEffects
{
public:
    void Spawn(Vector2 position, float direction); // 只在成功弹反的接触当帧调用
    void Update(float deltaTime); // 只消耗现实时间，不减慢角色或动画
    void Draw() const; // 在BeginMode2D内、角色绘制后调用
    void Clear(); // 重开、切图、返回标题时清理
private:
    struct Burst
    {
        Vector2 origin = {};
        float direction = 1.0f;
        float age = -1.0f; // 负数表示这个位置当前没有火花
    };
    std::array<Burst,4> bursts = {}; // 最多同时保留4次接触，不每帧创建大量对象
    int nextBurst = 0;
};

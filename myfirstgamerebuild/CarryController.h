#pragma once
#include "PlayerInput.h"
class Player;
class Enemy;
class World;
class Combat;
// 保存“正在举哪一只”，不让Player为了输入而依赖整套Enemy类。
class CarryController
{
public:
    bool HandleInput(const PlayerInput& input, Player& player, Enemy* enemies, int count, const World& world,
                     Combat& combat);
    void Follow(Player& player);
    void Clear(Player& player);
    void Draw() const;
    bool IsHolding() const { return held != nullptr; }

private:
    Enemy* held = nullptr; // Game里的固定数组地址稳定；切图/重试前Clear
};

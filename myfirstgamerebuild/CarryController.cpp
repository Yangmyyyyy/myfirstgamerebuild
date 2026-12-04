#include "CarryController.h"
#include "Player.h"
#include "Enemy.h"
#include "Combat.h"
#include "World.h"
#include <algorithm>
#include <cmath>

namespace
{
bool ClearBetween(const Rectangle& a, const Rectangle& b, const World& world)
{
    float ax = a.x + a.width / 2, ay = a.y + a.height / 2, bx = b.x + b.width / 2, by = b.y + b.height / 2;
    Rectangle corridor = {std::min(ax, bx), std::min(ay, by), std::fabs(ax - bx) + 1, std::fabs(ay - by) + 1};
    for (const auto& platform : world.GetPlatforms())
        if (CheckCollisionRecs(corridor, platform))
            return false;
    return true; // 不隔墙举怪
}
bool FreeBody(Rectangle body, const World& world)
{
    if (body.x < 0 || body.x + body.width > world.GetWidth() || body.y < 0)
        return false;
    for (const auto& platform : world.GetPlatforms())
        if (CheckCollisionRecs(body, platform))
            return false;
    return true;
}
} // namespace
bool CarryController::HandleInput(const PlayerInput& input, Player& player, Enemy* enemies, int count,
                                  const World& world, Combat& combat)
{
    if (!input.interactPressed || player.IsDead())
        return false;
    if (held)
    {
        float dir = player.GetFacingDirection();
        Rectangle release = held->GetBounds();
        // 从头顶原位投出；原位受阻时才寻找身前的同高有效位置，不把小怪塞进墙内。
        Rectangle front = {dir > 0 ? player.GetBounds().x + player.GetBounds().width + 4
                                   : player.GetBounds().x - release.width - 4,
                           release.y, release.width, release.height};
        if (!FreeBody(release, world) && FreeBody(front, world))
            release = front;
        if (!FreeBody(release, world))
            return true; // 没有释放空间时继续举着，E也不穿透到出口
        held->ReleaseAt({release.x, release.y}, {dir * GameConfig::EnemyThrowSpeed, -GameConfig::EnemyThrowLift});
        held = nullptr;
        player.SetCarrying(false);
        return true;
    }
    if (combat.IsAttacking() || player.IsParrying() || player.IsKicking() || player.GetDashTimeLeft() > 0)
        return false;
    const Rectangle& p = player.GetBounds();
    Enemy* nearest = nullptr;
    float best = GameConfig::CarryReach * GameConfig::CarryReach;
    for (int i = 0; i < count; ++i)
    {
        Enemy& enemy = enemies[i];
        if (!enemy.IsStaggered() || enemy.IsCarried())
            continue;
        Rectangle b = enemy.GetBounds();
        float dx = (b.x + b.width / 2) - (p.x + p.width / 2), dy = (b.y + b.height / 2) - (p.y + p.height / 2);
        float distance = dx * dx + dy * dy;
        if (distance <= best && ClearBetween(p, b, world))
        {
            best = distance;
            nearest = &enemy;
        }
    }
    Rectangle cargo = {p.x + p.width / 2 - 20, p.y + p.height - GameConfig::CarryHeight - 20, 40, 40};
    Rectangle lift = {cargo.x, cargo.y, cargo.width, p.y+p.height-cargo.y};
    if (!nearest || !FreeBody(lift, world) || !nearest->TryCarry())
        return false;
    held = nearest;
    combat.Cancel();
    player.SetCarrying(true);
    Follow(player);
    return true;
}
void CarryController::Follow(Player& player)
{
    if (!held)
        return;
    if (player.IsDead() || held->IsDead() || !player.IsCarrying())
    {
        Clear(player);
        return;
    }
    const Rectangle& p = player.GetBounds();
    held->FollowCarrier({p.x + p.width / 2, p.y + p.height - GameConfig::CarryHeight});
}
void CarryController::Clear(Player& player)
{
    if (held && !held->IsDead())
        held->Launch({0, 0}); // 死亡/掉坑先放下，再清引用，不遗留永远暂停的小怪
    held = nullptr;
    player.SetCarrying(false);
}
void CarryController::Draw() const
{
    if (held)
        held->Draw();
}

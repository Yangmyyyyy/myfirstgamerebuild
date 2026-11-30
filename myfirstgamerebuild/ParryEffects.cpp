#include "ParryEffects.h"
#include "GameConfig.h"
#include <algorithm>
#include <cmath>

namespace
{
    constexpr float Pixel = 2.0f; // 和角色使用相近的像素颗粒
    constexpr float FlashDuration = 0.048f; // 接触当帧最亮，约三帧内收掉亮芯
    constexpr Color Copper = { 210, 101, 22, 255 };
    constexpr Color Gold = { 255, 187, 48, 255 };
    constexpr Color HotGold = { 255, 221, 103, 255 };
    constexpr Color WhiteGold = { 255, 248, 204, 255 };

    struct Spark
    {
        float lead; // 出生时已经飞出的距离，接触首帧能看到喷射
        float speed;
        float slope; // 负数向上，正数向下
        float length;
        float lifetime;
    };

    // 不同长度的碎屑组成窄扇面，长线集中在敌人武器来侧。
    constexpr Spark MainSparks[] = {
        {24, 745, -.13f, 24, .22f}, {21, 690, -.26f, 19, .21f},
        {16, 560, -.42f, 16, .18f}, {15, 460, -.63f, 12, .17f},
        {12, 350, -.88f, 9, .14f},  {23, 665,  .00f, 23, .24f},
        {18, 580,  .10f, 18, .20f}, {16, 500,  .26f, 13, .18f},
        {10, 370,  .45f, 10, .14f}, {11, 460, -.48f, 5, .23f},
        {14, 530, -.07f, 6, .22f},  {10, 350,  .14f, 5, .21f},
        {8,  300, -.72f, 5, .16f},  {9,  450, -.32f, 5, .19f}
    };
    constexpr Spark ReboundSparks[] = {
        {7, 170, -.40f, 5, .11f}, {5, 125, .38f, 4, .10f},
        {6, 150, -.80f, 4, .09f}
    };

    void Dot(Vector2 position, Color color, float size = Pixel)
    {
        float x = std::round(position.x / Pixel) * Pixel;
        float y = std::round(position.y / Pixel) * Pixel;
        DrawRectangleRec({ x - size / 2, y - size / 2, size, size }, color);
    }

    void PixelRay(Vector2 tail, Vector2 tip, Color color, float width = Pixel)
    {
        float dx = tip.x - tail.x;
        float dy = tip.y - tail.y;
        int steps = static_cast<int>(std::max(std::fabs(dx), std::fabs(dy)) / Pixel) + 1;
        for (int i = 0; i <= steps; ++i)
        {
            float t = static_cast<float>(i) / steps;
            Dot({ tail.x + dx * t, tail.y + dy * t }, color, width);
        }
    }

    void DrawSpark(Vector2 origin, float direction, float age, const Spark& spark)
    {
        if (age >= spark.lifetime) return;
        float remaining = 1.0f - age / spark.lifetime;
        float travel = spark.lead + spark.speed * age / (1.0f + 5.0f * age);
        float fall = 410.0f * age * age; // 火星先飞出，尾段才明显下坠
        float tailDistance = std::max(0.0f, travel - spark.length * remaining);
        float opacity = std::clamp(remaining * 1.8f, 0.0f, 1.0f);
        Vector2 tip = { origin.x + direction * travel, origin.y + spark.slope * travel + fall };
        Vector2 tail = { origin.x + direction * tailDistance, origin.y + spark.slope * tailDistance + fall };
        Vector2 middle = { (tail.x + tip.x) / 2, (tail.y + tip.y) / 2 };
        float width = spark.length >= 16 && age < .045f ? 2.0f * Pixel : Pixel;
        PixelRay(tail, tip, Fade(Copper, opacity * .85f), width);
        PixelRay(middle, tip, Fade(age < .08f ? HotGold : Gold, opacity));
        Dot(tip, Fade(age < .048f ? WhiteGold : Gold, opacity));
    }

    void DrawContactFlash(Vector2 origin, float direction, float age)
    {
        if (age >= FlashDuration) return;
        float strength = 1.0f - age / FlashDuration;
        // 金白亮芯只盖住相撞的盾沿，横向亮线和喷射指向同一侧。
        Vector2 from = { origin.x - direction * 7.0f * strength, origin.y + 2.0f };
        Vector2 to = { origin.x + direction * (9.0f + 15.0f * strength), origin.y - 4.0f };
        PixelRay(from, to, Fade(Gold, strength), 2.0f * Pixel);
        PixelRay(origin, { origin.x + direction * (8.0f + 6.0f * strength), origin.y - 2.0f },
            Fade(WhiteGold, strength));
        PixelRay({ origin.x - direction * 3.0f, origin.y + 5.0f * strength },
            { origin.x + direction * 3.0f, origin.y - 8.0f * strength }, Fade(HotGold, strength));
        Dot(origin, Fade(WhiteGold, strength), 3.0f * Pixel);
    }
}

void ParryEffects::Spawn(Vector2 position, float direction)
{
    bursts[nextBurst] = { position, direction < 0 ? -1.0f : 1.0f, 0.0f };
    nextBurst = (nextBurst + 1) % static_cast<int>(bursts.size()); // 池满时复用最早的位置
}

void ParryEffects::Update(float deltaTime)
{
    for (Burst& burst : bursts)
    {
        if (burst.age < 0.0f) continue;
        burst.age += std::max(0.0f, deltaTime);
        if (burst.age >= GameConfig::ParrySparkDuration) burst.age = -1.0f;
    }
}

void ParryEffects::Clear()
{
    for (Burst& burst : bursts) burst.age = -1.0f;
    nextBurst = 0;
}

void ParryEffects::Draw() const
{
    for (const Burst& burst : bursts)
    {
        if (burst.age < 0.0f) continue;
        for (const Spark& spark : MainSparks)
            DrawSpark(burst.origin, burst.direction, burst.age, spark);
        for (const Spark& spark : ReboundSparks)
            DrawSpark(burst.origin, -burst.direction, burst.age, spark);
        DrawContactFlash(burst.origin, burst.direction, burst.age);
    }
}

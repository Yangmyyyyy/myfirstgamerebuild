#pragma once
#include "raylib.h"
class Player;
class Boss;
class PlayerVisual;
class World;

// HUD现在持有头像/边框纹理，因此在原Hud模块内统一加载、绘制和释放。
class Hud
{
public:
    Hud() = default;
    Hud(const Hud&) = delete;
    Hud& operator=(const Hud&) = delete;
    void Load(const char* resourceDirectory);
    void Unload();
    void Draw(const Player& player, const Boss& boss, const PlayerVisual& visual,
        const World& world, bool showCollision, const Font& font) const;
private:
    void DrawHealthBar(Vector2 position, int health, int maximum) const;
    void DrawBossFrame(Rectangle destination) const;
    Texture2D portraitFrame = {};
    Texture2D healthFrame = {};
    Texture2D bossFrame = {};
    Texture2D hero = {};
    Shader emptyFrameShader = {}; // 绘制时去掉方框蓝底，原PNG不改。
};

#include "Hud.h"
#include "Player.h"
#include "Boss.h"
#include "PlayerVisual.h"
#include "GameConfig.h"
#include "GameText.h"
#include "World.h"
#include <algorithm>
#include <cmath>
#include <cstring>
#include <filesystem>

namespace
{
    Texture2D PixelTexture(const std::filesystem::path& path)
    {
        Texture2D result = LoadTexture(path.string().c_str());
        if (result.id != 0) SetTextureFilter(result,TEXTURE_FILTER_POINT);
        return result;
    }
}
void Hud::Load(const char* resourceDirectory)
{
    Unload();
    const std::filesystem::path root(resourceDirectory);
    const auto folder = root / "ui" / "hud";
    portraitFrame = PixelTexture(folder/"20240713dragonMapFrame.png");
    healthFrame = PixelTexture(folder/"20240709dragonBarA.png");
    bossFrame = PixelTexture(folder/"20240707dragon9SlicesA.png");
    hero = PixelTexture(root/"hero"/"free_knight"/"_Idle.png");
    emptyFrameShader = LoadShader(nullptr,(folder/"empty_frame.fs").string().c_str());
}
void Hud::Unload()
{
    for (Texture2D* texture : {&portraitFrame,&healthFrame,&bossFrame,&hero})
    {
        if (texture->id != 0) UnloadTexture(*texture);
        *texture = {};
    }
    if (IsShaderValid(emptyFrameShader)) UnloadShader(emptyFrameShader);
    emptyFrameShader = {};
}
void Hud::DrawHealthBar(Vector2 position, int health, int maximum) const
{
    if (healthFrame.id != 0)
        DrawTexturePro(healthFrame,{0,0,77,13},{position.x,position.y,154,26},{0,0},0,WHITE);
    // 原图第4～7行、第7～68列是无边框的内部区域；不会把金色装饰盖住。
    Rectangle inside = {position.x+14,position.y+8,124,8};
    DrawRectangleRec(inside,{37,27,49,255});
    float ratio = maximum > 0 ? static_cast<float>(health)/maximum : 0.0f;
    ratio = std::clamp(ratio,0.0f,1.0f);
    float width = std::round(inside.width*ratio);
    if (width > 0.0f)
    {
        DrawRectangleRec({inside.x,inside.y,width,inside.height},{203,48,64,255});
        DrawRectangleRec({inside.x,inside.y,width,2},{249,107,102,255});
    }
}
void Hud::DrawBossFrame(Rectangle destination) const
{
    if (bossFrame.id == 0 || !IsShaderValid(emptyFrameShader))
    {
        DrawRectangleLinesEx(destination,2,{249,212,47,255});
        return;
    }
    // 保留原图四角和边缘，Shader只丢弃原图纯蓝背景色，内部保持透明。
    NPatchInfo patch = {{0,0,144,144},32,32,32,32,NPATCH_NINE_PATCH};
    BeginShaderMode(emptyFrameShader);
    DrawTextureNPatch(bossFrame,patch,destination,{0,0},0,WHITE);
    EndShaderMode();
}
void Hud::Draw(const Player& player, const Boss& boss, const PlayerVisual& visual,
    const World& world, bool showCollision, const Font& font) const
{
    // 此函数在EndMode2D之后调用，固定在屏幕角落，不受世界镜头缩放影响。
    constexpr Vector2 portrait = {20,18};
    DrawCircle(54,54,26,{37,43,63,255});
    if (hero.id != 0)
        DrawTexturePro(hero,{50,41,13,14},{35,33,39,42},{0,0},0,WHITE); // 待机原图头盔，3倍点采样，不重画模型。
    if (portraitFrame.id != 0) DrawTextureV(portraitFrame,portrait,WHITE);
    DrawHealthBar({100,40},player.GetHealth(),GameConfig::PlayerMaxHealth);

    if (world.IsBossArena()) // 一进入第三图就显示，不必等索敌；其他地图不显示BOSS UI。
    {
        DrawHealthBar({GameConfig::ScreenWidth-266.0f,40},boss.GetHealth(),GameConfig::BossMaxHealth);
        DrawBossFrame({GameConfig::ScreenWidth-100.0f,18,80,80}); // 按用户要求保留空框，不放示例图案。
    }
    if (showCollision)
    {
        const char* names[] = {"Idle","Walk","Run","Dash","Rise","Fall","Land","Dead",
            "AttackChop","AttackSlash","AttackThrust","Hurt","Parry","Kick"};
        const char* translated = GameText::MotionNames[0];
        for (int i=0;i<14;++i)
            if (std::strcmp(visual.GetMotionName(),names[i])==0) translated=GameText::MotionNames[i];
        DrawTextEx(font,TextFormat(GameText::Debug,translated,visual.GetFrame()+1,
            visual.GetFrameCount(),player.IsGrounded(),GetFPS()),{20,110},24,0,BLACK);
    }
}

// Day15复习：health/maximum先转换成小数比值，再乘内部宽124像素。
// 例如75/100得到0.75，红条宽93；std::clamp把异常比值限制在0到1。
// Load在循环前读取资源，Draw逐帧读真实HP，Unload在CloseWindow之前释放资源。

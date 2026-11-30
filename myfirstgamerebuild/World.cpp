#include "World.h"
#include "GameText.h" // 教学提示使用统一的日文文本
#include <filesystem>
#include <algorithm>
#include <cmath> // 检查脚底是否确实站在悬崖顶面

void World::Load(const char* resourceDirectory)
{
    Unload();
    const std::filesystem::path resourceDir(resourceDirectory);
    forestTexture = LoadTexture((resourceDir / "forest.png").string().c_str());
    // 四格原生像素图集：草皮、泥土A、泥土B、薄平台；不再裁旧长条反复堆叠。
    terrainTexture = LoadTexture((resourceDir / "terrain_tiles_pixel_v2.png").string().c_str());
    terrainFrames[0] = {0, 0, 32, 32};
    terrainFrames[1] = {32, 0, 32, 32};
    terrainFrames[2] = {0, 32, 32, 32};
    terrainFrames[3] = {32, 32, 32, 16}; // 下半格透明，不参与薄平台取样
    if (terrainTexture.id != 0) SetTextureFilter(terrainTexture, TEXTURE_FILTER_POINT);
}

void World::DrawBackground() const
{
    if (forestTexture.id != 0)
        DrawTexturePro(forestTexture, {24,80,1233,693}, {0,0,static_cast<float>(GameConfig::ScreenWidth),static_cast<float>(GameConfig::ScreenHeight)}, {0,0}, 0, WHITE);
}

namespace
{
    // 只裁显示区域：边缘不足一整块时裁纹理，不把像素拉宽，也不修改碰撞矩形。
    void DrawTerrainPiece(Texture2D texture, Rectangle source, Rectangle tile, Rectangle bounds)
    {
        float left = std::max(tile.x, bounds.x);
        float top = std::max(tile.y, bounds.y);
        float right = std::min(tile.x + tile.width, bounds.x + bounds.width);
        float bottom = std::min(tile.y + tile.height, bounds.y + bounds.height);
        if (left >= right || top >= bottom) return;
        float scaleX = source.width / tile.width;
        float scaleY = source.height / tile.height;
        source.x += (left - tile.x) * scaleX;
        source.y += (top - tile.y) * scaleY;
        source.width = (right - left) * scaleX;
        source.height = (bottom - top) * scaleY;
        DrawTexturePro(texture, source, {left, top, right-left, bottom-top}, {0,0}, 0, WHITE);
    }
}

void World::DrawPlatforms() const
{
    constexpr float tileSize = 96.0f; // 32个原像素放大3倍，草皮和土石共用同一像素密度
    for (const Rectangle& platform : platforms)
    {
        if (terrainTexture.id == 0)
        {
            DrawRectangleRec(platform, RED); // 素材丢失时仍能看见平台
            continue;
        }
        if (platform.height < 50.0f)
        {
            Rectangle visible = {platform.x, platform.y, platform.width, 48};
            for (float x=platform.x; x<platform.x+platform.width; x+=tileSize)
                DrawTerrainPiece(terrainTexture, terrainFrames[3], {x,platform.y,tileSize,48}, visible);
            continue; // 仅结束本平台绘制，不影响主循环的EndDrawing
        }
        // 顶面只铺一层草。每块仍为96宽，最后一块裁掉多出的部分。
        for (float x=platform.x; x<platform.x+platform.width; x+=tileSize)
            DrawTerrainPiece(terrainTexture, terrainFrames[0], {x,platform.y,tileSize,tileSize}, platform);

        int row = 0;
        for (float y=platform.y+tileSize; y<platform.y+platform.height; y+=tileSize,++row)
        {
            float offset = row % 2 == 0 ? 0.0f : tileSize/2; // 相邻行错开半格，避免石头竖直排队
            int column = 0;
            for (float x=platform.x-offset; x<platform.x+platform.width; x+=tileSize,++column)
            {
                int pattern = (column*37 + row*23 + column*row*7) % 5;
                int frame = pattern < 2 ? 1 : 2; // 两种土块固定交错，不在每帧随机闪变
                DrawTerrainPiece(terrainTexture, terrainFrames[frame], {x,y,tileSize,tileSize}, platform);
            }
        }
    }
}

void World::Unload()
{
    if (forestTexture.id != 0) UnloadTexture(forestTexture);
    if (terrainTexture.id != 0) UnloadTexture(terrainTexture);
    forestTexture = {};
    terrainTexture = {};
}

const std::vector<Rectangle>& World::GetPlatforms() const { return platforms; }
float World::GetWidth() const
{
    return IsTutorial() ? GameConfig::TutorialWorldWidth : GameConfig::WorldWidth;
}
float World::GetHeight() const { return static_cast<float>(GameConfig::ScreenHeight); }


// 教学关卡只替换数据，移动/碰撞仍共用原来的处理。原长地图坐标不向右平移。
void World::SetLevel(LevelId level)
{
    currentLevel = level;
    if (level == LevelId::Tutorial)
    {
        platforms = {
            {0, 550, 1200, 50}, // 出生后的安全平地，预留以后的小动画区域
            {1200, 480, 300, 120}, // 比平地高70：单跳能上
            {1500, 330, 300, 270}, // 再高150：需要二段跳
            // 1800～2280没有地面：真实悬崖，不用隐藏的屏幕底边托住玩家
            {2280, 330, 320, 270}, // 对岸高台，前端红块用于练冲刺无敌
            {2600, 550, 1400, 50} // 右侧空地，两个战斗教学敌人以后再放
        };
    }
    else
    {
        platforms = {
            {0, 550, GameConfig::WorldWidth, 50}, // 原3000像素长图，保持原布局
            {200, 430, 160, 20},
            {430, 330, 160, 20}
        };
    }
    fallRespawnPoint = GetPlayerSpawn(); // 开新关卡才重置安全点，普通跌落不会重开关卡
}

bool World::IsTutorial() const { return currentLevel == LevelId::Tutorial; }

Vector2 World::GetPlayerSpawn() const
{
    if (IsTutorial()) return {100, 510}; // 教学图从左端地面开始
    return {(GameConfig::ScreenWidth - GameConfig::PlayerWidth) / 2.0f,
        (GameConfig::ScreenHeight - GameConfig::PlayerHeight) / 2.0f}; // 原关卡出生点保持不变
}

Vector2 World::GetEnemySpawn() const
{
    if (IsTutorial()) return {3200, 510}; // 预留位置，目前HasEnemies返回false，不更新/绘制敌人
    return {250, 350}; // 原关卡哥布林的出生点
}

Rectangle World::GetExitBounds() const { return {3880, 450, 120, 100}; }

const char* World::GetTutorialHint(float playerX) const
{
    if (playerX < 300) return GameText::TutorialMove;
    if (playerX < 1000) return GameText::TutorialJump;
    if (playerX < 1350) return GameText::TutorialDash;
    if (playerX < 2160) return GameText::TutorialCombat;
    return GameText::TutorialExit;
}

void World::DrawExit(const Font& font) const
{
    if (!IsTutorial()) return;
    Rectangle exit = GetExitBounds();
    DrawRectangleRec(exit, Fade(Color{151,211,191,255},0.25f)); // 只是提示区，不加入平台碰撞
    DrawRectangle(static_cast<int>(exit.x),450,4,100,{70,57,49,255});
    DrawRectangle(static_cast<int>(exit.x+exit.width-4),450,4,100,{70,57,49,255});
    DrawRectangle(static_cast<int>(exit.x),450,static_cast<int>(exit.width),8,{132,184,186,255});
    DrawRectangleLinesEx(exit,2,{233,240,199,255});
    DrawTextEx(font,"E",{exit.x+exit.width/2-16,408},48,0,{39,43,70,255});
}


bool World::HasEnemies() const { return !IsTutorial(); }
Rectangle World::GetTutorialHazard() const { return {2280, 260, 60, 70}; }

void World::UpdateTutorialCheckpoint(const Rectangle& player, bool grounded)
{
    if (!IsTutorial() || !grounded) return;
    bool onLeftCliff = player.x >= 1500 && player.x + player.width <= 1800;
    bool feetOnCliff = std::fabs(player.y + player.height - 330.0f) < 1.0f;
    if (onLeftCliff && feetOnCliff) fallRespawnPoint = {1700, 290}; // 确实站上左崖才保存，避免从下方经过误设
}

Vector2 World::GetFallRespawnPoint() const { return fallRespawnPoint; }

void World::DrawTutorialHazard() const
{
    if (IsTutorial()) DrawRectangleRec(GetTutorialHazard(),RED); // 按用户草图先用红块，之后再换仙人掌贴图
}

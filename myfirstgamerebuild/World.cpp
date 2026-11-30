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
    // 只读取草地与泥土主体，不把生成图外围光晕画进场景。
    terrainTexture = LoadTexture((resourceDir / "terrain_chunky_v1.png").string().c_str());
    terrainFrames[0] = { 55, 272, 1425, 165 };
    terrainFrames[1] = { 110, 714, 1315, 88 };
    if (terrainTexture.id != 0) SetTextureFilter(terrainTexture, TEXTURE_FILTER_POINT);
}

void World::DrawBackground() const
{
    if (forestTexture.id != 0)
        DrawTexturePro(forestTexture, {24,80,1233,693}, {0,0,static_cast<float>(GameConfig::ScreenWidth),static_cast<float>(GameConfig::ScreenHeight)}, {0,0}, 0, WHITE);
}

void World::DrawPlatforms() const
{
    for (int i = 0; i < static_cast<int>(platforms.size()); i++)
    {
        Rectangle platform = platforms[i]; // 复制仅用于绘制，原来的碰撞矩形不改
        if (terrainTexture.id == 0)
        {
            DrawRectangleRec(platform, RED); // 素材丢失时保留可见的测试平台
            continue;
        }
        bool solidBlock = platform.height >= 50.0f; // 高台是实体地形，不能套用薄悬空平台外观
        Rectangle source = terrainFrames[solidBlock ? 0 : 1];
        if (solidBlock)
        {
            // 顶部铺一次草皮；高台下方只重复泥土，不把草皮堆成多层，也不放大成巨大石块。
            constexpr float tileHeight = 50.0f;
            float textureScale = tileHeight / source.height;
            auto drawRow = [&](Rectangle rowSource, float y, float height)
            {
                float tileWidth = source.width * textureScale;
                for (float x = platform.x; x < platform.x + platform.width; x += tileWidth)
                {
                    float width = std::min(tileWidth, platform.x + platform.width - x);
                    rowSource.width = width / textureScale;
                    rowSource.height = height / textureScale;
                    DrawTexturePro(terrainTexture,rowSource,{x,y,width,height},{0,0},0,WHITE);
                }
            };
            drawRow(source,platform.y,std::min(tileHeight,platform.height));
            Rectangle dirt = source;
            dirt.y += 55.0f; // 跳过草皮，只取土石部分
            dirt.height -= 55.0f;
            float dirtRowHeight = dirt.height * textureScale;
            for (float y = platform.y + tileHeight; y < platform.y + platform.height; y += dirtRowHeight)
                drawRow(dirt,y,std::min(dirtRowHeight,platform.y+platform.height-y));
        }
        else
        {
            // 左右端各保留一块，中间等比例重复铺设；草叶可超出碰撞体，但脚底仍站在原平台顶面。
            float y = platform.y; // 悬空平台也使用同一顶面，脚底不会陷入草皮。
            float height = platform.height + 10.0f;
            float scale = height / source.height;
            float sourceCap = source.height * 0.65f;
            float cap = sourceCap * scale;
            DrawTexturePro(terrainTexture, { source.x, source.y, sourceCap, source.height },
                { platform.x, y, cap, height }, { 0, 0 }, 0, WHITE);
            // 中间按同一比例重复铺设，末块裁切；不用横向拉伸像素石块。
            float middleEnd = platform.x + platform.width - cap;
            float repeatWidth = source.height * 2.0f * scale;
            for (float x = platform.x + cap; x < middleEnd; x += repeatWidth)
            {
                float width = std::min(repeatWidth, middleEnd - x);
                DrawTexturePro(terrainTexture, { source.x + sourceCap, source.y, width / scale, source.height },
                    { x, y, width, height }, { 0, 0 }, 0, WHITE);
            }
            DrawTexturePro(terrainTexture, { source.x + source.width - sourceCap, source.y, sourceCap, source.height },
                { platform.x + platform.width - cap, y, cap, height }, { 0, 0 }, 0, WHITE);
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

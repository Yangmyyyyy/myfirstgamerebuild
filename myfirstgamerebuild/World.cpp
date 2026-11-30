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
    // 直接载入用户选定的两张PNG，保留原图透明度、颜色和轮廓。
    terrainTexture = LoadTexture((resourceDir / "terrain_user_cliff.png").string().c_str());
    floatingTerrainTexture = LoadTexture((resourceDir / "terrain_user_platform.png").string().c_str());
    cliffEdgeTexture = LoadTexture((resourceDir / "terrain_cliff_edge_v1.png").string().c_str());
    if (cliffEdgeTexture.id != 0) SetTextureFilter(cliffEdgeTexture, TEXTURE_FILTER_POINT);
    if (terrainTexture.id != 0) SetTextureFilter(terrainTexture, TEXTURE_FILTER_POINT);
    if (floatingTerrainTexture.id != 0) SetTextureFilter(floatingTerrainTexture, TEXTURE_FILTER_POINT);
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
    for (const Rectangle& platform : platforms)
    {
        if (platform.height < 50.0f)
        {
            if (floatingTerrainTexture.id == 0)
            {
                DrawRectangleRec(platform, RED);
                continue;
            }
            // 第一张图外围有透明留白，只取实际平台。左右端保留原轮廓，中间裁切/重复。
            const Rectangle source = {203,225,1767,296};
            constexpr float displayHeight = 32.0f;
            float scale = displayHeight / source.height;
            float capSourceWidth = 200.0f;
            float capWidth = std::min(capSourceWidth*scale,platform.width/2);
            float usedCapSourceWidth = capWidth/scale;
            DrawTexturePro(floatingTerrainTexture, {source.x,source.y,usedCapSourceWidth,source.height},
                {platform.x,platform.y,capWidth,displayHeight},{0,0},0,WHITE);
            DrawTexturePro(floatingTerrainTexture,
                {source.x+source.width-usedCapSourceWidth,source.y,usedCapSourceWidth,source.height},
                {platform.x+platform.width-capWidth,platform.y,capWidth,displayHeight},{0,0},0,WHITE);
            Rectangle middle = {source.x+capSourceWidth,source.y,source.width-2*capSourceWidth,source.height};
            Rectangle visible = {platform.x+capWidth,platform.y,platform.width-2*capWidth,displayHeight};
            for (float x=visible.x; x<visible.x+visible.width; x+=middle.width*scale)
                DrawTerrainPiece(floatingTerrainTexture,middle,{x,platform.y,middle.width*scale,displayHeight},visible);
            continue;
        }
        if (terrainTexture.id == 0)
        {
            DrawRectangleRec(platform, RED);
            continue;
        }
        // 第二张图左侧是完整高台。顶部24像素单独铺，下面取整片土石，保留疏密与装饰分布。
        const Rectangle grass = {0,0,240,24};
        const Rectangle soil = {0,24,240,300}; // 不把右下方另一台阶的草皮采进泥土内部
        for (float x=platform.x; x<platform.x+platform.width; x+=grass.width)
            DrawTerrainPiece(terrainTexture,grass,{x,platform.y,grass.width,grass.height},platform);
        for (float y=platform.y+grass.height; y<platform.y+platform.height; y+=soil.height)
            for (float x=platform.x; x<platform.x+platform.width; x+=soil.width)
                DrawTerrainPiece(terrainTexture,soil,{x,y,soil.width,soil.height},platform);

        // 将参考图的崖侧暗面和顶部垂草放到每个高台真正的右边，避免出现在中间接缝。
        const Rectangle side = {248,24,8,240};
        for (float y=platform.y+24; y<platform.y+platform.height; y+=side.height)
            DrawTerrainPiece(terrainTexture,side,{platform.x+platform.width-8,y,8,side.height},platform);
        const Rectangle corner = {240,0,20,24};
        Rectangle cornerBounds = {platform.x,platform.y,platform.width+4,platform.height};
        DrawTerrainPiece(terrainTexture,corner,{platform.x+platform.width-16,platform.y,20,24},cornerBounds);
    }
    DrawCliffEdges(); // 原地块画完后，再补实际露出的崖面，玩家仍在后面绘制
}

void World::DrawCliffEdges() const
{
    if (cliffEdgeTexture.id == 0) return;
    struct Span { float top; float bottom; }; // 一段没有被相邻地形遮住的竖直范围
    constexpr float sourceLeft = 260.0f;
    constexpr float sourceWidth = 300.0f;
    constexpr float scale = 0.1f; // 生成素材的大像素缩到当前地块的密度
    constexpr float boundaryInSource = 450.0f; // 让主要暗面贴着真实平台边界
    float height = cliffEdgeTexture.height * scale;
    for (const Rectangle& platform : platforms)
    {
        if (platform.height < 50) continue; // 薄悬空平台已有自己的底部轮廓
        for (int side=0; side<2; ++side) // 0左侧镜像，1右侧原方向
        {
            bool rightSide = side == 1;
            float edge = rightSide ? platform.x+platform.width : platform.x;
            std::vector<Span> exposed = {{platform.y+18,platform.y+platform.height}};
            for (const Rectangle& other : platforms)
            {
                if (&other == &platform) continue;
                float otherEdge = rightSide ? other.x : other.x+other.width;
                if (std::fabs(otherEdge-edge) > 0.1f) continue;
                std::vector<Span> remaining;
                for (Span span : exposed)
                {
                    float top = std::max(span.top,other.y);
                    float bottom = std::min(span.bottom,other.y+other.height);
                    if (top >= bottom) remaining.push_back(span);
                    else
                    {
                        if (span.top < top) remaining.push_back({span.top,top});
                        if (bottom < span.bottom) remaining.push_back({bottom,span.bottom});
                    }
                }
                exposed = remaining; // 被邻居挡住的部分不再画，不盖住低一级的草面
            }
            float width = sourceWidth*scale;
            float edgeOffset = (boundaryInSource-sourceLeft)*scale;
            float x = rightSide ? edge-edgeOffset : edge-(width-edgeOffset);
            Rectangle source = {sourceLeft,0,rightSide?sourceWidth:-sourceWidth,static_cast<float>(cliffEdgeTexture.height)};
            for (Span span : exposed)
                for (float y=platform.y+18; y<span.bottom; y+=height)
                {
                    Rectangle tile = {x,y,width,height};
                    Rectangle visible = {x,span.top,width,span.bottom-span.top};
                    DrawTerrainPiece(cliffEdgeTexture,source,tile,visible);
                }
        }
    }
}

void World::Unload()
{
    if (forestTexture.id != 0) UnloadTexture(forestTexture);
    if (terrainTexture.id != 0) UnloadTexture(terrainTexture);
    if (cliffEdgeTexture.id != 0) UnloadTexture(cliffEdgeTexture);
    if (floatingTerrainTexture.id != 0) UnloadTexture(floatingTerrainTexture);
    forestTexture = {};
    terrainTexture = {};
    cliffEdgeTexture = {};
    floatingTerrainTexture = {};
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


void World::DrawTutorialGuides(const Font& font) const
{
    if (!IsTutorial()) return; // 第二张地图不重复显示操作教学
    struct Guide
    {
        Vector2 position; // x是文字组中心，y是第一行顶部；数值属于地图，不跟玩家改动
        int firstLine;
        int lineCount;
    };
    const Guide guides[] = {
        {{380,380},0,2},   // 出生平地：先学移动/跑步
        {{1110,350},2,2},  // 第一台阶前：单次跳跃
        {{1450,210},4,2},  // 高台旁：空中再按一次
        {{1740,90},6,3},   // 起跳前就能读到：跑动、二段跳、冲刺穿过红块
        {{3770,350},9,2}   // 最右出口：说明E交互
    };
    constexpr float size = 24.0f; // 和已打包的24点位图字体一致，不另用小号缩糊的文字
    constexpr float lineSpacing = 34.0f;
    constexpr Color outline = {35,31,28,255};
    const Vector2 offsets[] = {{-2,0},{2,0},{0,-2},{0,2}};
    for (const Guide& guide : guides)
    {
        for (int row=0; row<guide.lineCount; ++row)
        {
            const char* text = GameText::WorldGuideLines[guide.firstLine+row];
            float width = MeasureTextEx(font,text,size,0).x;
            Vector2 position = {std::round(guide.position.x-width/2),guide.position.y+row*lineSpacing};
            for (Vector2 offset : offsets)
                DrawTextEx(font,text,{position.x+offset.x,position.y+offset.y},size,0,outline);
            Color color = row == 0 ? Color{255,230,157,255} : Color{248,246,226,255};
            DrawTextEx(font,text,position,size,0,color); // 没有随时间或玩家坐标变化，文字固定悬在地图上
        }
    }
}

#include "World.h"
#include "GameText.h" // 教学提示使用统一的日文文本
#include <filesystem>
#include <algorithm>
#include <cmath> // 检查脚底是否确实站在悬崖顶面

void World::Load(const char* resourceDirectory)
{
    Unload();
    const std::filesystem::path resourceDir(resourceDirectory);
    const auto decorations = resourceDir / "decorations";
    treeTexture = LoadTexture((decorations/"AnimatedAutum.png").string().c_str());
    smallDecorationTexture = LoadTexture((decorations/"Freedecorations.png").string().c_str());
    if (treeTexture.id != 0) SetTextureFilter(treeTexture,TEXTURE_FILTER_POINT);
    if (smallDecorationTexture.id != 0) SetTextureFilter(smallDecorationTexture,TEXTURE_FILTER_POINT);
    foliageShader = LoadShader(nullptr,(decorations/"foliage_palette.fs").string().c_str());
    foliageLocations[0] = GetShaderLocation(foliageShader,"leafLight");
    foliageLocations[1] = GetShaderLocation(foliageShader,"leafMid");
    foliageLocations[2] = GetShaderLocation(foliageShader,"leafDark");
    SetLevel(currentLevel); // 默认地图也准备好装饰数据，不为每棵树重复加载纹理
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
    if (treeTexture.id != 0) UnloadTexture(treeTexture);
    if (smallDecorationTexture.id != 0) UnloadTexture(smallDecorationTexture);
    if (IsShaderValid(foliageShader)) UnloadShader(foliageShader);
    treeTexture = {}; smallDecorationTexture = {}; foliageShader = {};
    foliageLocations[0] = foliageLocations[1] = foliageLocations[2] = -1;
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
            {2280, 330, 320, 270}, // 对岸高台，仙人掌占位障碍已按用户要求移除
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
    decorationTime = 0.0f;
    if (IsTutorial())
    {
        trees = {
            {{80,550},0,0}, {{650,550},1,5}, {{970,550},3,10},
            {{1335,480},0,2}, {{1680,330},1,7}, {{2480,330},3,12},
            {{2820,550},0,3}, {{3170,550},2,8}, {{3470,550},1,13}, {{3660,550},0,4}
        };
        smallDecorations = {
            {0,{320,550},2}, {2,{450,550},2}, {3,{730,550},2}, {1,{1040,550},2},
            {2,{1250,480},2}, {3,{1420,480},2}, {0,{1570,330},2}, {2,{1750,330},2},
            {3,{2410,330},2}, {2,{2570,330},2}, {1,{2730,550},2}, {3,{3030,550},2},
            {2,{3360,550},2}, {0,{3590,550},2}, {3,{3820,550},2}
        };
    }
    else
    {
        trees = {
            {{80,550},1,0}, {{700,550},0,5}, {{1060,550},3,10}, {{1410,550},2,2},
            {{1830,550},0,7}, {{2200,550},1,12}, {{2670,550},3,3}, {{2870,550},0,8}
        };
        smallDecorations = {
            {2,{230,430},2}, {3,{525,330},2}, {0,{570,550},2}, {3,{840,550},2},
            {2,{1190,550},2}, {1,{1580,550},2}, {3,{1980,550},2}, {2,{2390,550},2}, {0,{2770,550},2}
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

void World::UpdateTutorialCheckpoint(const Rectangle& player, bool grounded)
{
    if (!IsTutorial() || !grounded) return;
    bool onLeftCliff = player.x >= 1500 && player.x + player.width <= 1800;
    bool feetOnCliff = std::fabs(player.y + player.height - 330.0f) < 1.0f;
    if (onLeftCliff && feetOnCliff) fallRespawnPoint = {1700, 290}; // 确实站上左崖才保存，避免从下方经过误设
}

Vector2 World::GetFallRespawnPoint() const { return fallRespawnPoint; }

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
        {{1110,350},2,1},  // 单跳只保留Space操作句
        {{1450,210},3,1},  // 二段跳合并为用户指定的一句
        {{1740,90},4,1},   // 冲刺只保留日文的C操作句
        {{3770,350},5,2}   // 删除前面文案后，出口两行的起始下标也同步前移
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
            bool keyInstruction = row == 0 || guide.firstLine+row == 1; // Shift是第1号文案，和A/D用同一淡金样式
            Color color = keyInstruction ? Color{255,230,157,255} : Color{248,246,226,255};
            DrawTextEx(font,text,position,size,0,color); // 没有随时间或玩家坐标变化，文字固定悬在地图上
        }
    }
}


void World::UpdateDecorations(float deltaTime)
{
    constexpr float cycle = 16*0.12f; // 原图16帧，每帧0.12秒，整轮1.92秒
    if (deltaTime > 0.0f) decorationTime = std::fmod(decorationTime+deltaTime,cycle);
}

void World::DrawDecorations() const
{
    constexpr float scale = 2.0f;
    constexpr int cell = 64;
    constexpr int footY = 62; // 原图最后两行是半透明阴影，实心树根在第62行底部
    // 四套树冠色：森林绿、黄绿、少量红棕、偏冷绿。每组是亮/中/暗三色。
    const Color palettes[4][3] = {
        {{134,158,67,255},{80,113,53,255},{48,72,40,255}},
        {{161,174,79,255},{111,133,57,255},{64,85,42,255}},
        {{183,130,65,255},{135,83,45,255},{74,50,35,255}},
        {{111,147,87,255},{66,107,65,255},{38,67,48,255}}
    };
    bool recolor = IsShaderValid(foliageShader) && foliageLocations[0]>=0 && foliageLocations[1]>=0 && foliageLocations[2]>=0;
    if (treeTexture.id != 0)
    {
        for (const TreeDecoration& tree : trees)
        {
            int frame = (static_cast<int>(decorationTime/0.12f)+tree.phase)%16;
            if (recolor)
            {
                for (int i=0;i<3;++i)
                {
                    Color c = palettes[tree.palette][i];
                    float rgb[] = {c.r/255.0f,c.g/255.0f,c.b/255.0f};
                    SetShaderValue(foliageShader,foliageLocations[i],rgb,SHADER_UNIFORM_VEC3);
                }
                BeginShaderMode(foliageShader); // 仅树冠换色；原图、树干和动画轮廓不变
            }
            Rectangle source = {static_cast<float>(frame*cell),0,cell,cell};
            Rectangle target = {tree.feet.x-cell*scale/2,tree.feet.y-footY*scale,cell*scale,cell*scale};
            DrawTexturePro(treeTexture,source,target,{0,0},0,WHITE);
            if (recolor) EndShaderMode();
        }
    }
    // 只取木枝、石头和小草格子；路灯与仙人掌所在区域完全不绘制。
    const Rectangle sprites[] = {{49,17,14,14},{49,33,14,14},{65,51,14,11},{64,66,16,14}};
    if (smallDecorationTexture.id != 0)
        for (const SmallDecoration& item : smallDecorations)
        {
            Rectangle source = sprites[item.sprite];
            Rectangle target = {item.feet.x-source.width*item.scale/2,item.feet.y-source.height*item.scale,
                source.width*item.scale,source.height*item.scale};
            DrawTexturePro(smallDecorationTexture,source,target,{0,0},0,WHITE);
        }
}

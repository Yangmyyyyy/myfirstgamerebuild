#include "World.h"
#include "KeyPrompts.h"
#include "GameText.h" // 教学提示使用统一的日文文本
#include <filesystem>
#include <algorithm>
#include <cmath> // 检查脚底是否确实站在悬崖顶面

void World::Load(const char* resourceDirectory)
{
    Unload();
    const std::filesystem::path resourceDir(resourceDirectory);
    const auto decorations = resourceDir / "decorations";
    treeTexture = LoadTexture((decorations / "AnimatedAutum.png").string().c_str());
    const char* treeFiles[] = {"tree_oak_v1.png", "tree_pine_v1.png", "tree_birch_v1.png"};
    for (int i = 0; i < 3; ++i)
    {
        treeTypes[i] = LoadTexture((decorations / "candidates" / treeFiles[i]).string().c_str());
        if (treeTypes[i].id != 0)
            SetTextureFilter(treeTypes[i], TEXTURE_FILTER_POINT);
    }
    smallDecorationTexture = LoadTexture((decorations / "Freedecorations.png").string().c_str());
    if (treeTexture.id != 0)
        SetTextureFilter(treeTexture, TEXTURE_FILTER_POINT);
    if (smallDecorationTexture.id != 0)
        SetTextureFilter(smallDecorationTexture, TEXTURE_FILTER_POINT);
    foliageShader = LoadShader(nullptr, (decorations / "foliage_palette.fs").string().c_str());
    foliageLocations[0] = GetShaderLocation(foliageShader, "leafLight");
    foliageLocations[1] = GetShaderLocation(foliageShader, "leafMid");
    foliageLocations[2] = GetShaderLocation(foliageShader, "leafDark");
    SetLevel(currentLevel); // 默认地图也准备好装饰数据，不为每棵树重复加载纹理
    forestTexture = LoadTexture((resourceDir / "forest.png").string().c_str());
    // 直接载入用户选定的两张PNG，保留原图透明度、颜色和轮廓。
    terrainTexture = LoadTexture((resourceDir / "terrain_user_cliff.png").string().c_str());
    floatingTerrainTexture = LoadTexture((resourceDir / "terrain_user_platform.png").string().c_str());
    cliffEdgeTexture = LoadTexture((resourceDir / "terrain_cliff_edge_v1.png").string().c_str());
    if (cliffEdgeTexture.id != 0)
        SetTextureFilter(cliffEdgeTexture, TEXTURE_FILTER_POINT);
    if (terrainTexture.id != 0)
        SetTextureFilter(terrainTexture, TEXTURE_FILTER_POINT);
    if (floatingTerrainTexture.id != 0)
        SetTextureFilter(floatingTerrainTexture, TEXTURE_FILTER_POINT);
}

void World::DrawBackground() const
{
    if (forestTexture.id != 0)
        DrawTexturePro(
            forestTexture, {24, 80, 1233, 693},
            {0, 0, static_cast<float>(GameConfig::ScreenWidth), static_cast<float>(GameConfig::ScreenHeight)}, {0, 0},
            0, WHITE);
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
    if (left >= right || top >= bottom)
        return;
    float scaleX = source.width / tile.width;
    float scaleY = source.height / tile.height;
    source.x += (left - tile.x) * scaleX;
    source.y += (top - tile.y) * scaleY;
    source.width = (right - left) * scaleX;
    source.height = (bottom - top) * scaleY;
    DrawTexturePro(texture, source, {left, top, right - left, bottom - top}, {0, 0}, 0, WHITE);
}
} // namespace

void World::DrawIntroPlatform(Rectangle platform) const
{
    if (terrainTexture.id == 0)
    {
        DrawRectangleRec(platform, BROWN);
        return;
    }
    const Rectangle grass = {0, 0, 240, 24}, soil = {0, 24, 240, 300};
    for (float x = platform.x; x < platform.x + platform.width; x += grass.width)
        DrawTerrainPiece(terrainTexture, grass, {x, platform.y, grass.width, grass.height}, platform);
    for (float y = platform.y + grass.height; y < platform.y + platform.height; y += soil.height)
        for (float x = platform.x; x < platform.x + platform.width; x += soil.width)
            DrawTerrainPiece(terrainTexture, soil, {x, y, soil.width, soil.height}, platform);
    // 开场演员由脚本控制，不改正式地图的平台容器或碰撞数据。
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
            const Rectangle source = {203, 225, 1767, 296};
            constexpr float displayHeight = 32.0f;
            float scale = displayHeight / source.height;
            float capSourceWidth = 200.0f;
            float capWidth = std::min(capSourceWidth * scale, platform.width / 2);
            float usedCapSourceWidth = capWidth / scale;
            DrawTexturePro(floatingTerrainTexture, {source.x, source.y, usedCapSourceWidth, source.height},
                           {platform.x, platform.y, capWidth, displayHeight}, {0, 0}, 0, WHITE);
            DrawTexturePro(floatingTerrainTexture,
                           {source.x + source.width - usedCapSourceWidth, source.y, usedCapSourceWidth, source.height},
                           {platform.x + platform.width - capWidth, platform.y, capWidth, displayHeight}, {0, 0}, 0,
                           WHITE);
            Rectangle middle = {source.x + capSourceWidth, source.y, source.width - 2 * capSourceWidth, source.height};
            Rectangle visible = {platform.x + capWidth, platform.y, platform.width - 2 * capWidth, displayHeight};
            for (float x = visible.x; x < visible.x + visible.width; x += middle.width * scale)
                DrawTerrainPiece(floatingTerrainTexture, middle, {x, platform.y, middle.width * scale, displayHeight},
                                 visible);
            continue;
        }
        if (terrainTexture.id == 0)
        {
            DrawRectangleRec(platform, RED);
            continue;
        }
        // 第二张图左侧是完整高台。顶部24像素单独铺，下面取整片土石，保留疏密与装饰分布。
        const Rectangle grass = {0, 0, 240, 24};
        const Rectangle soil = {0, 24, 240, 300}; // 不把右下方另一台阶的草皮采进泥土内部
        for (float x = platform.x; x < platform.x + platform.width; x += grass.width)
            DrawTerrainPiece(terrainTexture, grass, {x, platform.y, grass.width, grass.height}, platform);
        for (float y = platform.y + grass.height; y < platform.y + platform.height; y += soil.height)
            for (float x = platform.x; x < platform.x + platform.width; x += soil.width)
                DrawTerrainPiece(terrainTexture, soil, {x, y, soil.width, soil.height}, platform);

        // 将参考图的崖侧暗面和顶部垂草放到每个高台真正的右边，避免出现在中间接缝。
        const Rectangle side = {248, 24, 8, 240};
        for (float y = platform.y + 24; y < platform.y + platform.height; y += side.height)
            DrawTerrainPiece(terrainTexture, side, {platform.x + platform.width - 8, y, 8, side.height}, platform);
        const Rectangle corner = {240, 0, 20, 24};
        Rectangle cornerBounds = {platform.x, platform.y, platform.width + 4, platform.height};
        DrawTerrainPiece(terrainTexture, corner, {platform.x + platform.width - 16, platform.y, 20, 24}, cornerBounds);
    }
    DrawCliffEdges(); // 原地块画完后，再补实际露出的崖面，玩家仍在后面绘制
}

void World::DrawCliffEdges() const
{
    if (cliffEdgeTexture.id == 0)
        return;
    struct Span
    {
        float top;
        float bottom;
    }; // 一段没有被相邻地形遮住的竖直范围
    constexpr float sourceLeft = 260.0f;
    constexpr float sourceWidth = 300.0f;
    constexpr float scale = 0.1f; // 生成素材的大像素缩到当前地块的密度
    constexpr float boundaryInSource = 450.0f; // 让主要暗面贴着真实平台边界
    float height = cliffEdgeTexture.height * scale;
    for (const Rectangle& platform : platforms)
    {
        if (platform.height < 50)
            continue; // 薄悬空平台已有自己的底部轮廓
        for (int side = 0; side < 2; ++side) // 0左侧镜像，1右侧原方向
        {
            bool rightSide = side == 1;
            float edge = rightSide ? platform.x + platform.width : platform.x;
            std::vector<Span> exposed = {{platform.y + 18, platform.y + platform.height}};
            for (const Rectangle& other : platforms)
            {
                if (&other == &platform)
                    continue;
                float otherEdge = rightSide ? other.x : other.x + other.width;
                if (std::fabs(otherEdge - edge) > 0.1f)
                    continue;
                std::vector<Span> remaining;
                for (Span span : exposed)
                {
                    float top = std::max(span.top, other.y);
                    float bottom = std::min(span.bottom, other.y + other.height);
                    if (top >= bottom)
                        remaining.push_back(span);
                    else
                    {
                        if (span.top < top)
                            remaining.push_back({span.top, top});
                        if (bottom < span.bottom)
                            remaining.push_back({bottom, span.bottom});
                    }
                }
                exposed = remaining; // 被邻居挡住的部分不再画，不盖住低一级的草面
            }
            float width = sourceWidth * scale;
            float edgeOffset = (boundaryInSource - sourceLeft) * scale;
            float x = rightSide ? edge - edgeOffset : edge - (width - edgeOffset);
            Rectangle source = {sourceLeft, 0, rightSide ? sourceWidth : -sourceWidth,
                                static_cast<float>(cliffEdgeTexture.height)};
            for (Span span : exposed)
                for (float y = platform.y + 18; y < span.bottom; y += height)
                {
                    Rectangle tile = {x, y, width, height};
                    Rectangle visible = {x, span.top, width, span.bottom - span.top};
                    DrawTerrainPiece(cliffEdgeTexture, source, tile, visible);
                }
        }
    }
}

void World::Unload()
{
    for (Texture2D& texture : treeTypes)
    {
        if (texture.id != 0)
            UnloadTexture(texture);
        texture = {};
    }
    if (treeTexture.id != 0)
        UnloadTexture(treeTexture);
    if (smallDecorationTexture.id != 0)
        UnloadTexture(smallDecorationTexture);
    if (IsShaderValid(foliageShader))
        UnloadShader(foliageShader);
    treeTexture = {};
    smallDecorationTexture = {};
    foliageShader = {};
    foliageLocations[0] = foliageLocations[1] = foliageLocations[2] = -1;
    if (forestTexture.id != 0)
        UnloadTexture(forestTexture);
    if (terrainTexture.id != 0)
        UnloadTexture(terrainTexture);
    if (cliffEdgeTexture.id != 0)
        UnloadTexture(cliffEdgeTexture);
    if (floatingTerrainTexture.id != 0)
        UnloadTexture(floatingTerrainTexture);
    forestTexture = {};
    terrainTexture = {};
    cliffEdgeTexture = {};
    floatingTerrainTexture = {};
}

const std::vector<Rectangle>& World::GetPlatforms() const
{
    return platforms;
}
float World::GetWidth() const
{
    if (IsTutorial())
        return GameConfig::TutorialWorldWidth;
    if (IsBossArena())
        return GameConfig::BossArenaWidth;
    return GameConfig::WorldWidth;
}
float World::GetHeight() const
{
    return static_cast<float>(GameConfig::ScreenHeight);
}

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
    else if (level == LevelId::BossArena)
    {
        const float side = GameConfig::BossArenaLedgeWidth;
        const float top = GameConfig::BossArenaLedgeY;
        const float floor = GameConfig::BossArenaFloorY;
        const float width = GameConfig::BossArenaWidth;
        platforms = {
            {0, top, side, GameConfig::ScreenHeight - top}, // 左侧入场高台，玩家从这里进入
            {side, floor, width - 2 * side, GameConfig::ScreenHeight - floor}, // 中间连续平地，无额外小平台
            {width - side, top, side, GameConfig::ScreenHeight - top} // 右侧高墙，与草图两侧高、中间低一致
        }; // 三块只相邻不叠放，避免把底层草皮画到高墙内部
    }
    else
    {
        platforms = {
            {0, 550, 1600, 50}, // 出生平地：上方一只、地面一只，可自由选择战斗顺序
            {350, 480, 180, 20}, // 单跳落脚点
            {650, 410, 320, 20}, // 前段平台怪所在处，脚底410
            {1480, 480, 260, 20}, // 坑口低平台，右侧伸出悬崖
            {1740, 340, 220, 20}, // 上路：比低平台高140，可用二段跳
            {2010, 410, 220, 20}, // 中间较低落脚点，落稳后再向上跳
            {2300, 270, 420, 20}, // 坑上方宽平台，放第三只怪
            {2720, 330, GameConfig::WorldWidth - 2720, 270} // 右侧连续高地：三只怪与BOSS出口
            // 1600～2720没有底部地面，掉下后回坑前安全点，不扣血。
        };
    }
    decorationTime = 0.0f;
    // 世界高度乘镜头倍率才是屏幕高度：常见树高显示为600像素窗口的一半。
    const float commonTreeHeight = GameConfig::ScreenHeight * 0.5f / GameConfig::CameraZoom;
    if (IsTutorial())
    {
        // 大小和间距固定搭配，不每次切镜头重新随机；关键落点留空，树根与地面顶面对齐。
        trees = {{{80, 550}, TreeSpecies::Original, 100, 0},
                 {{610, 550}, TreeSpecies::Oak, commonTreeHeight, 0},
                 {{880, 550}, TreeSpecies::Birch, commonTreeHeight * 1.02f, 0},
                 {{1330, 480}, TreeSpecies::Pine, commonTreeHeight * 0.94f, 0},
                 {{2480, 330}, TreeSpecies::Oak, commonTreeHeight * 0.96f, 0},
                 {{2755, 550}, TreeSpecies::Pine, commonTreeHeight * 1.08f, 0},
                 {{3060, 550}, TreeSpecies::Birch, commonTreeHeight * 0.98f, 0},
                 {{3420, 550}, TreeSpecies::Oak, commonTreeHeight * 1.04f, 0},
                 {{3180, 550}, TreeSpecies::Original, 98, 5},
                 {{3630, 550}, TreeSpecies::Pine, commonTreeHeight, 0}};
        // 0石头、1小草；木头已从摆放数据和可选图块中一起移除。
        smallDecorations = {{0, {450, 550}, 2},  {1, {730, 550}, 2},  {0, {1250, 480}, 2}, {1, {1420, 480}, 2},
                            {0, {1750, 330}, 2}, {1, {2410, 330}, 2}, {0, {2570, 330}, 2}, {1, {3030, 550}, 2},
                            {0, {3360, 550}, 2}, {1, {3820, 550}, 2}};
    }
    else if (IsBossArena())
    {
        // 树都放在角色后方；两侧高台用小草石头，中间留清楚的平坦战斗空间。
        trees = {{{435, 550}, TreeSpecies::Oak, commonTreeHeight * 0.96f, 0},
                 {{760, 550}, TreeSpecies::Birch, commonTreeHeight * 1.02f, 0},
                 {{1250, 550}, TreeSpecies::Pine, commonTreeHeight * 1.04f, 0}};
        smallDecorations = {{0, {65, 200}, 2},  {1, {145, 200}, 2},  {1, {340, 550}, 2}, {0, {580, 550}, 2},
                            {1, {900, 550}, 2}, {0, {1325, 550}, 2}, {1, {1480, 200}, 2}};
    }
    else
    {
        trees = {{{180, 550}, TreeSpecies::Oak, commonTreeHeight * 0.96f, 0},
                 {{885, 410}, TreeSpecies::Birch, commonTreeHeight * 0.98f, 0},
                 {{1100, 550}, TreeSpecies::Pine, commonTreeHeight * 1.06f, 0},
                 {{1400, 550}, TreeSpecies::Oak, commonTreeHeight, 0},
                 {{2600, 270}, TreeSpecies::Birch, commonTreeHeight * 0.96f, 0},
                 {{2840, 330}, TreeSpecies::Pine, commonTreeHeight * 1.04f, 0},
                 {{3250, 330}, TreeSpecies::Oak, commonTreeHeight * 0.98f, 0},
                 {{3720, 330}, TreeSpecies::Birch, commonTreeHeight * 1.02f, 0},
                 {{4200, 330}, TreeSpecies::Pine, commonTreeHeight * 1.08f, 0},
                 {{4490, 330}, TreeSpecies::Oak, commonTreeHeight * 0.94f, 0}};
        smallDecorations = {{1, {450, 480}, 2},  {0, {710, 410}, 2},  {1, {930, 410}, 2},  {0, {1180, 550}, 2},
                            {1, {1540, 480}, 2}, {1, {1850, 340}, 2}, {0, {2120, 410}, 2}, {1, {2360, 270}, 2},
                            {0, {2670, 270}, 2}, {1, {3070, 330}, 2}, {0, {3390, 330}, 2}, {1, {3640, 330}, 2},
                            {0, {3890, 330}, 2}, {1, {4310, 330}, 2}};
    }
    fallRespawnPoint = GetPlayerSpawn(); // 开新关卡才重置安全点，普通跌落不会重开关卡
}

bool World::IsTutorial() const
{
    return currentLevel == LevelId::Tutorial;
}
bool World::IsBossArena() const
{
    return currentLevel == LevelId::BossArena;
}
bool World::HasExit() const
{
    return !IsBossArena();
}
LevelId World::GetNextLevel() const
{
    return IsTutorial() ? LevelId::Main : LevelId::BossArena; // 教学→长图→BOSS房
}

Vector2 World::GetPlayerSpawn() const
{
    if (IsTutorial())
        return {100, 510}; // 教学图从左端地面开始
    if (IsBossArena())
        return {90, GameConfig::BossArenaLedgeY - GameConfig::PlayerHeight}; // 左高台出生，脚底贴台面
    return {100, 550 - GameConfig::PlayerHeight}; // 第二图也从左端地面进入，不再出生在半空中
}

bool World::HasBoss() const
{
    return IsBossArena();
}
Vector2 World::GetBossSpawn() const
{
    return {GameConfig::BossArenaBossCenterX - GameConfig::BossBodyWidth / 2.0f,
            GameConfig::BossArenaFloorY - GameConfig::BossBodyHeight}; // 第三图中间偏右，脚底位于战斗地面
}

Vector2 World::GetEnemySpawn(int index) const
{
    if (IsTutorial())
    {
        if (index == 1)
            return {3520, 510}; // 后一只：练习パリィ
        return {2920, 510}; // 前一只：练习J攻击，两者相隔600像素
    }
    // 坐标是40×40身体的左上角，每个出生点脚底与所在平台顶面相等。
    const Vector2 spawns[GameConfig::MainEnemyCount] = {
        {780, 370},  {1280, 510}, {2460, 230}, // 前段平台、地面、坑上方宽平台
        {3000, 290}, {3540, 290}, {4060, 290} // 右侧高地，间隔大于300像素初始索敌距离
    };
    if (IsBossArena() || index < 0 || index >= GameConfig::MainEnemyCount)
        return {};
    return spawns[index];
}

Rectangle World::GetExitBounds() const
{
    if (!HasExit())
        return {}; // BOSS房不产生下一关触发区
    float y = IsTutorial() ? 450.0f : 230.0f; // 第二图出口随右侧330高地抬高，不能留在地下
    return {GetWidth() - 120.0f, y, 120, 100};
}

void World::DrawExit(const Font& font, const KeyPrompts& prompts) const
{
    if (!HasExit())
        return;
    Rectangle exit = GetExitBounds();
    DrawRectangleRec(exit, Fade(Color{151, 211, 191, 255}, 0.25f)); // 只是提示区，不加入平台碰撞
    DrawRectangle(static_cast<int>(exit.x), static_cast<int>(exit.y), 4, static_cast<int>(exit.height),
                  {70, 57, 49, 255});
    DrawRectangle(static_cast<int>(exit.x + exit.width - 4), static_cast<int>(exit.y), 4, static_cast<int>(exit.height),
                  {70, 57, 49, 255});
    DrawRectangle(static_cast<int>(exit.x), static_cast<int>(exit.y), static_cast<int>(exit.width), 8,
                  {132, 184, 186, 255});
    DrawRectangleLinesEx(exit, 2, {233, 240, 199, 255});
    const char* label = IsTutorial() ? "{E}" : GameText::BossArenaEntrance;
    float size = IsTutorial() ? 48.0f : 24.0f;
    float textWidth = prompts.Measure(font, label, size).x;
    float x = std::clamp(exit.x + exit.width / 2 - textWidth / 2, 20.0f, GetWidth() - textWidth - 20.0f);
    prompts.Draw(font, label, {x, exit.y - 54.0f}, size, {255, 230, 157, 255}, true); // E也使用同一套按键图标
}

bool World::HasEnemies() const
{
    return GetEnemyCount() > 0;
}
int World::GetEnemyCount() const
{
    if (IsBossArena())
        return 0; // 第三图只更新BOSS，不让隐藏的哥布林继续AI/攻击
    return IsTutorial() ? 2 : GameConfig::MainEnemyCount;
}

bool World::HasFallRespawn() const
{
    return !IsBossArena();
}

void World::UpdateFallCheckpoint(const Rectangle& player, bool grounded)
{
    if (!HasFallRespawn() || !grounded)
        return;
    float feetY = player.y + player.height;
    if (IsTutorial())
    {
        bool onLeftCliff = player.x >= 1500 && player.x + player.width <= 1800;
        bool feetOnCliff = std::fabs(feetY - 330.0f) < 1.0f;
        if (onLeftCliff && feetOnCliff)
            fallRespawnPoint = {1700, 290}; // 原教学安全点不变
    }
    else
    {
        // 只认两侧连续地面，不把狭窄浮台或从下方经过当成新的复位点。
        bool beforePit = player.x >= 1200 && player.x + player.width <= 1600;
        if (beforePit && std::fabs(feetY - 550.0f) < 1.0f)
            fallRespawnPoint = {1430, 510};
        bool afterPit = player.x >= 2720 && player.x + player.width <= GetWidth();
        if (afterPit && std::fabs(feetY - 330.0f) < 1.0f)
            fallRespawnPoint = {2800, 290};
    }
}

Vector2 World::GetFallRespawnPoint() const
{
    return fallRespawnPoint;
}

void World::DrawTutorialGuides(const Font& font, const KeyPrompts& prompts) const
{
    if (!IsTutorial())
        return; // 第二张地图不重复显示操作教学
    struct Guide
    {
        Vector2 position; // x是文字组中心，y是第一行顶部；数值属于地图，不跟玩家改动
        int firstLine;
        int lineCount;
    };
    const Guide guides[] = {
        {{380, 380}, 0, 2}, // 出生平地：先学移动/跑步
        {{1110, 350}, 2, 1}, // 单跳只保留Space操作句
        {{1450, 210}, 3, 1}, // 二段跳合并为用户指定的一句
        {{1740, 90}, 4, 1}, // 冲刺只保留日文的C操作句
        {{3770, 210}, 5, 2}, // 出口提示抬高，避免和附近的パリィ说明挤在一起
        {{2920, 138}, 7, 1},
        {{2920, 180}, 10, 3}, // 攻击教学怪上方
        {{3500, 340}, 8, 2} // パリィ操作与蓝光时机，分两行更清楚
    };
    constexpr float size = 24.0f; // 和已打包的24点位图字体一致，不另用小号缩糊的文字
    constexpr float lineSpacing = 42.0f; // 图标画布高32，行间留10像素
    for (const Guide& guide : guides)
    {
        for (int row = 0; row < guide.lineCount; ++row)
        {
            const char* text = GameText::WorldGuideLines[guide.firstLine + row];
            Vector2 center = {guide.position.x, guide.position.y + row * lineSpacing};
            bool keyInstruction = row == 0 || guide.firstLine + row == 1; // 跑步说明和A/D用同一淡金样式
            Color color = keyInstruction ? Color{255, 230, 157, 255} : Color{248, 246, 226, 255};
            prompts.DrawCentered(font, text, center, size, color, true); // 图标和文字固定在世界坐标，不跟玩家移动
        }
    }
}

void World::UpdateDecorations(float deltaTime)
{
    constexpr float cycle = 16 * 0.12f; // 原图16帧，每帧0.12秒，整轮1.92秒
    if (deltaTime > 0.0f)
        decorationTime = std::fmod(decorationTime + deltaTime, cycle);
}

void World::DrawDecorations() const
{
    struct TreeClip
    {
        Rectangle source;
        Vector2 root;
    };
    // 只裁透明留白；root为相对source左上角的树根位置，保留原来三种造型与配色。
    const TreeClip clips[] = {
        {{21, 267, 1079, 912}, {535, 912}}, {{226, 82, 660, 1272}, {334, 1272}}, {{153, 109, 813, 1190}, {357, 1190}}};
    const Color originalLeafColors[2][3] = {{{134, 158, 67, 255}, {80, 113, 53, 255}, {48, 72, 40, 255}},
                                            {{161, 174, 79, 255}, {111, 133, 57, 255}, {64, 85, 42, 255}}};
    bool recolor = IsShaderValid(foliageShader) && foliageLocations[0] >= 0 && foliageLocations[1] >= 0 &&
                   foliageLocations[2] >= 0;
    for (const TreeDecoration& tree : trees)
    {
        if (tree.species != TreeSpecies::Original)
        {
            int index = static_cast<int>(tree.species) - 1; // Oak/Pine/Birch分别对应三张图的0/1/2
            if (treeTypes[index].id == 0)
                continue;
            const TreeClip& clip = clips[index];
            float scale = tree.height / clip.source.height; // 横竖使用同一个比例，不拉变树形
            Rectangle target = {tree.feet.x - clip.root.x * scale, tree.feet.y - clip.root.y * scale,
                                clip.source.width * scale, clip.source.height * scale};
            DrawTexturePro(treeTypes[index], clip.source, target, {0, 0}, 0, WHITE);
            continue; // 新树当前为已确认的单帧造型，不伪称拥有原树的16帧动画
        }
        if (treeTexture.id == 0)
            continue;
        int frame = (static_cast<int>(decorationTime / 0.12f) + tree.phase) % 16;
        if (recolor)
        {
            for (int i = 0; i < 3; ++i)
            {
                Color c = originalLeafColors[tree.phase % 2][i];
                float rgb[] = {c.r / 255.0f, c.g / 255.0f, c.b / 255.0f};
                SetShaderValue(foliageShader, foliageLocations[i], rgb, SHADER_UNIFORM_VEC3);
            }
            BeginShaderMode(foliageShader);
        }
        constexpr float cell = 64.0f;
        constexpr float footY = 62.0f; // 原图底部两行半透明阴影不算实心树根
        float scale = tree.height / footY;
        DrawTexturePro(treeTexture, {frame * cell, 0, cell, cell},
                       {tree.feet.x - cell * scale / 2, tree.feet.y - tree.height, cell * scale, cell * scale}, {0, 0},
                       0, WHITE);
        if (recolor)
            EndShaderMode();
    }
    // 只保留石头和小草，不再取木枝格子；路灯与仙人掌也不绘制。
    const Rectangle sprites[] = {{65, 51, 14, 11}, {64, 66, 16, 14}};
    if (smallDecorationTexture.id != 0)
        for (const SmallDecoration& item : smallDecorations)
        {
            Rectangle source = sprites[item.sprite];
            Rectangle target = {item.feet.x - source.width * item.scale / 2, item.feet.y - source.height * item.scale,
                                source.width * item.scale, source.height * item.scale};
            DrawTexturePro(smallDecorationTexture, source, target, {0, 0}, 0, WHITE);
        }
}

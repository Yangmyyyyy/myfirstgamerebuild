#pragma once
class KeyPrompts; // 只声明类型，实际图标绘制在.cpp中调用
#include "raylib.h"
#include "GameConfig.h"
#include <vector> // 各关卡可以拥有不同数量的平台

enum class LevelId
{
    Tutorial,
    Main,
    BossArena
}; // 第一教学图、第二长图、第三BOSS房

class World
{
public:
    World() = default;
    World(const World&) = delete; // 场景纹理不能让多个对象重复释放
    World& operator=(const World&) = delete;
    void Load(const char* resourceDirectory);
    void DrawBackground() const; // 窗口坐标下先画远景
    void UpdateDecorations(float deltaTime); // 按实际经过秒数推进树的摇曳动画
    void DrawDecorations() const; // 在世界相机内、平台和人物之前画沿途装饰
    void DrawIntroPlatform(Rectangle platform) const; // 开场平坦舞台，复用现有草土地块，仅绘制
    void DrawPlatforms() const; // 镜头模式内画平台
    void Unload();
    void SetLevel(LevelId level); // 只切换地图数据，不重复加载素材
    bool IsTutorial() const;
    bool IsBossArena() const;
    bool HasExit() const; // 第一、二图有下一关出口，BOSS房暂不设通关出口
    LevelId GetNextLevel() const; // 查询当前出口通向哪个关卡，不在这里切换地图
    bool HasEnemies() const;
    bool HasBoss() const; // 只在第三图放BOSS，第二图不再保留测试BOSS
    Vector2 GetBossSpawn() const; // 返回身体矩形左上角，不是贴图画布左上角
    int GetEnemyCount() const; // 教学图两只、第二图六只、BOSS房零只普通怪
    bool HasFallRespawn() const; // 教学/第二图都允许掉坑；BOSS房保留封闭边界
    void UpdateFallCheckpoint(const Rectangle& player, bool grounded); // 只在确实踩到安全地面后保存
    Vector2 GetFallRespawnPoint() const; // 掉坑后回到最后安全点，不重开整局
    Vector2 GetPlayerSpawn() const; // 当前关卡的玩家出生点
    Vector2 GetEnemySpawn(int index = 0) const; // 当前关卡的敌人出生点
    Rectangle GetExitBounds() const; // 第一/二图右端出口；BOSS房返回空矩形
    void DrawTutorialGuides(const Font& font,
                            const KeyPrompts& prompts) const; // 固定世界坐标；在BeginMode2D内部绘制，不作为HUD
    void DrawExit(const Font& font, const KeyPrompts& prompts) const; // 在世界坐标中绘制第一/二图出口
    const std::vector<Rectangle>& GetPlatforms() const; // 只读地图，碰撞不能改平台
    float GetWidth() const;
    float GetHeight() const;

private:
    void DrawCliffEdges() const; // 只给没有相邻地块遮挡的竖面补装饰
    enum class TreeSpecies
    {
        Original,
        Oak,
        Pine,
        Birch
    };
    struct TreeDecoration
    {
        Vector2 feet;
        TreeSpecies species;
        float height;
        int phase;
    }; // 按高度等比例缩放，根部位置不变
    struct SmallDecoration
    {
        int sprite;
        Vector2 feet;
        float scale;
    };
    std::vector<TreeDecoration> trees;
    std::vector<SmallDecoration> smallDecorations;
    float decorationTime = 0.0f;
    Texture2D treeTexture = {}; // 少量原16帧动态树
    Texture2D treeTypes[3] = {}; // 已认可的阔叶/针叶/桦树，每种只载入一张共享纹理
    Texture2D smallDecorationTexture = {};
    Shader foliageShader = {};
    int foliageLocations[3] = {-1, -1, -1};
    Texture2D forestTexture = {};
    Texture2D terrainTexture = {};
    Texture2D cliffEdgeTexture = {}; // 窄幅崖面：裂缝、石沿、少量苔草，不参与碰撞
    Texture2D floatingTerrainTexture = {}; // 用户提供的透明悬空平台，独立于高台纹理
    Vector2 fallRespawnPoint = {480, 280}; // 当前关卡的安全复位点
    LevelId currentLevel = LevelId::Main; // 默认保留原关卡；标题开始时显式进入教学图
    std::vector<Rectangle> platforms = {{0, 550, GameConfig::WorldWidth, 50}, // 地面宽度等于世界宽度
                                        {200, 430, 160, 20},
                                        {430, 330, 160, 20}};
};

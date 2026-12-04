#pragma once
#include "GameConfig.h"
#include "World.h"
#include "Player.h"
#include "Enemy.h"
#include "Combat.h"
#include "CarryController.h"
#include "ParryEffects.h"
#include "PlayerVisual.h"
#include "CameraController.h"
#include "GameAudio.h"
#include "PauseMenu.h"
#include "EndingScene.h"
#include "Boss.h"
#include "IntroScene.h"
#include "Hud.h"
#include "TitleScreen.h"
#include "GameText.h"
#include <array>

// 管理整局游戏的资源与流程；不接管Player/Combat等模块内部的玩法规则。
class Game
{
public:
    int Run(); // 从main调用：初始化、逐帧运行、释放资源，最后返回退出码。
private:
    enum class Screen
    {
        Title,
        Playing,
        Intro,
        Ending
    };
    void Initialize();
    void Shutdown();
    void ResetActors();
    void StartNewGame();
    void EnterLevel(LevelId nextLevel);
    void RetryCurrentLevel();
    void ReturnToTitle();
    bool UpdatePauseMenu();
    void UpdateTitle(float deltaTime);
    void UpdateIntro(float deltaTime);
    void UpdateEnding(float deltaTime);
    void UpdateDefeatMenu(const PlayerInput& input);
    void UpdatePlaying(float deltaTime);
    void UpdateBattle(float deltaTime, const PlayerInput& input);
    void UpdateLevelTravel(const PlayerInput& input);
    void UpdatePresentation(float deltaTime, const PlayerInput& input);
    void UpdateAudio(float deltaTime, bool pausedThisFrame);
    void Draw();
    void DrawWorld();

    World world;
    Player player;
    std::array<Enemy, GameConfig::MaxEnemies> enemies; // 固定地址供Combat记录同一剑命中的对象。
    Combat combat;
    CarryController carry;
    ParryEffects parryEffects;
    PlayerVisual playerVisual;
    CameraController camera;
    GameAudio gameAudio;
    PauseMenu pauseMenu;
    EndingScene ending;
    Boss boss;
    IntroScene intro;
    Hud hud;
    TitleScreen title;
    Sound uiFeedback = {};
    Sound footstepSound = {};
    Sound enemyFootstepSound = {};
    static constexpr float uiVolume = 0.40f;
    static constexpr float walkVolume = 0.34f;
    static constexpr float runVolume = 0.44f;
    static constexpr float enemyFootstepVolume = 0.28f;
    Screen screen = Screen::Title;
    bool exitRequested = false;
    bool showCollision = false;
    int defeatSelectedOption = 0;
};

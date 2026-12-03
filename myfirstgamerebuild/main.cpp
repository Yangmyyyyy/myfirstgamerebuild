#include "raylib.h"
#include "GameConfig.h"
#include "World.h"
#include "Player.h"
#include "PlayerInput.h"
#include "Enemy.h"
#include "Combat.h"
#include "PlayerVisual.h"
#include "CameraController.h"
#include "Hud.h"
#include "TitleScreen.h"
#include "GameText.h"
#include "GameAudio.h"
#include "ParryEffects.h"
#include "PauseMenu.h"
#include "EndingScene.h"
#include "Boss.h"
#include "IntroScene.h"
#include <filesystem>
#include <array> // 固定敌人对象地址，避免复制纹理或让命中名单失效

// Day08：main只安排顺序。找具体规则时，进入对应模块的.cpp，不需要翻一个长函数。
int main()
{
    InitWindow(GameConfig::ScreenWidth, GameConfig::ScreenHeight, GameText::Title);
    SetExitKey(KEY_NULL); // Esc由暂停确认框接管，只有标题的退出选项关闭程序
    SetTargetFPS(60); // 目标刷新率，所有逻辑按正常时间推进
    InitAudioDevice(); // 声音设备只初始化一次，不放进每帧循环
    namespace fs = std::filesystem;
    fs::path resourceDir = "resources";
    if (!fs::exists(resourceDir / "hero" / "hero_idle_8.png"))
        resourceDir = fs::path(GetApplicationDirectory()) / "resources";
    World world;
    Player player;
    std::array<Enemy, GameConfig::MaxEnemies> enemies; // 第二图六只，固定地址供每剑命中名单引用
    Enemy& enemy = enemies[0]; // 保留原Player/Hud接口需要的第一只引用，不复制对象
    Combat combat;
    ParryEffects parryEffects; // 只管理成功パリィ后的短暂火花，不参与伤害
    PlayerVisual playerVisual;
    CameraController camera;
    GameAudio gameAudio;
    PauseMenu pauseMenu;
    EndingScene ending;
    Boss boss; // 正式BOSS对象，调试预览入口已移除
    IntroScene intro; // 开场独立演员，只负责演出，不结算正式战斗
    gameAudio.Load(resourceDir.string().c_str()); // 新BGM和战斗音效只加载一次
    for (Enemy& current : enemies) current.Load(resourceDir.string().c_str()); // 各对象只加载一次，切图和重试不重载
    world.Load(resourceDir.string().c_str()); // 窗口创建后才加载纹理
    world.SetLevel(LevelId::Main); // 开始游戏时会切到教学图
    boss.Load(resourceDir.string().c_str()); // 原素材只加载一次，重开不重复读图
    playerVisual.Load(resourceDir.string().c_str());
    intro.Load(resourceDir.string().c_str());
    Sound uiFeedback = {};
    Sound footstepSound = {};
    Sound enemyFootstepSound = {};
    constexpr float uiVolume = 0.40f; // 界面反馈比原素材音量轻一些
    constexpr float walkVolume = 0.34f;
    constexpr float runVolume = 0.44f;
    constexpr float enemyFootstepVolume = 0.28f; // 给哥布林留出独立音量，轻于玩家脚步
    if (IsAudioDeviceReady())
    {
        uiFeedback = LoadSound((resourceDir / "audio" / "ui_feedback.ogg").string().c_str());
        if (IsSoundValid(uiFeedback)) SetSoundVolume(uiFeedback, uiVolume);
        footstepSound = LoadSound((resourceDir / "audio" / "footstep.ogg").string().c_str());
        enemyFootstepSound = LoadSound((resourceDir / "audio" / "enemy_footstep.ogg").string().c_str());
        if (IsSoundValid(enemyFootstepSound)) SetSoundVolume(enemyFootstepSound, enemyFootstepVolume);
    }
    Hud hud;
    hud.Load(resourceDir.string().c_str()); // HUD纹理只加载一次，和角色资源一样在窗口创建后准备
    TitleScreen title;
    title.Load(resourceDir.string().c_str());
    enum class Screen { Title, Playing, Intro, Ending }; // 标题界面不推进战斗，不改变原来的战斗模块
    Screen screen = Screen::Title;
    bool exitRequested = false;
    bool showCollision = false;
    int defeatSelectedOption = 0; // 失败菜单当前选中项：0重新挑战，1返回标题
    auto resetEnemies = [&]()
    {
        parryEffects.Clear(); // 开始、重试或切图时，旧火花不能留在新位置
        gameAudio.StopBossSounds(); // 重试/切图前停止旧BOSS动作声
        boss.Reset(world.GetBossSpawn()); // 先切关卡，再取得该地图出生点，清BOSS血量/动作
        for (int i=0; i<world.GetEnemyCount(); ++i)
            enemies[i].Reset(world.GetEnemySpawn(i), world.IsTutorial()); // 只重置本关启用的怪；进入下一关时再按新出生点重置
    };
    auto returnToTitle = [&]()
    {
        pauseMenu.Close();
        gameAudio.StopAllEffects();
        gameAudio.SetPaused(false);
        for (Sound effect : {footstepSound,enemyFootstepSound}) if (IsSoundValid(effect)) StopSound(effect);
        combat.Cancel();
        parryEffects.Clear();
        defeatSelectedOption = 0;
        showCollision = false;
        title.ResetMenu();
        screen = Screen::Title;
    };
    while (!exitRequested && !WindowShouldClose())
    {
        float deltaTime = GetFrameTime(); // 本帧真实经过的秒数；已移除慢动作，不再乘时间倍率
        bool openedPause = false;
        if (screen != Screen::Title && !pauseMenu.IsOpen() && IsKeyPressed(KEY_ESCAPE))
        {
            pauseMenu.Open();
            gameAudio.SetPaused(true);
            for (Sound effect : {footstepSound,enemyFootstepSound}) if (IsSoundValid(effect)) StopSound(effect);
            openedPause = true;
        }
        bool pausedThisFrame = pauseMenu.IsOpen(); // 即使本帧选“否”，也等下帧再更新游戏，避免输入穿透
        if (pausedThisFrame)
        {
            if (!openedPause) // 打开时的Esc只开菜单，不在同一帧又把它关掉
            {
                int previous = pauseMenu.GetSelected();
                PauseAction action = pauseMenu.Update(ReadTitleInput(),title);
                if ((previous != pauseMenu.GetSelected() || action != PauseAction::None) && IsSoundValid(uiFeedback))
                    PlaySound(uiFeedback);
                if (action == PauseAction::ReturnTitle) returnToTitle();
                else if (action == PauseAction::Resume)
                {
                    pauseMenu.Close();
                    gameAudio.SetPaused(false);
                }
            }
        }
        else if (screen == Screen::Title)
        {
            int previousOption = title.GetSelectedButton();
            bool wasShowingCredits = title.IsShowingCredits();
            TitleAction action = title.Update(deltaTime, ReadTitleInput());
            bool menuChanged = title.GetSelectedButton() != previousOption ||
                               title.IsShowingCredits() != wasShowingCredits;
            if ((menuChanged || action != TitleAction::None) && IsSoundValid(uiFeedback))
                PlaySound(uiFeedback); // 切换选项或页面、确认按钮时，同一帧只响一次
            if (action == TitleAction::Start)
            {
                world.SetLevel(LevelId::Tutorial); // 新的一局先从教学关卡开始
                player.Reset(world.GetPlayerSpawn());
                resetEnemies();
                camera.Update(player.GetBounds(), world.GetWidth(),world.IsBossArena()); // 首个游戏画面也使用正确镜头边界
                combat.Cancel(); // 清除上一局的攻击和连击预约
                intro.Reset();
                ending.Reset();
                screen = Screen::Intro; // 标题开始先播开场，演出结束才进入第一张教学图
            }
            else if (action == TitleAction::Quit) exitRequested = true;
        }
        else if(screen==Screen::Intro)
        {
            intro.Update(deltaTime,IsKeyPressed(KEY_L)); // 暂停期间仍每帧读取新的L
            IntroEvents events=intro.ConsumeEvents();
            if(events.heroStep && IsSoundValid(footstepSound))
            {
                SetSoundVolume(footstepSound,runVolume);PlaySound(footstepSound);
            }
            if(events.bossStep)gameAudio.PlayBossStep();
            if(events.slide)gameAudio.PlaySlide();
            if(events.swing)gameAudio.PlaySwing();
            if(events.hit){gameAudio.PlayBossHit();gameAudio.PlayBossHurt();}
            if(intro.IsWaiting())
            {
                gameAudio.StopBossSounds();gameAudio.StopSlide();
                if(IsSoundValid(footstepSound))StopSound(footstepSound);
            }
            if(intro.IsFinished())
            {
                world.SetLevel(LevelId::Tutorial);
                player.Reset(world.GetPlayerSpawn());resetEnemies();combat.Cancel();
                camera.Update(player.GetBounds(),world.GetWidth(),world.IsBossArena());
                screen=Screen::Playing; // 主角完全跑出右侧并淡出后，才初始化第一图
            }
        }
        else if (screen == Screen::Ending)
        {
            ending.Update(deltaTime);
            if (ending.IsFinished()) returnToTitle();
        }
        else if (screen == Screen::Playing)
        {
            PlayerInput input = ReadPlayerInput(); // 先读这一帧的输入
            if (player.IsDead()) // 只有死亡后，才处理失败菜单
            {
                int previousOption = defeatSelectedOption;
                if (IsKeyPressed(KEY_UP) || IsKeyPressed(KEY_W))
                {
                    defeatSelectedOption = 0; // 按上或W，选中重新挑战
                }

                if (IsKeyPressed(KEY_DOWN) || IsKeyPressed(KEY_S))
                {
                    defeatSelectedOption = 1; // 按下或S，选中返回标题
                }
                Vector2 mousePosition = GetMousePosition(); // 获取鼠标在窗口中的横、纵坐标
                Vector2 mouseMovement = GetMouseDelta(); // 获取鼠标这一帧移动了多少
                bool mouseClicked = IsMouseButtonPressed(MOUSE_BUTTON_LEFT); // 是否刚按下鼠标左键
                bool mouseMoved = mouseMovement.x != 0 || mouseMovement.y != 0; // 横向或纵向移动过，就得到true
                bool clickedOption = false; // 默认没有点击任何按钮

                if (mouseMoved || mouseClicked) // 鼠标有操作时，才用它修改选中项
                {
                    for (int i = 0; i < 2; ++i) // 分别检查第0项和第1项
                    {
                        bool mouseOnButton = CheckCollisionPointRec(
                            mousePosition, // 要检查的鼠标位置
                            title.GetDefeatButtonBounds(i)); // 当前按钮的矩形范围

                        if (mouseOnButton)
                        {
                            defeatSelectedOption = i; // 鼠标指向哪一项，就选中哪一项
                            clickedOption = mouseClicked; // 在按钮上按了左键，才算确认点击
                        }
                    }
                }
                bool confirmed = IsKeyPressed(KEY_ENTER) || clickedOption; // Enter或点击按钮，都算确认
                if ((confirmed || defeatSelectedOption != previousOption) && IsSoundValid(uiFeedback))
                    PlaySound(uiFeedback); // 失败菜单也沿用同一套选择和确认反馈
                bool choseRetry = confirmed && defeatSelectedOption == 0; // 按下确认，并且选中了重新挑战
                bool choseTitle = confirmed && defeatSelectedOption == 1; // 按下确认，并且选中了返回标题

                if (input.restartPressed || choseRetry) // R快捷重开，或者确认了重新挑战
                {
                    player.Reset(world.GetPlayerSpawn()); // 死亡重试：当前关卡入口满血重生，BOSS房也不回第一图
                    resetEnemies();
                    combat.Cancel(); // 清除攻击记录
                    defeatSelectedOption = 0; // 下次失败时，默认选中重新挑战
                }
                else if (choseTitle)
                {
                    returnToTitle(); // 与暂停/结尾共用清理，不重载素材
                    // 继续走到EndDrawing，让raylib刷新输入，避免同一次点击再次触发标题按钮
                }
            }
            if (screen == Screen::Playing) // 返回标题的当帧，跳过旧战斗更新，但仍正常绘制和刷新输入
            {
                parryEffects.Update(deltaTime); // 先推进旧火花，再处理本帧新接触；失败画面也会自然散去
                if (!player.IsDead()) // 玩家没有死亡，才更新战斗和角色运动
                {
                    combat.UpdateTimers(deltaTime); // 推进攻击时间
                    for (int i=0; i<world.GetEnemyCount(); ++i)
                    {
                        bool enemyFootstep = enemies[i].Update(deltaTime, world, player.GetBounds());
                        if (enemyFootstep && IsSoundValid(enemyFootstepSound))
                            PlaySound(enemyFootstepSound); // 教学怪不移动，所以不产生脚步
                    }
                    if(world.HasBoss())boss.Update(deltaTime,world,player.GetBounds()); // 与敌人同样受失败/暂停菜单控制
                    player.Update(deltaTime, input, world, combat, enemy); // 更新玩家输入和运动
                    if (player.ConsumeJumpStarted()) gameAudio.PlayJump(); // 更新确认成功后才响，空按不响
                    if (player.ConsumeLanded()) gameAudio.PlayLand(); // 使用物理落地事件，不用动画帧猜测
                    if (player.ConsumeDashStarted()) gameAudio.PlaySlide(); // 先处理发动条件，再播放；冷却/死亡时不误响
                    if (world.HasFallRespawn())
                    {
                        world.UpdateFallCheckpoint(player.GetBounds(), player.IsGrounded());
                        if (player.GetBounds().y > world.GetHeight() + 120.0f)
                        {
                            player.RespawnAt(world.GetFallRespawnPoint()); // 回当前关卡安全点，保留血量，也不复活已击败的小怪
                            combat.Cancel();
                        }

                    }
                    if (world.HasExit() && input.interactPressed &&
                        CheckCollisionRecs(player.GetBounds(), world.GetExitBounds()))
                    {
                        LevelId nextLevel = world.GetNextLevel(); // 先读取旧关卡的出口目标
                        world.SetLevel(nextLevel); // 再替换地图，避免读到新关卡的下一个出口
                        player.RespawnAt(world.GetPlayerSpawn()); // 切图保留当前血量，清旧动作并移动到新关卡出生点
                        resetEnemies();
                        combat.Cancel(); // 攻击与连击不跨地图保留
                        defeatSelectedOption = 0;
                    }
                    // 先结算玩家对所有敌人的攻击，再结算敌人出刀；死亡目标不再反击。
                    for (int i=0; i<world.GetEnemyCount(); ++i)
                        if (combat.ResolvePlayerAttack(player, enemies[i])) gameAudio.PlayEnemyHit();
                    if(world.HasBoss()) combat.ResolvePlayerKick(player,boss); // 先查真实踢中，再决定能否打断
                    if(world.HasBoss()&&combat.ResolvePlayerAttack(player,boss))gameAudio.PlayBossHit();
                    for (int i=0; i<world.GetEnemyCount(); ++i)
                    {
                        if (enemies[i].ConsumeSwingStarted()) gameAudio.PlayEnemySwing(); // 普攻结算后检查，死亡怪不再空挥
                        if (combat.ResolveEnemyAttack(player, enemies[i])) gameAudio.PlayEnemyAttackHit();
                        // 弹反/冲刺无敌/受伤冷却挡住伤害时，Resolve返回false，不播命中声。
                    }

                    if(world.HasBoss() && combat.ResolveBossAttack(player,boss))gameAudio.PlayPlayerHurt();
                    if(world.HasBoss() && combat.ResolveBossSpell(player,boss))gameAudio.PlayPlayerHurt();
                    if(world.HasBoss())
                    {
                        BossAudioEvents events=boss.ConsumeAudioEvents(); // 战斗结算后取走，致命伤可取消旧事件
                        if(events.death)gameAudio.PlayBossDeath();
                        else
                        {
                            if(events.step)gameAudio.PlayBossStep();
                            if(events.swing)gameAudio.PlayBossSwing();
                            if(events.spell)gameAudio.PlayBossSpell();
                            if(events.hurt)gameAudio.PlayBossHurt();
                        }
                    }
                    if (combat.ConsumeSwingStarted()) gameAudio.PlaySwing(); // 挥出时才响，预约按键不直接播放
                }

                if (player.IsDead()) // 上面的敌人攻击可能刚刚让玩家死亡
                {
                    combat.Cancel(); // 死亡后立即清除攻击和连击预约
                }
                // 玩家移动和状态处理完成后，再结算攻击命中
                world.UpdateDecorations(deltaTime); // 风吹树冠继续摆动，不参与敌人/玩家的碰撞
                camera.Update(player.GetBounds(), world.GetWidth(),world.IsBossArena()); // 使用玩家处理后的最新位置
                PlayerVisualState visualState = player.GetVisualState(input.running); // 先取得移动、跳跃等已有外观信息
                visualState.attacking = combat.IsAttacking(); // 把当前是否攻击填进外观信息
                visualState.attackTimeLeft = combat.GetTimeLeft(); // 把攻击剩余时间也填进去
                visualState.comboStep = combat.GetComboStep(); // 取得当前攻击段数，填入外观快照
                bool footstep = playerVisual.Update(deltaTime, visualState); // 动画推进后报告这一帧有没有踩地
                // 先选好本帧的盾牌姿势，再把已结算的接触事件贴到这一帧的盾沿。
                ParryImpact impact;
                while (combat.ConsumeParryImpact(impact))
                {
                    Vector2 origin = playerVisual.GetParrySparkOrigin(
                        player.GetBounds(), impact.position, impact.direction);
                    parryEffects.Spawn(origin, impact.direction);
                    gameAudio.PlayParrySuccess(); // 同一条成功接触事件同时出火花与金属声
                }
                if (footstep && IsSoundValid(footstepSound))
                {
                    SetSoundVolume(footstepSound, visualState.running ? runVolume : walkVolume);
                    PlaySound(footstepSound); // 走跑都用这段素材，音高与原音效相同
                }
                if (input.debugPressed) showCollision = !showCollision;
            }
        }

        AudioScene audioScene = AudioScene::Title;
        Screen musicScreen = screen;
        if(musicScreen==Screen::Intro)audioScene=AudioScene::Level; // 开场沿用第一图音乐，接图不断曲
        if (musicScreen == Screen::Playing)
        {
            if (world.IsBossArena())
            {
                if (player.IsDead()) audioScene = AudioScene::BossDefeat;
                else if (boss.IsDead()) audioScene = AudioScene::BossVictory; // 伤害结算之后读取，击败当帧开始淡出
                else audioScene = AudioScene::Boss;
            }
            else audioScene=player.IsDead()?AudioScene::Defeat:AudioScene::Level;
        }
        if (screen == Screen::Ending)
            audioScene = ending.IsRolling() ? AudioScene::Title : AudioScene::BossVictory;
        if (!pauseMenu.IsOpen())
        {
            bool bossBattleRunning=screen==Screen::Playing && world.HasBoss() && !player.IsDead();
            if(!bossBattleRunning && screen!=Screen::Intro)gameAudio.StopBossSounds();
            bool charging=screen==Screen::Intro?intro.IsCharging():bossBattleRunning && boss.GetState()==BossState::CastWindup;
            gameAudio.SetBossCharging(charging);
        }
        gameAudio.Update(audioScene,pausedThisFrame ? 0.0f : deltaTime); // 画面每帧刷新，暂停时音频内部也不走时
        if (screen == Screen::Playing && !pausedThisFrame && world.HasBoss() && boss.IsDead() &&
            gameAudio.IsBossVictoryFinished())
        {
            ending.Reset();
            combat.Cancel();
            gameAudio.StopAllEffects();
            screen = Screen::Ending; // 必须等实际胜利音效播完，再开始黑屏淡出
        }

        BeginDrawing();
        if(screen==Screen::Intro)intro.Draw(world,title.GetFont(),title.GetKeyPrompts());
        else if (screen == Screen::Ending && ending.IsRolling()) ending.Draw(title.GetFont());
        else if (screen == Screen::Title)
        {
            title.Draw();
        }
        else
        {
            ClearBackground(SKYBLUE);
            world.DrawBackground(); // 固定远景在镜头外
            BeginMode2D(camera.GetCamera());
            world.DrawDecorations(); // 在平台和角色后方，树根贴草地，人物始终清楚
            world.DrawPlatforms();
            world.DrawTutorialGuides(title.GetFont(),title.GetKeyPrompts()); // 与平台同一世界坐标，镜头移动时自然移出画面
            world.DrawExit(title.GetFont(),title.GetKeyPrompts()); // 第一/二图的世界坐标出口，第三BOSS房不画
            if(world.HasBoss())boss.DrawSpell(player.GetBounds()); // 法术放在人物后方，底部贴脚底但不遮住角色
            for (int i=0; i<world.GetEnemyCount(); ++i) enemies[i].Draw();
            if(world.HasBoss())boss.Draw(); // BOSS画在玩家之前，命中反馈仍由真实状态决定
            playerVisual.Draw(player.GetBounds());
            parryEffects.Draw(); // 和角色同一世界相机，画在角色前方以看清接触瞬间
            if (showCollision)
            {
                combat.DrawAttackBox(player); // 普攻框也只在主动调试时显示
                DrawRectangleLinesEx(player.GetBounds(),1.0f,LIME);
                if(player.IsKickActive()) DrawRectangleLinesEx(player.GetKickBox(),1.0f,RED); // F1看踢击真实生效框
                if(world.HasBoss()&&boss.IsReady()&&!boss.IsDead())
                {
                    const Rectangle& bounds=boss.GetBounds();
                    DrawRectangleLinesEx(bounds,1.0f,LIME);
                    if(boss.IsMeleeActive())DrawRectangleLinesEx(boss.GetAttackBox(),2.0f,RED);
                    if(boss.GetState()==BossState::Spell)
                        DrawRectangleLinesEx(boss.GetSpellAttackBox(player.GetBounds()),2.0f,
                            boss.IsSpellActive()?RED:ORANGE); // F1：红色生效，橙色只显示范围/尚不伤人
                    DrawTextEx(title.GetFont(),TextFormat(GameText::BossHealthDebug,boss.GetHealth(),GameConfig::BossMaxHealth),
                        {bounds.x-30,bounds.y-32},24,0,YELLOW); // F1时才显示，不提前加正式血条UI
                }
            }
            EndMode2D();
            hud.Draw(player, boss, playerVisual, world, showCollision, title.GetFont()); // 界面固定在窗口上
            if (player.IsDead()) // 玩家死亡后，才显示失败菜单
            {
                title.DrawDefeatMenu(defeatSelectedOption); // 把当前选中项传给绘制函数
            }
        }
        if (screen == Screen::Ending && !ending.IsRolling()) ending.Draw(title.GetFont());
        pauseMenu.Draw(title); // 最后覆盖暂停菜单；全程仍执行EndDrawing刷新输入
        EndDrawing();
    }

    intro.Unload(); // 演出演员先释放，窗口/声音设备此时还在
    boss.Unload(); // 释放正式BOSS纹理
    hud.Unload(); // 头像、边框与空框Shader在窗口关闭前释放
    title.Unload(); // 字体与菜单纹理在关闭窗口前释放
    for (Enemy& current : enemies) current.Unload(); // 每份纹理各释放一次，再关闭窗口
    playerVisual.Unload(); // 在CloseWindow之前释放GPU资源
    world.Unload();
    if (IsSoundValid(uiFeedback)) UnloadSound(uiFeedback);
    if (IsSoundValid(footstepSound)) UnloadSound(footstepSound);
    if (IsSoundValid(enemyFootstepSound)) UnloadSound(enemyFootstepSound);
    gameAudio.Unload(); // Music/Sound必须在声音设备关闭前释放
    if (IsAudioDeviceReady()) CloseAudioDevice();
    CloseWindow();
    return 0;
}

// Day08 日末复盘（2026-11-23）：素材接入与模块拆分由助手代做，攻击逻辑由你亲自完成。
// 先读输入，再更新攻击时间和玩家物理，最后ResolvePlayerAttack结算；绘制不负责扣血。
// class是类型，player/combat是具体对象；对象.函数()调用功能，类名::函数()是.cpp中的实现。
// .h声明接口，.cpp写实现；public供外部调用，private保存模块自己管理的数据。
// main里的GetVisualState提供快照，Draw(player.GetBounds())把选好的图片连接到玩家位置。
// 明天复习：先看本文件流程，再看Combat的TryStart/Cancel/ResolvePlayerAttack，不必一次读完所有类。
// 前摇/生效/后摇今天只介绍了概念，当前仍是0.2秒攻击；练习题未回答，不记为已掌握。

// Day09日末：用户亲写敌人Update、走2秒/停1.5秒、换向和地图引用传参。
// 历史Day09：当时还有接触伤害；当前顺序见下方Day12复盘。
// 外观包、slim_v2体型修订、锚点、色板Shader由助手代做，仍需逐步学习。
// 历史Day09未实现项，现已在Day10至Day12逐步接入，以最新复盘为准。

// 重做Day10复盘：Enemy::Update新增第三参数player.GetBounds()，提供玩家只读矩形。
// 玩家本帧处理完发动/取消攻击后，把Combat状态填入visualState，再交给动画模块。
// 用户接入第一段竖劈；素材和后续帧节奏/锚点修正由助手代做，仍待学习。
// 历史Day10：当时首刀整段有效；Day11已改为三连击独立生效窗口。

// 重做Day11日末：用户按提示完成生效窗口、连击预约、GetComboStep与动作数据传递。
// 当前顺序：计时→玩家输入/物理→攻击结算→镜头→补外观快照→视觉更新→绘制。
// 第三段下蹲横扫；C键滑铲；镜头1.2。前踏/素材/镜头调整由助手代做，需分开复习。
// 历史Day11：当时敌人尚无追击/主动攻击；Day12已接入，韧性/处决仍未实现。

// 重做Day12日末流程：读输入→普通攻击计时→敌人Update→玩家Update→玩家攻击→敌人攻击→镜头/快照/绘制。
// K按下只有一帧，但Player的parryTimeLeft跨帧保留；快照只传数据，实际免伤在Combat结算。
// 当前已接通单敌人基础战斗和弹反；尚无韧性、破防、处决与慢动作。
// 弹反素材体型被用户指出不一致，保留为待修正检查点，下次以待机原图修正后再推进。

// 重做Day13当前流程（此前Day12“尚无韧性”为历史状态）：
// 用户试玩后决定移除慢动作：GetFrameTime直接提供正常deltaTime，不再换算时间倍率。
// 保留前0.4秒受击过渡与总2秒破防，正常绘制仍为目标60帧。
// 声音设备/音效在循环外创建；破防事件在Combat结算后消费并PlaySound一次，退出时释放。
// 音频与动画过渡由助手代做，不等于用户已经独立掌握音频生命周期与事件消费。

// Day13 标题界面由助手代做：Title只更新原地跑步与菜单，Playing才读取玩家输入并更新战斗。
// 菜单/制作信息/HUD共用打包的日文字体；文字集中在GameText.h，不依赖电脑安装字体。
// 此轮没有接胜利/关卡结束页面，也没有把玩家、敌人等做整局重置，后续学习再逐步完成。

// 教学关卡第一版由助手代做：World::SetLevel换平台数据；移动/碰撞仍共用原系统。
// 开始→教学，重试→当前关卡，教学出口E→原长图；不跳过EndDrawing，也不在同帧重复读菜单。

// 重做Day14日末复习：先更新旧计时和双方实体，再结算玩家攻击/踢击，然后结算敌人伤害。
// 本帧先杀死BOSS就不再被它攻击；声音事件在战斗结算后消费，避免死亡后补响旧动作。
// 画面使用最终位置：世界/法术/人物都在同一Camera中，HUD和菜单在Camera外。
// 历史F2/F3调试入口现已移除；F1仍可主动查看碰撞框，每轮执行EndDrawing。
// 今日完成属于助手代做/自动验证，用户还需学习状态与事件；弹反手感未验收，明日优先。

// 重做Day15日末复习（2026-12-02，跨午夜仍算同一次学习）：
// 场景负责选择更新谁：标题、开场、游戏、结尾各走自己的Update，暂停时暂不更新。
// 暂停也必须每轮EndDrawing，让窗口正常刷新并推进输入，避免同一次点击穿透到下一页。
// 胜利声真实播放结束后才进入Ending；字幕与制作情報共用GameText::CreditsLines。
// HUD在EndMode2D之后读取真实血量绘制，不跟世界镜头走，不另外保存一份血量。
// 今日场景、音频、UI与踢击前踏主要由助手实现，尚需逐项复盘，不等于已独立掌握。

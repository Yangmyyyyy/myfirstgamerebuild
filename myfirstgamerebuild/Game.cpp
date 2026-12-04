#include "Game.h"
#include <filesystem>

// Game只安排流程，具体移动、伤害、AI和动画仍调用各自的模块。
int Game::Run()
{
    Initialize();
    while (!exitRequested && !WindowShouldClose())
    {
        float deltaTime = GetFrameTime(); // 本帧秒数，保持现有时间规则。
        bool pausedThisFrame = UpdatePauseMenu();
        if (!pausedThisFrame)
        {
            switch (screen)
            {
            case Screen::Title:
                UpdateTitle(deltaTime);
                break;
            case Screen::Intro:
                UpdateIntro(deltaTime);
                break;
            case Screen::Playing:
                UpdatePlaying(deltaTime);
                break;
            case Screen::Ending:
                UpdateEnding(deltaTime);
                break;
            }
        }
        UpdateAudio(deltaTime, pausedThisFrame);
        Draw(); // 所有场景和暂停状态都完成BeginDrawing/EndDrawing，不跳过输入刷新。
    }
    Shutdown();
    return 0; // 正常结束，把退出码交回main。
}

// 先创建窗口/音频设备，再加载所有模块资源。
void Game::Initialize()
{
    InitWindow(GameConfig::ScreenWidth, GameConfig::ScreenHeight, GameText::Title);
    SetExitKey(KEY_NULL); // Esc由暂停确认框接管，只有标题的退出选项关闭程序
    SetTargetFPS(60); // 目标刷新率，所有逻辑按正常时间推进
    InitAudioDevice(); // 声音设备只初始化一次，不放进每帧循环
    namespace fs = std::filesystem;
    fs::path resourceDir = "resources";
    if (!fs::exists(resourceDir / "hero" / "hero_idle_8.png"))
        resourceDir = fs::path(GetApplicationDirectory()) / "resources";
    gameAudio.Load(resourceDir.string().c_str()); // 新BGM和战斗音效只加载一次
    for (Enemy& current : enemies)
        current.Load(resourceDir.string().c_str()); // 各对象只加载一次，切图和重试不重载
    world.Load(resourceDir.string().c_str()); // 窗口创建后才加载纹理
    world.SetLevel(LevelId::Main); // 开始游戏时会切到教学图
    boss.Load(resourceDir.string().c_str()); // 原素材只加载一次，重开不重复读图
    playerVisual.Load(resourceDir.string().c_str());
    intro.Load(resourceDir.string().c_str());
    if (IsAudioDeviceReady())
    {
        uiFeedback = LoadSound((resourceDir / "audio" / "ui_feedback.ogg").string().c_str());
        if (IsSoundValid(uiFeedback))
            SetSoundVolume(uiFeedback, uiVolume);
        footstepSound = LoadSound((resourceDir / "audio" / "footstep.ogg").string().c_str());
        enemyFootstepSound = LoadSound((resourceDir / "audio" / "enemy_footstep.ogg").string().c_str());
        if (IsSoundValid(enemyFootstepSound))
            SetSoundVolume(enemyFootstepSound, enemyFootstepVolume);
    }
    hud.Load(resourceDir.string().c_str()); // HUD纹理只加载一次，和角色资源一样在窗口创建后准备
    title.Load(resourceDir.string().c_str());
}

// 先释放模块资源，再关闭音频设备和窗口。
void Game::Shutdown()
{
    carry.Clear(player);
    intro.Unload(); // 演出演员先释放，窗口/声音设备此时还在
    boss.Unload(); // 释放正式BOSS纹理
    hud.Unload(); // 头像、边框与空框Shader在窗口关闭前释放
    title.Unload(); // 字体与菜单纹理在关闭窗口前释放
    for (Enemy& current : enemies)
        current.Unload(); // 每份纹理各释放一次，再关闭窗口
    playerVisual.Unload(); // 在CloseWindow之前释放GPU资源
    world.Unload();
    if (IsSoundValid(uiFeedback))
        UnloadSound(uiFeedback);
    if (IsSoundValid(footstepSound))
        UnloadSound(footstepSound);
    if (IsSoundValid(enemyFootstepSound))
        UnloadSound(enemyFootstepSound);
    gameAudio.Unload(); // Music/Sound必须在声音设备关闭前释放
    if (IsAudioDeviceReady())
        CloseAudioDevice();
    CloseWindow();
}

// 切换关卡数据以后，再按本关出生点重置敌人/BOSS与表现事件。
void Game::ResetActors()
{
    carry.Clear(player); // 在敌人Reset前清掉稳定地址上的旧搬运关系
    parryEffects.Clear(); // 开始、重试或切图时，旧火花不能留在新位置
    gameAudio.StopBossSounds(); // 重试/切图前停止旧BOSS动作声
    boss.Reset(world.GetBossSpawn()); // 先切关卡，再取得该地图出生点，清BOSS血量/动作
    for (int i = 0; i < world.GetEnemyCount(); ++i)
        enemies[i].Reset(world.GetEnemySpawn(i),
                         world.IsTutorial()); // 只重置本关启用的怪；进入下一关时再按新出生点重置
}

// 标题开始新一局：满血回教学图，先播放开场。
void Game::StartNewGame()
{
    world.SetLevel(LevelId::Tutorial); // 新的一局先从教学关卡开始
    player.Reset(world.GetPlayerSpawn());
    ResetActors();
    camera.Update(player.GetBounds(), world.GetWidth(), world.IsBossArena()); // 首个游戏画面也使用正确镜头边界
    combat.Cancel(); // 清除上一局的攻击和连击预约
    intro.Reset();
    ending.Reset();
    screen = Screen::Intro; // 标题开始先播开场，演出结束才进入第一张教学图
}

// 正常过关：先换地图，再保留HP清动作；不沿用旧攻击或连击。
void Game::EnterLevel(LevelId nextLevel)
{
    world.SetLevel(nextLevel); // 再替换地图，避免读到新关卡的下一个出口
    player.RespawnAt(world.GetPlayerSpawn()); // 切图保留当前血量，清旧动作并移动到新关卡出生点
    ResetActors();
    combat.Cancel(); // 攻击与连击不跨地图保留
    defeatSelectedOption = 0;
}

// 死亡重试：不切地图，在当前关卡入口满血重生并重置本关敌人。
void Game::RetryCurrentLevel()
{
    player.Reset(world.GetPlayerSpawn()); // 死亡重试：当前关卡入口满血重生，BOSS房也不回第一图
    ResetActors();
    combat.Cancel(); // 清除攻击记录
    defeatSelectedOption = 0; // 下次失败时，默认选中重新挑战
}

// 多个入口共用返回标题清理，避免漏掉暂停、声音或攻击状态。
void Game::ReturnToTitle()
{
    carry.Clear(player);
    pauseMenu.Close();
    gameAudio.StopAllEffects();
    gameAudio.SetPaused(false);
    for (Sound effect : {footstepSound, enemyFootstepSound})
        if (IsSoundValid(effect))
            StopSound(effect);
    combat.Cancel();
    parryEffects.Clear();
    defeatSelectedOption = 0;
    showCollision = false;
    title.ResetMenu();
    player.ClearRunInput();
    screen = Screen::Title;
}

// 打开菜单的Esc不同时关闭菜单；本帧即使恢复，也等下帧才推进游戏。
bool Game::UpdatePauseMenu()
{
    bool openedPause = false;
    if (screen != Screen::Title && !pauseMenu.IsOpen() && IsKeyPressed(KEY_ESCAPE))
    {
        pauseMenu.Open();
        player.ClearRunInput(); // 暂停前的一次点击不能和暂停后的点击拼成双击
        gameAudio.SetPaused(true);
        for (Sound effect : {footstepSound, enemyFootstepSound})
            if (IsSoundValid(effect))
                StopSound(effect);
        openedPause = true;
    }
    bool pausedThisFrame = pauseMenu.IsOpen(); // 即使本帧选“否”，也等下帧再更新游戏，避免输入穿透
    if (pausedThisFrame)
    {
        if (!openedPause) // 打开时的Esc只开菜单，不在同一帧又把它关掉
        {
            int previous = pauseMenu.GetSelected();
            PauseAction action = pauseMenu.Update(ReadTitleInput(), title);
            if ((previous != pauseMenu.GetSelected() || action != PauseAction::None) && IsSoundValid(uiFeedback))
                PlaySound(uiFeedback);
            if (action == PauseAction::ReturnTitle)
                ReturnToTitle();
            else if (action == PauseAction::Resume)
            {
                pauseMenu.Close();
                gameAudio.SetPaused(false);
            }
        }
    }
    return pausedThisFrame;
}

// 标题只处理菜单和原地跑步，不更新战斗。
void Game::UpdateTitle(float deltaTime)
{
    int previousOption = title.GetSelectedButton();
    bool wasShowingCredits = title.IsShowingCredits();
    TitleAction action = title.Update(deltaTime, ReadTitleInput());
    bool menuChanged = title.GetSelectedButton() != previousOption || title.IsShowingCredits() != wasShowingCredits;
    if ((menuChanged || action != TitleAction::None) && IsSoundValid(uiFeedback))
        PlaySound(uiFeedback); // 切换选项或页面、确认按钮时，同一帧只响一次
    if (action == TitleAction::Start)
        StartNewGame();
    else if (action == TitleAction::Quit)
        exitRequested = true;
}

// 开场演员和音效按既有阶段推进，结束后初始化教学关卡。
void Game::UpdateIntro(float deltaTime)
{
    intro.Update(deltaTime, IsKeyPressed(KEY_L)); // 暂停期间仍每帧读取新的L
    IntroEvents events = intro.ConsumeEvents();
    if (events.heroStep && IsSoundValid(footstepSound))
    {
        SetSoundVolume(footstepSound, runVolume);
        PlaySound(footstepSound);
    }
    if (events.bossStep)
        gameAudio.PlayBossStep();
    if (events.slide)
        gameAudio.PlaySlide();
    if (events.swing)
        gameAudio.PlaySwing();
    if (events.hit)
    {
        gameAudio.PlayBossHit();
        gameAudio.PlayBossHurt();
    }
    if (intro.IsWaiting())
    {
        gameAudio.StopBossSounds();
        gameAudio.StopSlide();
        if (IsSoundValid(footstepSound))
            StopSound(footstepSound);
    }
    if (intro.IsFinished())
    {
        world.SetLevel(LevelId::Tutorial);
        player.Reset(world.GetPlayerSpawn());
        ResetActors();
        combat.Cancel();
        camera.Update(player.GetBounds(), world.GetWidth(), world.IsBossArena());
        screen = Screen::Playing; // 主角完全跑出右侧并淡出后，才初始化第一图
    }
}

// 字幕结束时调用共用的返回标题流程。
void Game::UpdateEnding(float deltaTime)
{
    ending.Update(deltaTime);
    if (ending.IsFinished())
        ReturnToTitle();
}

// 失败菜单只决定重试还是回标题，绘制仍由Draw负责。
void Game::UpdateDefeatMenu(const PlayerInput& input)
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
            bool mouseOnButton = CheckCollisionPointRec(mousePosition, // 要检查的鼠标位置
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

    if (input.restartPressed || choseRetry)
        RetryCurrentLevel();
    else if (choseTitle)
    {
        ReturnToTitle(); // 与暂停/结尾共用清理，不重载素材
        // 继续走到EndDrawing，让raylib刷新输入，避免同一次点击再次触发标题按钮
    }
}

// 当前关卡的更新入口，先处理失败菜单，再安排战斗和外观。
void Game::UpdatePlaying(float deltaTime)
{
    PlayerInput input = ReadPlayerInput(); // 一帧只读取一次战斗输入。
    if (player.IsDead())
        UpdateDefeatMenu(input);
    if (screen != Screen::Playing)
        return; // 只结束本次更新，Run仍会正常绘制并EndDrawing。
    parryEffects.Update(deltaTime);
    if (!player.IsDead())
        UpdateBattle(deltaTime, input);
    if (player.IsDead())
        combat.Cancel(); // 敌人结算可能在这一帧刚刚造成死亡。
    UpdatePresentation(deltaTime, input);
}

// 顺序保留：旧计时、敌人、玩家、跌落/切图、玩家攻击、敌人攻击、声音事件。
void Game::UpdateBattle(float deltaTime, const PlayerInput& input)
{
    PlayerInput gameplayInput = input;
    if (carry.HandleInput(input, player, enemies.data(), world.GetEnemyCount(), world, combat))
        gameplayInput.interactPressed = false; // 同一次E不能既举/扔怪，又触发地图出口
    combat.UpdateTimers(deltaTime); // 推进攻击时间
    for (int i = 0; i < world.GetEnemyCount(); ++i)
    {
        bool enemyFootstep = enemies[i].Update(deltaTime, world, player.GetBounds());
        if (enemyFootstep && IsSoundValid(enemyFootstepSound))
            PlaySound(enemyFootstepSound); // 教学怪不移动，所以不产生脚步
    }
    if (world.HasBoss())
        boss.Update(deltaTime, world, player.GetBounds()); // 与敌人同样受失败/暂停菜单控制
    player.Update(deltaTime, gameplayInput, world, combat); // 搬运状态先确定，再限制本帧动作
    carry.Follow(player);
    if (player.ConsumeJumpStarted())
        gameAudio.PlayJump(); // 更新确认成功后才响，空按不响
    if (player.ConsumeLanded())
        gameAudio.PlayLand(); // 使用物理落地事件，不用动画帧猜测
    if (player.ConsumeDashStarted())
        gameAudio.PlaySlide(); // 先处理发动条件，再播放；冷却/死亡时不误响
    UpdateLevelTravel(gameplayInput);

    // 先结算玩家对所有敌人的攻击，再结算敌人出刀；死亡目标不再反击。
    for (int i = 0; i < world.GetEnemyCount(); ++i)
        if (combat.ResolvePlayerAttack(player, enemies[i]))
            gameAudio.PlayEnemyHit();
    for (int i = 0; i < world.GetEnemyCount(); ++i)
        if (combat.ResolvePlayerKick(player, enemies[i]))
            gameAudio.PlayEnemyHit();
    if (world.HasBoss())
        combat.ResolvePlayerKick(player, boss); // 先查真实踢中，再决定能否打断
    if (world.HasBoss() && combat.ResolvePlayerAttack(player, boss))
        gameAudio.PlayBossHit();
    for (int i = 0; i < world.GetEnemyCount(); ++i)
    {
        if (enemies[i].ConsumeSwingStarted())
            gameAudio.PlayEnemySwing(); // 普攻结算后检查，死亡怪不再空挥
        if (combat.ResolveEnemyAttack(player, enemies[i]))
            gameAudio.PlayEnemyAttackHit();
        // 弹反/冲刺无敌/受伤冷却挡住伤害时，Resolve返回false，不播命中声。
    }

    if (world.HasBoss() && combat.ResolveBossAttack(player, boss))
        gameAudio.PlayPlayerHurt();
    if (world.HasBoss() && combat.ResolveBossSpell(player, boss))
        gameAudio.PlayPlayerHurt();
    if (world.HasBoss())
    {
        BossAudioEvents events = boss.ConsumeAudioEvents(); // 战斗结算后取走，致命伤可取消旧事件
        if (events.death)
            gameAudio.PlayBossDeath();
        else
        {
            if (events.step)
                gameAudio.PlayBossStep();
            if (events.swing)
                gameAudio.PlayBossSwing();
            if (events.spell)
                gameAudio.PlayBossSpell();
            if (events.hurt)
                gameAudio.PlayBossHurt();
        }
    }
    carry.Follow(player); // 敌人伤害若导致玩家死亡，当帧解除搬运
    if (combat.ConsumeSwingStarted())
        gameAudio.PlaySwing(); // 挥出时才响，预约按键不直接播放
}

// 玩家物理完成后检查安全点和出口；在攻击结算前清理跨地图动作。
void Game::UpdateLevelTravel(const PlayerInput& input)
{
    if (world.HasFallRespawn())
    {
        world.UpdateFallCheckpoint(player.GetBounds(), player.IsGrounded());
        if (player.GetBounds().y > world.GetHeight() + 120.0f)
        {
            carry.Clear(player);
            player.RespawnAt(world.GetFallRespawnPoint()); // 回当前关卡安全点，保留血量，也不复活已击败的小怪
            combat.Cancel();
        }
    }
    if (world.HasExit() && input.interactPressed && CheckCollisionRecs(player.GetBounds(), world.GetExitBounds()))
    {
        EnterLevel(world.GetNextLevel()); // 读取旧关卡目标后再切换。
    }
}

// 使用结算后的真实位置更新镜头/动画，随后消费弹反火花和脚步事件。
void Game::UpdatePresentation(float deltaTime, const PlayerInput& input)
{
    world.UpdateDecorations(deltaTime); // 风吹树冠继续摆动，不参与敌人/玩家的碰撞
    camera.Update(player.GetBounds(), world.GetWidth(), world.IsBossArena()); // 使用玩家处理后的最新位置
    PlayerVisualState visualState = player.GetVisualState(); // 先取得移动、跳跃等已有外观信息
    visualState.attacking = combat.IsAttacking(); // 把当前是否攻击填进外观信息
    visualState.attackTimeLeft = combat.GetTimeLeft(); // 把攻击剩余时间也填进去
    visualState.comboStep = combat.GetComboStep(); // 取得当前攻击段数，填入外观快照
    bool footstep = playerVisual.Update(deltaTime, visualState); // 动画推进后报告这一帧有没有踩地
    // 先选好本帧的盾牌姿势，再把已结算的接触事件贴到这一帧的盾沿。
    ParryImpact impact;
    while (combat.ConsumeParryImpact(impact))
    {
        Vector2 origin = playerVisual.GetParrySparkOrigin(player.GetBounds(), impact.position, impact.direction);
        parryEffects.Spawn(origin, impact.direction);
        gameAudio.PlayParrySuccess(); // 同一条成功接触事件同时出火花与金属声
    }
    if (footstep && IsSoundValid(footstepSound))
    {
        SetSoundVolume(footstepSound, visualState.running ? runVolume : walkVolume);
        PlaySound(footstepSound); // 走跑都用这段素材，音高与原音效相同
    }
    if (input.debugPressed)
        showCollision = !showCollision;
}

// 所有场景都补音乐流，暂停规则与胜利声结束条件保持原样。
void Game::UpdateAudio(float deltaTime, bool pausedThisFrame)
{
    AudioScene audioScene = AudioScene::Title;
    Screen musicScreen = screen;
    if (musicScreen == Screen::Intro)
        audioScene = AudioScene::Level; // 开场沿用第一图音乐，接图不断曲
    if (musicScreen == Screen::Playing)
    {
        if (world.IsBossArena())
        {
            if (player.IsDead())
                audioScene = AudioScene::BossDefeat;
            else if (boss.IsDead())
                audioScene = AudioScene::BossVictory; // 伤害结算之后读取，击败当帧开始淡出
            else
                audioScene = AudioScene::Boss;
        }
        else
            audioScene = player.IsDead() ? AudioScene::Defeat : AudioScene::Level;
    }
    if (screen == Screen::Ending)
        audioScene = ending.IsRolling() ? AudioScene::Title : AudioScene::BossVictory;
    if (!pauseMenu.IsOpen())
    {
        bool bossBattleRunning = screen == Screen::Playing && world.HasBoss() && !player.IsDead();
        if (!bossBattleRunning && screen != Screen::Intro)
            gameAudio.StopBossSounds();
        bool charging = screen == Screen::Intro ? intro.IsCharging()
                                                : bossBattleRunning && boss.GetState() == BossState::CastWindup;
        gameAudio.SetBossCharging(charging);
    }
    gameAudio.Update(audioScene, pausedThisFrame ? 0.0f : deltaTime); // 画面每帧刷新，暂停时音频内部也不走时
    if (screen == Screen::Playing && !pausedThisFrame && world.HasBoss() && boss.IsDead() &&
        gameAudio.IsBossVictoryFinished())
    {
        ending.Reset();
        combat.Cancel();
        gameAudio.StopAllEffects();
        screen = Screen::Ending; // 必须等实际胜利音效播完，再开始黑屏淡出
    }
}

// 世界、HUD、淡黑和暂停菜单按原覆盖顺序绘制。
void Game::Draw()
{
    BeginDrawing();
    if (screen == Screen::Intro)
        intro.Draw(world, title.GetFont(), title.GetKeyPrompts());
    else if (screen == Screen::Ending && ending.IsRolling())
        ending.Draw(title.GetFont());
    else if (screen == Screen::Title)
    {
        title.Draw();
    }
    else
        DrawWorld();
    if (screen == Screen::Ending && !ending.IsRolling())
        ending.Draw(title.GetFont());
    pauseMenu.Draw(title); // 最后覆盖暂停菜单；全程仍执行EndDrawing刷新输入
    EndDrawing();
}

// 世界对象放在相机内；HUD和失败菜单放在EndMode2D之后。
void Game::DrawWorld()
{
    ClearBackground(SKYBLUE);
    world.DrawBackground(); // 固定远景在镜头外
    BeginMode2D(camera.GetCamera());
    world.DrawDecorations(); // 在平台和角色后方，树根贴草地，人物始终清楚
    world.DrawPlatforms();
    world.DrawTutorialGuides(title.GetFont(), title.GetKeyPrompts()); // 与平台同一世界坐标，镜头移动时自然移出画面
    world.DrawExit(title.GetFont(), title.GetKeyPrompts()); // 第一/二图的世界坐标出口，第三BOSS房不画
    if (world.HasBoss())
        boss.DrawSpell(player.GetBounds()); // 法术放在人物后方，底部贴脚底但不遮住角色
    for (int i = 0; i < world.GetEnemyCount(); ++i)
        if (!enemies[i].IsCarried())
            enemies[i].Draw();
    if (world.HasBoss())
        boss.Draw(); // BOSS画在玩家之前，命中反馈仍由真实状态决定
    playerVisual.Draw(player.GetBounds());
    carry.Draw(); // 头顶小怪在双手前方，横躺且保持原比例
    parryEffects.Draw(); // 和角色同一世界相机，画在角色前方以看清接触瞬间
    if (showCollision)
    {
        combat.DrawAttackBox(player); // 普攻框也只在主动调试时显示
        DrawRectangleLinesEx(player.GetBounds(), 1.0f, LIME);
        if (player.IsKickActive())
            DrawRectangleLinesEx(player.GetKickBox(), 1.0f, RED); // F1看踢击真实生效框
        if (world.HasBoss() && boss.IsReady() && !boss.IsDead())
        {
            const Rectangle& bounds = boss.GetBounds();
            DrawRectangleLinesEx(bounds, 1.0f, LIME);
            if (boss.IsMeleeActive())
                DrawRectangleLinesEx(boss.GetAttackBox(), 2.0f, RED);
            if (boss.GetState() == BossState::Spell)
                DrawRectangleLinesEx(boss.GetSpellAttackBox(player.GetBounds()), 2.0f,
                                     boss.IsSpellActive() ? RED : ORANGE); // F1：红色生效，橙色只显示范围/尚不伤人
            DrawTextEx(title.GetFont(),
                       TextFormat(GameText::BossHealthDebug, boss.GetHealth(), GameConfig::BossMaxHealth),
                       {bounds.x - 30, bounds.y - 32}, 24, 0, YELLOW); // F1调试数值；正式血条由Hud绘制
        }
    }
    EndMode2D();
    hud.Draw(player, boss, playerVisual, world, showCollision, title.GetFont()); // 界面固定在窗口上
    if (player.IsDead()) // 玩家死亡后，才显示失败菜单
    {
        title.DrawDefeatMenu(defeatSelectedOption); // 把当前选中项传给绘制函数
    }
}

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
#include "GameTime.h" // 现实时间与战斗时间的换算
#include <filesystem>

// Day08：main只安排顺序。找具体规则时，进入对应模块的.cpp，不需要翻一个长函数。
int main()
{
    InitWindow(GameConfig::ScreenWidth, GameConfig::ScreenHeight, "My First Game");
    SetTargetFPS(60); // 保持正常刷新，慢动作不修改FPS
    InitAudioDevice(); // 声音设备只初始化一次，不放进每帧循环
    namespace fs = std::filesystem;
    fs::path resourceDir = "resources";
    if (!fs::exists(resourceDir / "hero" / "hero_idle_8.png"))
        resourceDir = fs::path(GetApplicationDirectory()) / "resources";
    World world;
    Player player;
    Enemy enemy;
    Combat combat;
    PlayerVisual playerVisual;
    CameraController camera;
    enemy.Load(resourceDir.string().c_str()); // 哥布林纹理在窗口创建后加载
    world.Load(resourceDir.string().c_str()); // 窗口创建后才加载纹理
    playerVisual.Load(resourceDir.string().c_str());
    Sound parrySound = {};
    if (IsAudioDeviceReady())
    {
        parrySound = LoadSound((resourceDir / "audio" / "parry.ogg").string().c_str());
        if (IsSoundValid(parrySound)) SetSoundVolume(parrySound, 0.8f); // 原音效不变，仅设置播放音量
    }
    bool showCollision = false;

    while (!WindowShouldClose())
    {
        float realDeltaTime = GetFrameTime(); // 本帧真实经过的秒数，不随慢动作改变
        float impactTimeLeft = player.IsDead() ? 0.0f : enemy.GetStaggerImpactTimeLeft();
        float deltaTime = GameTime::GetDeltaTime(realDeltaTime, impactTimeLeft); // 移动、战斗计时、普通动画共用缩放时间
        PlayerInput input = ReadPlayerInput(); // 先读这一帧的输入
        combat.UpdateTimers(deltaTime); // 更新已有攻击倒计时，再允许启动下一次攻击
        enemy.Update(deltaTime, world, player.GetBounds(), realDeltaTime); // 物理用战斗时间，2秒眩晕用现实时间
        player.Update(deltaTime, input, world, combat, enemy); // 输入和角色物理；身体接触敌人不再扣血
        combat.ResolvePlayerAttack(player, enemy);
        combat.ResolveEnemyAttack(player, enemy); // 玩家攻击结算后，再检查敌人攻击
        if (enemy.ConsumeStaggerStarted() && IsSoundValid(parrySound))
        {
            PlaySound(parrySound); // 只在破防开始时播放一次，不随慢动作变调
        }
        // 玩家移动和状态处理完成后，再结算攻击命中
        camera.Update(player.GetBounds(), world.GetWidth()); // 使用玩家处理后的最新位置
        PlayerVisualState visualState = player.GetVisualState(input.running); // 先取得移动、跳跃等已有外观信息
        visualState.attacking = combat.IsAttacking(); // 把当前是否攻击填进外观信息
        visualState.attackTimeLeft = combat.GetTimeLeft(); // 把攻击剩余时间也填进去
        visualState.comboStep = combat.GetComboStep(); // 取得当前攻击段数，填入外观快照
        playerVisual.Update(deltaTime, visualState); // 将补充完整的信息交给动画模块

        BeginDrawing();
        ClearBackground(SKYBLUE);
        world.DrawBackground(); // 固定远景在镜头外
        BeginMode2D(camera.GetCamera());
        world.DrawPlatforms();
        enemy.Draw();
        combat.DrawAttackBox(player);
        playerVisual.Draw(player.GetBounds());
        if (input.debugPressed) showCollision = !showCollision;
        if (showCollision) DrawRectangleLinesEx(player.GetBounds(), 1.0f, LIME);
        EndMode2D();
        DrawHud(player, enemy, combat, playerVisual, showCollision); // 界面固定在窗口上
        EndDrawing();
    }

    enemy.Unload(); // 释放哥布林纹理，再关闭窗口
    playerVisual.Unload(); // 在CloseWindow之前释放GPU资源
    world.Unload();
    if (IsSoundValid(parrySound)) UnloadSound(parrySound); // 先释放声音，再关闭音频设备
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

// 重做Day13当前流程（此前Day12“尚无韧性/慢动作”为历史状态）：
// GetFrameTime只取一次真实秒数；GameTime换算战斗秒数；Enemy同时接收两种时间。
// 破防前0.4秒以0.7倍推进运动/战斗，正常绘制仍60帧；两秒眩晕按真实时间结束。
// 声音设备/音效在循环外创建；破防事件在Combat结算后消费并PlaySound一次，退出时释放。
// 本轮由助手代做，不等于用户已经独立掌握音频生命周期、事件消费或两种时间的实现。

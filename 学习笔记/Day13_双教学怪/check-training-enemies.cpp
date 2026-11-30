#include "raylib.h"
#include "C:/Users/yang9/source/repos/myfirstgamerebuild/packages/raylib.6.2.0/build/native/include/rlgl.h"
#include "C:/Users/yang9/source/repos/myfirstgamerebuild/myfirstgamerebuild/Enemy.h"
#include "C:/Users/yang9/source/repos/myfirstgamerebuild/myfirstgamerebuild/World.h"
#include "C:/Users/yang9/source/repos/myfirstgamerebuild/myfirstgamerebuild/Player.h"
#include "C:/Users/yang9/source/repos/myfirstgamerebuild/myfirstgamerebuild/Combat.h"
#include "C:/Users/yang9/source/repos/myfirstgamerebuild/myfirstgamerebuild/TitleScreen.h"
#include "C:/Users/yang9/source/repos/myfirstgamerebuild/myfirstgamerebuild/GameText.h"
#include "C:/Users/yang9/source/repos/myfirstgamerebuild/myfirstgamerebuild/CameraController.h"
#include <array>
#include <cassert>
#include <cmath>
#include <cstdio>
#include <cstdarg>
static int warnings = 0;
static void Log(int level,const char* format,va_list args)
{
    if(level>=LOG_WARNING){vprintf(format,args);puts("");++warnings;}
}
int main()
{
    SetTraceLogCallback(Log);
    SetConfigFlags(FLAG_WINDOW_HIDDEN);
    InitWindow(1000,600,"Tutorial goblin checks");
    constexpr float dt=1.0f/120;
    const char* resources="C:/Users/yang9/source/repos/myfirstgamerebuild/myfirstgamerebuild/resources";
    World world; world.Load(resources); world.SetLevel(LevelId::Tutorial);
    assert(world.GetEnemyCount()==2 && world.HasEnemies());
    assert(world.GetWidth()==4000);
    assert(world.GetEnemySpawn(1).x-world.GetEnemySpawn(0).x==600);
    std::array<Enemy,2> enemies;
    for(int i=0;i<2;++i){enemies[i].Load(resources);enemies[i].Reset(world.GetEnemySpawn(i),true);}
    for(int i=0;i<1800;++i)
        for(int k=0;k<2;++k)
        {
            bool footstep=enemies[k].Update(dt,world,{100,510,40,40});
            assert(!footstep && !enemies[k].IsAttackActive());
            assert(enemies[k].GetBounds().x==world.GetEnemySpawn(k).x);
        }
    // 同高进入近距离才持续出刀；走到远处或高处时，下一刀不再开启。
    for(float rate : {30.0f,60.0f,120.0f})
    {
        Enemy& enemy=enemies[0]; enemy.Reset(world.GetEnemySpawn(),true);
        int starts=0; bool wasActive=false;
        for(int i=0;i<int(6*rate);++i)
        {
            enemy.Update(1/rate,world,{2860,510,40,40});
            bool active=enemy.IsAttackActive();
            if(active&&!wasActive)++starts;
            wasActive=active;
            assert(enemy.GetBounds().x==2920);
            if(active)assert(enemy.GetAttackBox().x==2860); // 朝玩家左侧攻击
        }
        assert(starts>=4);
        for(int i=0;i<int(3*rate);++i)enemy.Update(1/rate,world,{2860,400,40,40});
        assert(!enemy.IsAttackActive());
        for(int i=0;i<int(3*rate);++i)enemy.Update(1/rate,world,{2700,510,40,40});
        assert(!enemy.IsAttackActive() && enemy.GetBounds().x==2920);
        enemy.Reset(world.GetEnemySpawn(),true);
        for(int i=0;i<int(1.2f*rate);++i)enemy.Update(1/rate,world,{2980,510,40,40});
        assert(enemy.GetAttackBox().x==2960); // 右侧进入也能迎敌，方向在攻击中锁住
    }
    // 一剑能伤两只，但每只各一次；下一段可各伤一次，死亡/取消后无伤害。
    Player player;Combat combat;
    player.Reset({100,510});
    enemies[0].Reset({150,510},true);enemies[1].Reset({180,510},true);
    combat.TryStart(true,true,0,1);combat.UpdateTimers(.20f);assert(combat.IsAttackActive());
    for(Enemy& enemy:enemies)
    {
        assert(combat.ResolvePlayerAttack(player,enemy));
        assert(!combat.ResolvePlayerAttack(player,enemy));
        assert(enemy.GetHealth()==80);
    }
    combat.TryStart(true,true,0,1);combat.UpdateTimers(.25f);combat.UpdateTimers(.12f);
    assert(combat.GetComboStep()==2 && combat.IsAttackActive());
    for(Enemy& enemy:enemies){assert(combat.ResolvePlayerAttack(player,enemy));assert(enemy.GetHealth()==60);}
    combat.Cancel();for(Enemy& enemy:enemies)assert(!combat.ResolvePlayerAttack(player,enemy));

    // 教学パリィ：蓝光出现时按K，实际刀框接触才成功；不扣血，怪原地眩晕后恢复攻击。
    Enemy& parryEnemy=enemies[1];parryEnemy.Reset(world.GetEnemySpawn(1),true);
    player.Reset({3460,510});
    bool pressed=false,parried=false;
    for(int i=0;i<240;++i)
    {
        parryEnemy.Update(dt,world,player.GetBounds());
        PlayerInput input;
        if(!pressed&&parryEnemy.IsParryWindow()){input.parryPressed=true;pressed=true;}
        player.Update(dt,input,world,combat,parryEnemy);
        combat.ResolveEnemyAttack(player,parryEnemy);
        if(parryEnemy.ConsumeStaggerStarted()){parried=true;break;}
    }
    assert(pressed&&parried&&player.GetHealth()==100&&!parryEnemy.IsAttackActive());
    for(int i=0;i<120;++i){parryEnemy.Update(dt,world,player.GetBounds());assert(!parryEnemy.IsAttackActive());}
    bool attackedAgain=false;
    for(int i=0;i<400;++i){parryEnemy.Update(dt,world,player.GetBounds());attackedAgain|=parryEnemy.IsAttackActive();}
    assert(attackedAgain&&parryEnemy.GetBounds().x==3520);
    parryEnemy.TakeDamage(100);for(int i=0;i<300;++i){parryEnemy.Update(dt,world,player.GetBounds());assert(!parryEnemy.IsAttackActive());}
    parryEnemy.Reset(world.GetEnemySpawn(1),true);assert(parryEnemy.GetHealth()==100);

    TitleScreen title;title.Load(resources);const Font& font=title.GetFont();
    for(const char* text:GameText::WorldGuideLines)
    {
        int count=0;int* codes=LoadCodepoints(text,&count);
        for(int i=0;i<count;++i)assert(font.glyphs[GetGlyphIndex(font,codes[i])].value==codes[i]);
        UnloadCodepoints(codes);
        assert(MeasureTextEx(font,text,24,0).x<600);
    }
    PlayerVisual visual;visual.Load(resources);PlayerVisualState state;state.grounded=true;visual.Update(.1f,state);
    CameraController camera;
    auto render=[&](Rectangle body,const char* name)
    {
        camera.Update(body,world.GetWidth());
        BeginDrawing();ClearBackground(SKYBLUE);world.DrawBackground();BeginMode2D(camera.GetCamera());
        world.DrawDecorations();world.DrawPlatforms();world.DrawTutorialGuides(font);world.DrawExit(font);
        for(int i=0;i<world.GetEnemyCount();++i)enemies[i].Draw();visual.Draw(body);EndMode2D();
        rlDrawRenderBatchActive();TakeScreenshot(TextFormat("C:/Users/yang9/source/repos/MyFirstGame/outputs/training-enemies/%s.png",name));EndDrawing();
    };
    for(int k=0;k<2;++k){enemies[k].Reset(world.GetEnemySpawn(k),true);enemies[k].Update(dt,world,{100,510,40,40});}
    render({2820,510,40,40},"01-attack");render({3420,510,40,40},"02-parry");
    for(int i=0;i<100;++i)enemies[1].Update(dt,world,{3460,510,40,40});
    render({3460,510,40,40},"03-blue-warning");render({3860,510,40,40},"04-exit");
    world.SetLevel(LevelId::Main);assert(world.GetEnemyCount()==1);
    enemies[0].Reset(world.GetEnemySpawn());
    float start=enemies[0].GetBounds().x;
    for(int i=0;i<60;++i)enemies[0].Update(dt,world,{2600,510,40,40});
    assert(enemies[0].GetBounds().x>start+20); // 普通图仍正常巡逻，不继承教学静止设置
    render({480,280,40,40},"05-main");
    for(Enemy& enemy:enemies)enemy.Unload();visual.Unload();title.Unload();world.Unload();CloseWindow();
    assert(warnings==0);
    puts("PASS: tutorial 2/main 1; stationary/repeat/range/height/facing 30-120Hz; multi-target sword; parry/stagger/death; font/resources/render.");
}

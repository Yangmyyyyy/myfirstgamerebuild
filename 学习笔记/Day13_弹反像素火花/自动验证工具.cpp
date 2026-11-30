#include "raylib.h"
#include "C:/Users/yang9/source/repos/myfirstgamerebuild/packages/raylib.6.2.0/build/native/include/rlgl.h"
#include "C:/Users/yang9/source/repos/myfirstgamerebuild/myfirstgamerebuild/World.h"
#include "C:/Users/yang9/source/repos/myfirstgamerebuild/myfirstgamerebuild/Player.h"
#include "C:/Users/yang9/source/repos/myfirstgamerebuild/myfirstgamerebuild/Enemy.h"
#include "C:/Users/yang9/source/repos/myfirstgamerebuild/myfirstgamerebuild/Combat.h"
#include "C:/Users/yang9/source/repos/myfirstgamerebuild/myfirstgamerebuild/ParryEffects.h"
#include "C:/Users/yang9/source/repos/myfirstgamerebuild/myfirstgamerebuild/TitleScreen.h"
#include "C:/Users/yang9/source/repos/myfirstgamerebuild/myfirstgamerebuild/CameraController.h"
#include <cassert>
#include <cstdio>
#include <cstdarg>
#include <vector>
static int warnings=0;
static void Log(int level,const char* format,va_list args){if(level>=LOG_WARNING){vprintf(format,args);puts("");++warnings;}}
int main()
{
    SetTraceLogCallback(Log);SetConfigFlags(FLAG_WINDOW_HIDDEN);InitWindow(1000,600,"Parry spark checks");
    const char* resources="C:/Users/yang9/source/repos/myfirstgamerebuild/myfirstgamerebuild/resources";
    World world;world.Load(resources);world.SetLevel(LevelId::Tutorial);
    Player player;Enemy enemy;Combat combat;ParryEffects effects;ParryImpact impact;
    constexpr float dt=1.0f/120;
    player.Reset({3460,510});enemy.Load(resources);enemy.Reset({3520,510},true);
    PlayerInput k;k.parryPressed=true;
    player.Update(dt,k,world,combat,enemy);
    assert(!combat.ConsumeParryImpact(impact)); // 只有按键，没有接触不能产生火花
    for(int i=0;i<150;++i)player.Update(dt,{},world,combat,enemy);
    assert(!player.IsParrying());
    for(int i=0;i<160;++i)
    {
        enemy.Update(dt,world,player.GetBounds());
        combat.ResolveEnemyAttack(player,enemy);
    }
    assert(player.GetHealth()==90&&!combat.ConsumeParryImpact(impact)); // 太早按K失效，受伤不放弹反火花

    // 两只怪分别从左右命中同一个弹反窗口，每次成功各产生一条事件。
    Enemy left,right;left.Reset({3400,510},true);right.Reset({3520,510},true);
    combat.Cancel();player.Reset({3460,510});bool pressed=false;
    std::vector<ParryImpact> impacts;
    for(int i=0;i<200;++i)
    {
        left.Update(dt,world,player.GetBounds());right.Update(dt,world,player.GetBounds());
        PlayerInput input;
        if(!pressed&&left.IsParryWindow()){input.parryPressed=true;pressed=true;}
        player.Update(dt,input,world,combat,left);
        combat.ResolveEnemyAttack(player,left);combat.ResolveEnemyAttack(player,right);
        while(combat.ConsumeParryImpact(impact))impacts.push_back(impact);
        if(impacts.size()==2)break;
    }
    assert(impacts.size()==2&&player.GetHealth()==100);
    assert(impacts[0].direction==-impacts[1].direction);
    for(auto event:impacts)
    {
        assert(event.position.y==518);
        assert(event.position.x==(event.direction>0?3500:3460));
        effects.Spawn(event.position,event.direction);
    }
    combat.ResolveEnemyAttack(player,left);combat.ResolveEnemyAttack(player,right);
    assert(!combat.ConsumeParryImpact(impact)); // 同一刀已经结算，不重复发事件

    auto pixelCount=[&]()
    {
        BeginDrawing();ClearBackground(BLACK);effects.Draw();rlDrawRenderBatchActive();
        Image image=LoadImageFromScreen();Color* pixels=LoadImageColors(image);int count=0;
        for(int i=0;i<image.width*image.height;++i)if(pixels[i].r||pixels[i].g||pixels[i].b)++count;
        UnloadImageColors(pixels);UnloadImage(image);EndDrawing();return count;
    };
    effects.Clear();assert(pixelCount()==0);
    effects.Spawn({500,300},1);assert(pixelCount()>0);
    effects.Update(.06f);assert(pixelCount()>0);
    effects.Update(.20f);assert(pixelCount()==0); // 正常时间散尽，不持续闪烁
    effects.Spawn({500,300},-1);effects.Clear();assert(pixelCount()==0);

    TitleScreen title;title.Load(resources);PlayerVisual visual;visual.Load(resources);CameraController camera;
    // 使用真实攻击和K输入，记录蓝光→持盾→接触火花→眩晕的正常速度过程。
    enemy.Reset({3520,510},true);player.Reset({3460,510});combat.Cancel();effects.Clear();pressed=false;
    int successFrame=-1,events=0;
    for(int i=0;i<240;++i)
    {
        effects.Update(dt);enemy.Update(dt,world,player.GetBounds());
        PlayerInput input;
        if(!pressed&&enemy.IsParryWindow()){input.parryPressed=true;pressed=true;}
        player.Update(dt,input,world,combat,enemy);combat.ResolveEnemyAttack(player,enemy);
        while(combat.ConsumeParryImpact(impact)){effects.Spawn(impact.position,impact.direction);successFrame=i;++events;}
        PlayerVisualState state=player.GetVisualState(false);visual.Update(dt,state);
        if(i%6==0)
        {
            camera.Update(player.GetBounds(),world.GetWidth());
            BeginDrawing();ClearBackground(SKYBLUE);world.DrawBackground();BeginMode2D(camera.GetCamera());
            world.DrawDecorations();world.DrawPlatforms();world.DrawTutorialGuides(title.GetFont());world.DrawExit(title.GetFont());
            enemy.Draw();visual.Draw(player.GetBounds());effects.Draw();EndMode2D();rlDrawRenderBatchActive();
            TakeScreenshot(TextFormat("C:/Users/yang9/source/repos/MyFirstGame/outputs/parry-sparks/frame-%03d.png",i/6));EndDrawing();
        }
    }
    assert(events==1&&successFrame>100&&successFrame<150&&player.GetHealth()==100);
    printf("Actual successful contact: simulation frame %d, preview frame %d; HP100; one impact event.\n",successFrame,successFrame/6);
    effects.Clear();combat.Cancel();assert(!combat.ConsumeParryImpact(impact));
    visual.Unload();title.Unload();enemy.Unload();world.Unload();CloseWindow();assert(warnings==0);
    puts("PASS: no key-only/failed parry sparks; real contact; left/right/two same-frame; one per attack; draw/expire/clear; scene rendered.");
}

#include "raylib.h"
#include "C:/Users/yang9/source/repos/myfirstgamerebuild/packages/raylib.6.2.0/build/native/include/rlgl.h"
#include "C:/Users/yang9/source/repos/myfirstgamerebuild/myfirstgamerebuild/Player.h"
#include "C:/Users/yang9/source/repos/myfirstgamerebuild/myfirstgamerebuild/Enemy.h"
#include "C:/Users/yang9/source/repos/myfirstgamerebuild/myfirstgamerebuild/World.h"
#include "C:/Users/yang9/source/repos/myfirstgamerebuild/myfirstgamerebuild/Combat.h"
#include "C:/Users/yang9/source/repos/myfirstgamerebuild/myfirstgamerebuild/Hud.h"
#include "C:/Users/yang9/source/repos/myfirstgamerebuild/myfirstgamerebuild/TitleScreen.h"
#include "C:/Users/yang9/source/repos/myfirstgamerebuild/myfirstgamerebuild/GameText.h"
#include <cassert>
#include <cstdio>
#include <cstdarg>
#include <cmath>
#include <cstring>

static int frameNumber=0,setLevels=0,playerResets=0,enemyResets=0,warnings=0;
static LevelId level=LevelId::Main;
static const char* resources="C:/Users/yang9/source/repos/myfirstgamerebuild/myfirstgamerebuild/resources";
static void CaptureLog(int severity,const char* format,va_list args)
{
    if(severity>=LOG_WARNING){char line[2048];vsnprintf(line,sizeof(line),format,args);puts(line);++warnings;}
}

struct TestWorld : World
{
    void SetLevel(LevelId next)
    {
        World::SetLevel(next);level=next;++setLevels;
        if(setLevels==1||setLevels==3) assert(next==LevelId::Tutorial);
        if(setLevels==2) assert(next==LevelId::Main && frameNumber==6);
    }
};
struct TestPlayer : Player
{
    void Reset(Vector2 spawn)
    {
        assert(spawn.x==(level==LevelId::Tutorial?100:480));
        assert(spawn.y==(level==LevelId::Tutorial?510:280));
        Player::Reset(spawn);++playerResets;
        assert(GetHealth()==100 && GetDashTimeLeft()==0 && !IsParrying());
    }
    void Update(float dt,const PlayerInput& input,const World& world,Combat& combat,const Enemy& enemy)
    {
        Player::Update(dt,input,world,combat,enemy);
        if(frameNumber==2||frameNumber==7||frameNumber==9) TakeDamage(1000); // 仅测试：进入各关卡后检查重试/回标题
        if(frameNumber==5) Player::Reset({2360,510}); // 仅测试：走到最右边界，E应仍可触发出口
    }
};
struct TestEnemy : Enemy
{
    void Reset(Vector2 spawn)
    {
        assert(spawn.x==(level==LevelId::Tutorial?1760:250));
        assert(spawn.y==(level==LevelId::Tutorial?510:350));
        Enemy::Reset(spawn);++enemyResets;
        assert(GetHealth()==100 && !IsAttackActive());
    }
};
static TitleInput ScriptTitleInput()
{
    TitleInput input=ReadTitleInput();
    if(frameNumber==1||frameNumber==12) input.confirm=true;
    return input;
}
static PlayerInput ScriptPlayerInput()
{
    PlayerInput input;
    input.restartPressed=frameNumber==3||frameNumber==8;
    input.interactPressed=frameNumber==4||frameNumber==6; // 第4帧不在出口，不能切图
    return input;
}
static void Event(unsigned type,int a,int b=0)
{
    AutomationEvent event={};event.type=type;event.params[0]=a;event.params[1]=b;PlayAutomationEvent(event);
}
static bool TestWindowShouldClose()
{
    ++frameNumber;
    if(frameNumber==10){Event(7,500,410);Event(6,MOUSE_BUTTON_LEFT);}
    if(frameNumber==11) Event(6,MOUSE_BUTTON_LEFT); // 返回标题后的同一次点击仍不能退出
    if(frameNumber==12) Event(5,MOUSE_BUTTON_LEFT);
    return frameNumber>15;
}
static void TestInitWindow(int width,int height,const char* title)
{
    SetConfigFlags(FLAG_WINDOW_HIDDEN);InitWindow(width,height,title);
}
static void TestEndDrawing()
{
    const char* path=nullptr;
    if(frameNumber==1)path="tutorial-start.png";
    if(frameNumber==2)path="tutorial-defeat.png";
    if(frameNumber==5)path="tutorial-exit.png";
    if(frameNumber==6)path="original-main-level.png";
    if(frameNumber==13)path="tutorial-after-title-return.png";
    if(path)
    {
        rlDrawRenderBatchActive(); // 在交换缓冲前读取本帧，避免截图读到上一张后缓冲
        TakeScreenshot(TextFormat("C:/Users/yang9/source/repos/MyFirstGame/outputs/tutorial-level/%s",path));
    }
    EndDrawing();
}

#define World TestWorld
#define Player TestPlayer
#define Enemy TestEnemy
#define main ActualGameMain
#define InitWindow TestInitWindow
#define WindowShouldClose TestWindowShouldClose
#define EndDrawing TestEndDrawing
#define ReadTitleInput ScriptTitleInput
#define ReadPlayerInput ScriptPlayerInput
#include "C:/Users/yang9/source/repos/myfirstgamerebuild/myfirstgamerebuild/main.cpp"
#undef World
#undef Player
#undef Enemy
#undef main
#undef InitWindow
#undef WindowShouldClose
#undef EndDrawing
#undef ReadTitleInput
#undef ReadPlayerInput

static void CheckTutorialPhysics()
{
    World world;world.SetLevel(LevelId::Tutorial);
    assert(world.IsTutorial() && world.GetWidth()==2400 && world.GetPlatforms().size()==4);
    assert(std::strcmp(world.GetTutorialHint(100),GameText::TutorialMove)==0);
    assert(std::strcmp(world.GetTutorialHint(500),GameText::TutorialJump)==0);
    assert(std::strcmp(world.GetTutorialHint(1100),GameText::TutorialDash)==0);
    assert(std::strcmp(world.GetTutorialHint(1800),GameText::TutorialCombat)==0);
    assert(std::strcmp(world.GetTutorialHint(2300),GameText::TutorialExit)==0);
    Player player;Enemy enemy;Combat combat;
    player.Reset(world.GetPlayerSpawn());enemy.Reset(world.GetEnemySpawn());
    bool jumped=false,dashed=false;
    constexpr float dt=1.0f/120;
    for(int i=0;i<1500;++i)
    {
        PlayerInput input;input.right=true;input.running=true;
        input.jumpPressed=i%120==0&&player.GetBounds().x>250&&player.GetBounds().x<1050;
        input.dashPressed=!dashed&&player.GetBounds().x>1080;
        combat.UpdateTimers(dt);player.Update(dt,input,world,combat,enemy);
        jumped|=player.GetBounds().y<470;
        dashed|=player.GetDashTimeLeft()>0;
        assert(player.GetBounds().x>=0 && player.GetBounds().x<=2360.001f);
    }
    assert(jumped&&dashed&&std::fabs(player.GetBounds().x-2360)<.01f);
    assert(CheckCollisionRecs(player.GetBounds(),world.GetExitBounds()));
    player.TakeDamage(1000);assert(player.IsDead());player.Reset(world.GetPlayerSpawn());
    assert(player.GetHealth()==100&&player.GetBounds().x==100&&world.IsTutorial());
    world.SetLevel(LevelId::Main);assert(!world.IsTutorial()&&world.GetWidth()==3000&&world.GetPlatforms().size()==3);
    const Rectangle expected[]={{0,550,3000,50},{200,430,160,20},{430,330,160,20}};
    for(int i=0;i<3;++i)assert(std::memcmp(&world.GetPlatforms()[i],&expected[i],sizeof(Rectangle))==0);
    player.Reset(world.GetPlayerSpawn());enemy.Reset(world.GetEnemySpawn());
    assert(player.GetBounds().x==480&&player.GetBounds().y==280&&enemy.GetBounds().x==250&&enemy.GetBounds().y==350);
    puts("PASS: tutorial vector/platforms, continuous safe floor, move/jump/dash/right boundary/exit overlap; retry and original map data/spawns preserved.");
}

int main()
{
    SetTraceLogCallback(CaptureLog);
    SetConfigFlags(FLAG_WINDOW_HIDDEN);InitWindow(1000,600,"Tutorial validation");
    CheckTutorialPhysics();
    TitleScreen title;title.Load(resources);
    for(const char* text:{GameText::TutorialName,GameText::TutorialMove,GameText::TutorialJump,GameText::TutorialDash,GameText::TutorialCombat,GameText::TutorialExit})
    {
        int count=0;int* codes=LoadCodepoints(text,&count);const Font& font=title.GetFont();
        for(int i=0;i<count;++i)assert(font.glyphs[GetGlyphIndex(font,codes[i])].value==codes[i]);
        assert(MeasureTextEx(font,text,24,0).x<=936);
        UnloadCodepoints(codes);
    }
    title.Unload();CloseWindow();
    assert(ActualGameMain()==0);
    assert(frameNumber==16 && setLevels==3 && playerResets==5 && enemyResets==5 && level==LevelId::Tutorial && warnings==0);
    puts("PASS: actual main title->tutorial, retry tutorial, E away has no effect, E at far edge->main, retry main, mouse return to title without click-through, new game starts tutorial. Japanese glyphs and hint widths checked; clean resources/shutdown.");
}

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
        if(frameNumber==13)
        {
            Player::Reset({1700,290});Player::Update(1.0f/120,{},world,combat,enemy);
        }
        if(frameNumber==14)
        {
            assert(world.GetFallRespawnPoint().x==1700);
            Player::Reset({2280,280});TakeDamage(30);
        }
        if(frameNumber==15)
        {
            assert(IsBeingKnockedBack()&&GetHealth()==70);
            Player::Reset({2000,740});TakeDamage(30);
        }
        if(frameNumber==16)
            assert(GetBounds().x==1700&&GetBounds().y<291&&GetHealth()==70&&!IsBeingKnockedBack());
        if(frameNumber==5) Player::Reset({3960,510}); // 仅测试：走到最右边界，E应仍可触发出口
    }
};
struct TestEnemy : Enemy
{
    void Reset(Vector2 spawn)
    {
        assert(spawn.x==(level==LevelId::Tutorial?3200:250));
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
    return frameNumber>17;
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
    if(frameNumber==13)path="tutorial-left-cliff.png";
    if(frameNumber==14)path="tutorial-hazard.png";
    if(frameNumber==15)path="tutorial-pit-respawn.png";
    if(path)
    {
        rlDrawRenderBatchActive(); // 在交换缓冲前读取本帧，避免截图读到上一张后缓冲
        TakeScreenshot(TextFormat("C:/Users/yang9/source/repos/MyFirstGame/outputs/tutorial-obstacles/%s",path));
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


static bool HazardStep(Player& p,const World& w,Combat& c)
{
    if(CheckCollisionRecs(p.GetBounds(),w.GetTutorialHazard())&&!p.IsDashInvincible()&&!p.IsBeingKnockedBack())
    {
        Rectangle h=w.GetTutorialHazard();
        p.ApplyTutorialKnockback(p.GetBounds().x+p.GetBounds().width/2<h.x+h.width/2?-1.0f:1.0f);
        c.Cancel();return true;
    }
    return false;
}
static bool CrossGap(int second,int dash,bool hazard,float dt)
{
    World w;w.SetLevel(LevelId::Tutorial);Player p;Enemy e;Combat c;
    p.Reset({1755,290});p.Update(dt,{},w,c,e);
    bool touched=false;
    for(int i=0;i<400;++i)
    {
        PlayerInput in;in.right=true;in.running=true;
        in.jumpPressed=i==0||i==second;in.dashPressed=i==dash;
        p.Update(dt,in,w,c,e);
        if(hazard) touched|=HazardStep(p,w,c);
        if(p.GetBounds().x>=2385&&p.IsGrounded())return !touched;
        if(p.GetBounds().y>720)return false;
    }
    return false;
}
static void CheckTutorialPhysics()
{
    constexpr float dt=1.0f/120;
    World w;w.SetLevel(LevelId::Tutorial);Player p;Enemy e;Combat c;
    assert(w.GetWidth()==4000&&w.GetPlatforms().size()==5&&!w.HasEnemies());
    // Actual Player.Update: first step succeeds with one jump; second fails with one, succeeds with two.
    for(int mode=0;mode<3;++mode)
    {
        p.Reset(mode==0?Vector2{1130,510}:Vector2{1430,440});
        p.Update(dt,{},w,c,e);bool landed=false;
        for(int i=0;i<180;++i)
        {
            PlayerInput in;in.right=true;
            in.jumpPressed=i==0||(mode==2&&i==50);
            p.Update(dt,in,w,c,e);
            if(p.IsGrounded()&&p.GetBounds().y==(mode==0?440:290))landed=true;
        }
        assert(landed==(mode!=1));
    }
    int bare=-1,unprotected=-1,comboSecond=-1,comboDash=-1;
    for(int second=20;second<=135;++second)
    {
        if(bare<0&&CrossGap(second,-1,false,dt))bare=second;
        if(CrossGap(second,-1,true,dt))unprotected=second;
        for(int dash=25;dash<=175&&comboSecond<0;dash+=3)
            if(CrossGap(second,dash,true,dt)){comboSecond=second;comboDash=dash;}
    }
    printf("ROUTE bareSecond=%d noDashWithHazard=%d dashSecond=%d dashFrame=%d (120Hz)\n",bare,unprotected,comboSecond,comboDash);
    assert(bare>=0&&comboSecond>=0&&unprotected<0);
    for(int fps:{30,60})
    {
        bool bareRoute=false,dashRoute=false;
        for(int second=1;second<fps*2;++second)
        {
            bareRoute|=CrossGap(second,-1,false,1.0f/fps);
            for(int dash=1;dash<fps*2&&!dashRoute;++dash)
                dashRoute|=CrossGap(second,dash,true,1.0f/fps);
        }
        printf("%dHz bareRoute=%d dashRoute=%d\n",fps,bareRoute,dashRoute);
        fflush(stdout);assert(bareRoute&&dashRoute);
    }
    // Non-full HP must be preserved by both red-block knockback and fall respawn.
    p.Reset({2260,285});p.TakeDamage(30);assert(p.GetHealth()==70);
    assert(HazardStep(p,w,c)&&p.IsBeingKnockedBack()&&p.GetHealth()==70);
    float oldX=p.GetBounds().x;
    PlayerInput fight;fight.right=true;fight.jumpPressed=true;fight.attackPressed=true;fight.parryPressed=true;fight.dashPressed=true;
    p.Update(dt,fight,w,c,e);
    assert(p.GetBounds().x<oldX&&!p.IsParrying()&&!c.IsAttacking()&&p.GetDashTimeLeft()==0&&p.GetHealth()==70);
    p.ApplyTutorialKnockback(1); // Already knocked back: may not reverse/refresh it.
    oldX=p.GetBounds().x;p.Update(dt,{},w,c,e);assert(p.GetBounds().x<oldX);
    w.UpdateTutorialCheckpoint({1700,290,40,40},true);
    assert(w.GetFallRespawnPoint().x==1700);
    p.RespawnAt(w.GetFallRespawnPoint());
    assert(p.GetBounds().x==1700&&p.GetBounds().y==290&&p.GetHealth()==70&&!p.IsBeingKnockedBack());
    p.Reset({2290,285});PlayerInput dash;dash.dashPressed=true;p.Update(dt,dash,w,c,e);
    assert(p.IsDashInvincible()&&!HazardStep(p,w,c)&&p.GetHealth()==100);
    p.Reset({2000,560});for(int i=0;i<60;++i)p.Update(dt,{},w,c,e);
    assert(p.GetBounds().y>600&&!p.IsGrounded()); // No invisible floor in pit.
    w.SetLevel(LevelId::Main);assert(w.HasEnemies()&&w.GetWidth()==3000&&w.GetPlatforms().size()==3);
    const Rectangle expected[]={{0,550,3000,50},{200,430,160,20},{430,330,160,20}};
    for(int i=0;i<3;++i)assert(std::memcmp(&w.GetPlatforms()[i],&expected[i],sizeof(Rectangle))==0);
    puts("PASS: actual physics single/double step, gap routes, red block no HP loss, input lock, repeat guard, dash immunity, checkpoint respawn HP preservation, no pit floor, original map data.");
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
    World preview;preview.Load(resources);preview.SetLevel(LevelId::Tutorial);
    PlayerVisual visual;visual.Load(resources);PlayerVisualState state;state.grounded=true;visual.Update(.1f,state);
    BeginDrawing();ClearBackground(SKYBLUE);preview.DrawBackground();
    Camera2D overview={};overview.target={2000,360};overview.offset={500,330};overview.zoom=.25f;
    BeginMode2D(overview);preview.DrawPlatforms();preview.DrawTutorialHazard();visual.Draw({1700,290,40,40});EndMode2D();
    rlDrawRenderBatchActive();TakeScreenshot("C:/Users/yang9/source/repos/MyFirstGame/outputs/tutorial-obstacles/overview.png");EndDrawing();
    visual.Unload();preview.Unload();title.Unload();CloseWindow();
    assert(ActualGameMain()==0);
    assert(frameNumber==18 && setLevels==3 && playerResets==5 && enemyResets==5 && level==LevelId::Tutorial && warnings==0);
    puts("PASS: actual main title->tutorial, retry tutorial, E away has no effect, E at far edge->main, retry main, mouse return to title without click-through, new game starts tutorial. Japanese glyphs and hint widths checked; clean resources/shutdown.");
}

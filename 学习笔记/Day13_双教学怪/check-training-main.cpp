#include "raylib.h"
#include "C:/Users/yang9/source/repos/myfirstgamerebuild/myfirstgamerebuild/World.h"
#include "C:/Users/yang9/source/repos/myfirstgamerebuild/myfirstgamerebuild/Player.h"
#include "C:/Users/yang9/source/repos/myfirstgamerebuild/myfirstgamerebuild/Enemy.h"
#include "C:/Users/yang9/source/repos/myfirstgamerebuild/myfirstgamerebuild/Combat.h"
#include "C:/Users/yang9/source/repos/myfirstgamerebuild/myfirstgamerebuild/TitleScreen.h"
#include "C:/Users/yang9/source/repos/myfirstgamerebuild/myfirstgamerebuild/CameraController.h"
#include "C:/Users/yang9/source/repos/myfirstgamerebuild/myfirstgamerebuild/Hud.h"
#include "C:/Users/yang9/source/repos/myfirstgamerebuild/myfirstgamerebuild/GameAudio.h"
#include <cassert>
#include <cstdio>
#include <cstdarg>
static int frame=0,warnings=0,resets=0,unloads=0;
static int nextId=0;
struct TestEnemy;
static TestEnemy* actors[2]={};
struct TestEnemy:Enemy
{
    int id=nextId++,updates=0;
    TestEnemy(){assert(id<2);actors[id]=this;}
    void Reset(Vector2 spawn,bool stationary=false)
    {
        if(stationary)assert(spawn.x==(id==0?2920:3520));else assert(spawn.x==250);
        Enemy::Reset(spawn,stationary);++resets;assert(GetHealth()==100&&!IsAttackActive());
    }
    bool Update(float dt,const World& world,const Rectangle& player)
    {
        ++updates;return Enemy::Update(dt,world,player);
    }
    void Unload(){Enemy::Unload();++unloads;}
};
struct TestPlayer:Player
{
    void Update(float dt,const PlayerInput& input,const World& world,Combat& combat,const Enemy& enemy)
    {
        Player::Update(dt,input,world,combat,enemy);
        if(frame==2)actors[0]->TakeDamage(100);
        if(frame==3){assert(actors[0]->GetHealth()==0&&actors[1]->GetHealth()==100);TakeDamage(1000);}
        if(frame==4)assert(actors[0]->GetHealth()==100&&actors[1]->GetHealth()==100);
        if(frame==5)Player::Reset({3960,510});
        if(frame==7)TakeDamage(1000);
        if(frame==9)TakeDamage(1000);
    }
};
static bool Stop(){return ++frame>12;}
static void HiddenInit(int w,int h,const char* title){SetConfigFlags(FLAG_WINDOW_HIDDEN);InitWindow(w,h,title);}
static TitleInput TitleInputForTest(){TitleInput input;input.confirm=frame==1||frame==11;return input;}
static PlayerInput PlayerInputForTest(){PlayerInput input;input.restartPressed=frame==4||frame==8;input.interactPressed=frame==6;return input;}
static bool KeyForTest(int key){return frame==10&&(key==KEY_DOWN||key==KEY_ENTER);}
static void Log(int level,const char* format,va_list args){if(level>=LOG_WARNING){vprintf(format,args);puts("");++warnings;}}
#define Enemy TestEnemy
#define Player TestPlayer
#define main GameEntryForTest
#define InitWindow HiddenInit
#define WindowShouldClose Stop
#define ReadTitleInput TitleInputForTest
#define ReadPlayerInput PlayerInputForTest
#define IsKeyPressed KeyForTest
#include "C:/Users/yang9/source/repos/myfirstgamerebuild/myfirstgamerebuild/main.cpp"
#undef Enemy
#undef Player
#undef main
#undef InitWindow
#undef WindowShouldClose
#undef ReadTitleInput
#undef ReadPlayerInput
#undef IsKeyPressed
int main()
{
    SetTraceLogCallback(Log);
    int result=GameEntryForTest();
    assert(result==0&&warnings==0&&resets==10&&unloads==2);
    puts("PASS actual main: two independent tutorial enemies; retry both; E switches main; main retry; return title/restart; unload both.");
}

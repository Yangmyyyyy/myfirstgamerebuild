#include "raylib.h"
#include "C:/Users/yang9/source/repos/myfirstgamerebuild/myfirstgamerebuild/World.h"
#include "C:/Users/yang9/source/repos/myfirstgamerebuild/myfirstgamerebuild/Player.h"
#include "C:/Users/yang9/source/repos/myfirstgamerebuild/myfirstgamerebuild/Enemy.h"
#include "C:/Users/yang9/source/repos/myfirstgamerebuild/myfirstgamerebuild/Combat.h"
#include "C:/Users/yang9/source/repos/myfirstgamerebuild/myfirstgamerebuild/TitleScreen.h"
#include "C:/Users/yang9/source/repos/myfirstgamerebuild/myfirstgamerebuild/CameraController.h"
#include "C:/Users/yang9/source/repos/myfirstgamerebuild/myfirstgamerebuild/Hud.h"
#include "C:/Users/yang9/source/repos/myfirstgamerebuild/myfirstgamerebuild/GameAudio.h"
#include "C:/Users/yang9/source/repos/myfirstgamerebuild/myfirstgamerebuild/BossPreview.h"
#include <cassert>
#include <cstdio>
#include <cstdarg>
static int frame=0,warnings=0,enemyUpdates=0,playerUpdates=0,previewUpdates=0,previewDraws=0,previewUnloads=0;
struct TestEnemy:Enemy
{
    bool Update(float dt,const World& world,const Rectangle& player)
    {++enemyUpdates;return Enemy::Update(dt,world,player);}
};
struct TestPlayer:Player
{
    void Update(float dt,const PlayerInput& input,const World& world,Combat& combat,const Enemy& enemy)
    {++playerUpdates;Player::Update(dt,input,world,combat,enemy);}
};
struct TestBossPreview:BossPreview
{
    void Update(float dt,const BossPreviewInput& input)
    {
        if(frame>=7&&frame<=10)assert(enemyUpdates==2&&playerUpdates==1);
        ++previewUpdates;BossPreview::Update(dt,input);
    }
    void Draw(const World& world,const Font& font)const{++previewDraws;BossPreview::Draw(world,font);}
    void Unload(){++previewUnloads;BossPreview::Unload();}
};
static bool CloseTest(){return ++frame>20;}
static void HiddenInit(int w,int h,const char* title){SetConfigFlags(FLAG_WINDOW_HIDDEN);InitWindow(w,h,title);}
static bool KeyTest(int key){return (key==KEY_F2&&(frame==1||frame==3||frame==6))||(key==KEY_ESCAPE&&(frame==11||frame==13));}
static TitleInput TitleTest(){TitleInput input;input.confirm=frame==4;return input;}
static PlayerInput PlayerTest(){return {};}
static BossPreviewInput PreviewTest(){BossPreviewInput input;input.action=frame==2?2:frame==7?1:frame==8?3:frame==9?4:-1;input.replay=frame==10;return input;}
static void Log(int level,const char* format,va_list args){if(level>=LOG_WARNING){vprintf(format,args);puts("");++warnings;}}
#define Enemy TestEnemy
#define Player TestPlayer
#define BossPreview TestBossPreview
#define main GameEntryForTest
#define InitWindow HiddenInit
#define WindowShouldClose CloseTest
#define IsKeyPressed KeyTest
#define ReadTitleInput TitleTest
#define ReadPlayerInput PlayerTest
#define ReadBossPreviewInput PreviewTest
#include "C:/Users/yang9/source/repos/myfirstgamerebuild/myfirstgamerebuild/main.cpp"
#undef Enemy
#undef Player
#undef BossPreview
#undef main
#undef InitWindow
#undef WindowShouldClose
#undef IsKeyPressed
#undef ReadTitleInput
#undef ReadPlayerInput
#undef ReadBossPreviewInput
int main()
{
    SetTraceLogCallback(Log);int result=GameEntryForTest();
    assert(result==0&&frame==13&&warnings==0&&previewUpdates==5&&previewDraws==7&&previewUnloads==1);
    assert(playerUpdates==3&&enemyUpdates==6);
    puts("PASS actual main F2 from title/game; original combat paused; action selection/replay; F2/Esc return; same-frame input isolation; game resumes and clean unload.");
}

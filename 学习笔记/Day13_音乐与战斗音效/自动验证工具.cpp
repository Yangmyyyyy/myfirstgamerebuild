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


#include "GameAudio.h"
#include <map>
#include <string>
#include <vector>
#include <filesystem>
static std::map<const void*,std::string> audioNames;
static std::vector<std::string> musicStarts;
static std::map<std::string,int> soundPlays;
static Music loadedTitle={},loadedLevel={};
static int musicLoads=0,soundLoads=0,musicUnloads=0,soundUnloads=0,streamUpdates=0;
static Music TrackedLoadMusic(const char* path)
{
    Music m=LoadMusicStream(path);assert(IsMusicValid(m));
    audioNames[m.stream.buffer]=std::filesystem::path(path).filename().string();++musicLoads;
    if(audioNames[m.stream.buffer]=="bgm_title.ogg")loadedTitle=m;else loadedLevel=m;
    float seconds=GetMusicTimeLength(m);
    assert(seconds>70&&seconds<100);return m;
}
static Sound TrackedLoadSound(const char* path)
{
    Sound sound=LoadSound(path);assert(IsSoundValid(sound));++soundLoads;
    auto name=std::filesystem::path(path).filename().string();audioNames[sound.stream.buffer]=name;
    float duration=static_cast<float>(sound.frameCount)/sound.stream.sampleRate;
    if(name=="weapon_swing.wav")assert(duration>.32f&&duration<.34f);
    else assert(duration>.5f&&duration<2);
    return sound;
}
static void TrackedPlayMusic(Music m){assert(!m.looping);musicStarts.push_back(audioNames[m.stream.buffer]);PlayMusicStream(m);}
static void TrackedPlaySound(Sound s){++soundPlays[audioNames[s.stream.buffer]];PlaySound(s);}
static void TrackedUpdate(Music m){++streamUpdates;UpdateMusicStream(m);}
static void TrackedUnloadMusic(Music m){++musicUnloads;UnloadMusicStream(m);}
static void TrackedUnloadSound(Sound s){++soundUnloads;UnloadSound(s);}
#define LoadMusicStream TrackedLoadMusic
#define LoadSound TrackedLoadSound
#define PlayMusicStream TrackedPlayMusic
#define PlaySound TrackedPlaySound
#define UpdateMusicStream TrackedUpdate
#define UnloadMusicStream TrackedUnloadMusic
#define UnloadSound TrackedUnloadSound
#include "C:/Users/yang9/source/repos/myfirstgamerebuild/myfirstgamerebuild/GameAudio.cpp"
#undef LoadMusicStream
#undef LoadSound
#undef PlayMusicStream
#undef PlaySound
#undef UpdateMusicStream
#undef UnloadMusicStream
#undef UnloadSound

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
        TakeScreenshot(TextFormat("C:/Users/yang9/source/repos/MyFirstGame/outputs/game-audio/%s",path));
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

static void CheckAudioAndCombat()
{
    InitAudioDevice();assert(IsAudioDeviceReady());
    GameAudio audio;audio.Load(resources);
    assert(musicLoads==2&&soundLoads==4);
    audio.Update(AudioScene::Title,.01f);
    for(int i=0;i<10;++i){WaitTime(.01);audio.Update(AudioScene::Title,.01f);}
    assert(musicStarts==std::vector<std::string>{"bgm_title.ogg"});
    audio.Update(AudioScene::Level,.01f);audio.Update(AudioScene::Level,.01f); // 教学→正式沿用同一音乐场景
    audio.Update(AudioScene::Defeat,.01f);audio.Update(AudioScene::Level,.01f); // 失败/重试不重启曲目
    assert(musicStarts.size()==2&&musicStarts.back()=="bgm_stages.mp3");
    audio.Update(AudioScene::Title,.01f);assert(musicStarts.size()==3);
    assert(streamUpdates==16);
    audio.PlaySwing();audio.PlayEnemyHit();audio.PlayPlayerHurt();
    assert(soundPlays["weapon_swing.wav"]==1&&soundPlays["weapon_hit.mp3"]==1&&soundPlays["enemy_hurt.mp3"]==1&&soundPlays["player_hurt.mp3"]==1);
    for(AudioScene scene:{AudioScene::Title,AudioScene::Level})
    {
        audio.Update(scene,.01f);
        Music m=scene==AudioScene::Title?loadedTitle:loadedLevel;
        int starts=static_cast<int>(musicStarts.size());
        SeekMusicStream(m,GetMusicTimeLength(m)-.03f); // 实际解码到原曲末尾，避免等待整首75/96秒
        bool ended=false;
        for(int i=0;i<100;++i)
        {
            WaitTime(.005);audio.Update(scene,.005f);
            if(!IsMusicStreamPlaying(m)){ended=true;break;}
        }
        assert(ended&&musicStarts.size()==starts);
        audio.Update(scene,1.0f);audio.Update(scene,1.0f);audio.Update(scene,.49f);
        assert(musicStarts.size()==starts&&!IsMusicStreamPlaying(m)); // 2.49秒仍安静
        audio.Update(scene,.02f);
        assert(musicStarts.size()==starts+1&&IsMusicStreamPlaying(m)&&GetMusicTimePlayed(m)<.5f);
    }
    audio.Update(AudioScene::Title,.01f);StopMusicStream(loadedTitle);audio.Update(AudioScene::Title,.01f);
    int beforeSwitch=static_cast<int>(musicStarts.size());
    audio.Update(AudioScene::Level,.01f); // 等待旧曲重播期间切场景，新曲仍立即开始
    assert(musicStarts.size()==beforeSwitch+1&&IsMusicStreamPlaying(loadedLevel));
    puts("PASS: 6 real files decoded/playable, .33s swing; both real music decoders reach EOS, remain stopped at 2.49s, restart at 2.51s from beginning; scene switch during wait starts immediately.");
    soundPlays.clear();
    World world;world.SetLevel(LevelId::Main);Player p;Enemy e;Combat combat;
    constexpr float dt=1.0f/120;
    p.Reset({500,510});e.Reset({550,510});p.Update(dt,{},world,combat,e);
    int hitEvents=0,swingEvents=0;
    for(int i=0;i<200;++i)
    {
        PlayerInput in;in.attackPressed=i==0||i==10||i==70;
        combat.UpdateTimers(dt);p.Update(dt,in,world,combat,e);
        if(combat.ResolvePlayerAttack(p,e)){++hitEvents;audio.PlayEnemyHit();}
        if(combat.ConsumeSwingStarted()){++swingEvents;audio.PlaySwing();}
        assert(!combat.ConsumeSwingStarted()); // 同帧第二次读取也不可重播
    }
    assert(swingEvents==3&&hitEvents==3&&e.GetHealth()==40);
    assert(soundPlays["weapon_swing.wav"]==3&&soundPlays["weapon_hit.mp3"]==3&&soundPlays["enemy_hurt.mp3"]==3);
    // 空挥、提前取消、无效输入与死亡不应生成命中/痛叫。
    combat.Cancel();e.Reset({1500,510});p.Reset({500,510});
    combat.TryStart(true,true,0,1);
    for(int i=0;i<65;++i){combat.UpdateTimers(dt);assert(!combat.ResolvePlayerAttack(p,e));if(combat.ConsumeSwingStarted())++swingEvents;}
    assert(swingEvents==4);
    combat.TryStart(true,true,0,1);combat.Cancel();combat.UpdateTimers(.2f);assert(!combat.ConsumeSwingStarted());
    combat.TryStart(true,false,0,1);assert(!combat.ConsumeSwingStarted());
    combat.TryStart(true,true,.4f,1);assert(!combat.ConsumeSwingStarted());
    for(int mode=0;mode<4;++mode)
    {
        combat.Cancel();p.Reset({850,510});e.Reset({800,510});p.Update(dt,{},world,combat,e);
        bool ready=false;
        for(int i=0;i<400;++i){e.Update(dt,world,p.GetBounds());if(e.IsAttackActive()){ready=true;break;}}
        assert(ready&&CheckCollisionRecs(e.GetAttackBox(),p.GetBounds()));
        if(mode==1){PlayerInput in;in.dashPressed=true;p.Update(dt,in,world,combat,e);}
        if(mode==2){PlayerInput in;in.parryPressed=true;p.Update(dt,in,world,combat,e);}
        if(mode==3)p.TakeDamage(10); // 已有受伤冷却，同一时刻的攻击不实际扣血
        int before=p.GetHealth();
        bool hurt=combat.ResolveEnemyAttack(p,e);
        assert(hurt==(mode==0));
        if(hurt)audio.PlayPlayerHurt();
        assert(p.GetHealth()==before-(mode==0?10:0));
        assert(!combat.ResolveEnemyAttack(p,e));
    }
    assert(soundPlays["player_hurt.mp3"]==1);
    puts("PASS: 3-stage combo reports 3 swings/3 hit+pain events; empty swing reports no hit; cancel/dead/dash blocks no ghost cue; actual enemy damage once, dash/parry/cooldown no hurt sound.");
    audio.Unload();audio.Unload();assert(musicUnloads==2&&soundUnloads==4);
    CloseAudioDevice();
    musicStarts.clear();soundPlays.clear();streamUpdates=0;
}

int main()
{
    SetTraceLogCallback(CaptureLog);
    SetConfigFlags(FLAG_WINDOW_HIDDEN);InitWindow(1000,600,"Tutorial validation");
    CheckTutorialPhysics();
    CheckAudioAndCombat();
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
    rlDrawRenderBatchActive();TakeScreenshot("C:/Users/yang9/source/repos/MyFirstGame/outputs/game-audio/overview.png");EndDrawing();
    CameraController edgeCamera;Rectangle standing={2640,510,40,40};edgeCamera.Update(standing,preview.GetWidth());
    BeginDrawing();ClearBackground(SKYBLUE);preview.DrawBackground();BeginMode2D(edgeCamera.GetCamera());
    preview.DrawPlatforms();visual.Draw(standing);EndMode2D();rlDrawRenderBatchActive();
    TakeScreenshot("C:/Users/yang9/source/repos/MyFirstGame/outputs/game-audio/exposed-wall.png");EndDrawing();
    visual.Unload();preview.Unload();title.Unload();CloseWindow();
    assert(ActualGameMain()==0);
    assert((musicStarts==std::vector<std::string>{"bgm_stages.mp3","bgm_title.ogg","bgm_stages.mp3"}));
    assert(streamUpdates==17&&musicLoads==4&&soundLoads==8&&musicUnloads==4&&soundUnloads==8);
    puts("PASS: actual main keeps level music across tutorial/main and retries, switches once on title return/new game, updates every frame, unloads all music/sound before audio shutdown.");
    assert(frameNumber==18 && setLevels==3 && playerResets==5 && enemyResets==5 && level==LevelId::Tutorial && warnings==0);
    puts("PASS: actual main title->tutorial, retry tutorial, E away has no effect, E at far edge->main, retry main, mouse return to title without click-through, new game starts tutorial. Japanese glyphs and hint widths checked; clean resources/shutdown.");
}

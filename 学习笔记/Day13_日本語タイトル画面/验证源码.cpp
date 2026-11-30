#include "raylib.h"
#include <cassert>
#include <cstdio>
#include <vector>
#include <cstring>
#include <cstdarg>
#include "C:/Users/yang9/source/repos/myfirstgamerebuild/myfirstgamerebuild/TitleScreen.h"
#include "C:/Users/yang9/source/repos/myfirstgamerebuild/myfirstgamerebuild/GameText.h"

static int frameNumber = 0;
static int warnings = 0;
static const char* resources="C:/Users/yang9/source/repos/myfirstgamerebuild/myfirstgamerebuild/resources";
static void CaptureLog(int level,const char* text,va_list args)
{
    if(level>=LOG_WARNING){char line[2048];vsnprintf(line,sizeof(line),text,args);puts(line);++warnings;}
}

TitleInput ScriptedTitleInput()
{
    TitleInput input;
    if(frameNumber==31) input.down=true;
    if(frameNumber==32 || frameNumber==36) input.confirm=true;
    if(frameNumber==34) input.back=true;
    if(frameNumber==35) input.up=true;
    return input;
}
bool ScriptedWindowShouldClose(){return frameNumber>=100;}
void TestInitWindow(int width,int height,const char* title)
{
    assert(std::strcmp(title,GameText::Title)==0);
    SetConfigFlags(FLAG_WINDOW_HIDDEN);
    InitWindow(width,height,title);
}
void TestEndDrawing()
{
    EndDrawing();
    if(frameNumber==10) TakeScreenshot("C:/Users/yang9/source/repos/MyFirstGame/outputs/title-screen/actual-title.png");
    if(frameNumber==33) TakeScreenshot("C:/Users/yang9/source/repos/MyFirstGame/outputs/title-screen/actual-credits.png");
    if(frameNumber==80) TakeScreenshot("C:/Users/yang9/source/repos/MyFirstGame/outputs/title-screen/actual-gameplay.png");
    ++frameNumber;
}

// 直接运行正式main的分支，只替换测试输入、有限循环和截图，不复制其状态切换实现。
#define main RealGameMain
#define InitWindow TestInitWindow
#define WindowShouldClose ScriptedWindowShouldClose
#define EndDrawing TestEndDrawing
#define ReadTitleInput ScriptedTitleInput
#include "C:/Users/yang9/source/repos/myfirstgamerebuild/myfirstgamerebuild/main.cpp"
#undef main
#undef InitWindow
#undef WindowShouldClose
#undef EndDrawing
#undef ReadTitleInput

static void CheckGlyphs(const Font& font,const char* text)
{
    int count=0;int* codes=LoadCodepoints(text,&count);
    for(int i=0;i<count;++i)
    {
        int index=GetGlyphIndex(font,codes[i]);
        assert(font.glyphs[index].value==codes[i]);
    }
    UnloadCodepoints(codes);
}

int main()
{
    SetTraceLogCallback(CaptureLog);
    SetConfigFlags(FLAG_WINDOW_HIDDEN);
    InitWindow(1000,600,"Japanese title validation");
    TitleScreen title;title.Load(resources);
    assert(IsFontValid(title.GetFont()));
    for(const char* text:{GameText::Title,GameText::Start,GameText::Credits,GameText::Quit,
        GameText::Back,GameText::MenuHelp,GameText::CreditsTitle,GameText::Defeat,GameText::Restart,
        GameText::Health,GameText::EnemyHealth,GameText::Attacking,GameText::Controls,GameText::Debug}) CheckGlyphs(title.GetFont(),text);
    for(const char* text:GameText::CreditsLines)CheckGlyphs(title.GetFont(),text);
    for(const char* text:GameText::MotionNames)CheckGlyphs(title.GetFont(),text);
    RenderTexture2D target=LoadRenderTexture(1000,600);
    TitleInput none;std::vector<int> visited;
    for(int frame=0;frame<10;++frame)
    {
        assert(title.Update(frame==0?.025f:.05f,none)==TitleAction::None);
        visited.push_back(title.GetRunnerFrame());
        assert(visited.back()==frame);
        BeginTextureMode(target);ClearBackground(BLACK);title.Draw();EndTextureMode();
        Image image=LoadImageFromTexture(target.texture);ImageFlipVertical(&image);
        ExportImage(image,TextFormat("C:/Users/yang9/source/repos/MyFirstGame/outputs/title-screen/frame-%02d.png",frame));
        UnloadImage(image);
    }
    TitleInput down;down.down=true;
    title.Update(0,down);assert(title.GetSelectedButton()==1);
    TitleInput confirm;confirm.confirm=true;
    assert(title.Update(0,confirm)==TitleAction::None && title.IsShowingCredits());
    title.Update(0,down);assert(title.IsShowingCredits());
    TitleInput back;back.back=true;
    title.Update(0,back);assert(!title.IsShowingCredits() && title.GetSelectedButton()==1);
    title.Update(0,down);assert(title.GetSelectedButton()==2);
    assert(title.Update(0,confirm)==TitleAction::Quit);
    title.Update(0,down);assert(title.GetSelectedButton()==0);
    assert(title.Update(0,confirm)==TitleAction::Start);
    TitleInput mouse;mouse.pointer={500,330};mouse.pointerMoved=true;
    assert(title.Update(0,mouse)==TitleAction::None && title.GetSelectedButton()==1);
    mouse.pointerPressed=true;
    title.Update(0,mouse);assert(title.IsShowingCredits());
    mouse.pointer={500,490};title.Update(0,mouse);assert(!title.IsShowingCredits());
    mouse.pointer={500,250};assert(title.Update(0,mouse)==TitleAction::Start);
    mouse.pointer={500,410};assert(title.Update(0,mouse)==TitleAction::Quit);
    mouse.pointer={20,20};assert(title.Update(0,mouse)==TitleAction::None);
    title.Unload();title.Unload();UnloadRenderTexture(target);CloseWindow();
    puts("PASS: Japanese glyph coverage; 10 run frames; keyboard wrap/start/credits/back/quit; mouse hover/click/outside; unload twice.");
    int code=RealGameMain();
    assert(code==0 && frameNumber==100 && warnings==0);
    puts("PASS: actual main title -> credits -> back -> gameplay, Japanese HUD, 100 frames, no resource warnings; clean shutdown.");
}

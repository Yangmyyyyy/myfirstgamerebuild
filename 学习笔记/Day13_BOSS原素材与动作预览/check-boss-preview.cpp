#include "raylib.h"
#include "C:/Users/yang9/source/repos/myfirstgamerebuild/packages/raylib.6.2.0/build/native/include/rlgl.h"
#include "C:/Users/yang9/source/repos/myfirstgamerebuild/myfirstgamerebuild/BossVisual.h"
#include "C:/Users/yang9/source/repos/myfirstgamerebuild/myfirstgamerebuild/BossPreview.h"
#include "C:/Users/yang9/source/repos/myfirstgamerebuild/myfirstgamerebuild/World.h"
#include "C:/Users/yang9/source/repos/myfirstgamerebuild/myfirstgamerebuild/TitleScreen.h"
#include "C:/Users/yang9/source/repos/myfirstgamerebuild/myfirstgamerebuild/GameText.h"
#include <cassert>
#include <cstdio>
#include <cstdarg>
static int warnings=0;
static void Log(int level,const char* format,va_list args){if(level>=LOG_WARNING){vprintf(format,args);puts("");++warnings;}}
int main()
{
    SetTraceLogCallback(Log);SetConfigFlags(FLAG_WINDOW_HIDDEN);InitWindow(1000,600,"Boss animation checks");
    const char* resources="C:/Users/yang9/source/repos/myfirstgamerebuild/myfirstgamerebuild/resources";
    BossVisual visual;assert(visual.Load(resources));
    const int counts[]={8,8,10,3,10};const float seconds[]={.12f,.10f,.10f,.09f,.12f};
    for(int action=0;action<5;++action)
    {
        for(int frame=0;frame<counts[action];++frame)
        {
            visual.SetMotion(static_cast<BossMotion>(action),true);visual.Update(frame*seconds[action]+.0001f);
            assert(visual.GetFrameCount()==counts[action]&&visual.GetFrame()==frame);
            BeginDrawing();ClearBackground(BLACK);visual.Draw({300,550},-1);visual.Draw({700,550},1);EndDrawing();
        }
        visual.SetMotion(static_cast<BossMotion>(action),true);
        visual.Update(counts[action]*seconds[action]+.001f);
        assert(visual.GetFrame()==(action<2?0:counts[action]-1));
        visual.SetMotion(static_cast<BossMotion>(action),true);assert(visual.GetFrame()==0);
    }
    visual.Unload();visual.Unload();assert(!visual.IsReady());
    assert(!visual.Load("C:/Users/yang9/source/repos/MyFirstGame/tmp/missing-boss-assets"));
    World world;world.Load(resources);world.SetLevel(LevelId::Main);
    TitleScreen title;title.Load(resources);const Font& font=title.GetFont();
    auto glyphs=[&](const char* text)
    {
        int count=0;int* codes=LoadCodepoints(text,&count);
        for(int i=0;i<count;++i)assert(font.glyphs[GetGlyphIndex(font,codes[i])].value==codes[i]);
        UnloadCodepoints(codes);
        assert(MeasureTextEx(font,text,24,0).x<960);
    };
    for(const char* text:GameText::BossPreviewHelp)glyphs(text);
    for(const char* text:GameText::BossActionNames)glyphs(text);
    glyphs(GameText::BossPreviewTitle);glyphs(GameText::BossMissingAssets);
    BossPreview preview;preview.Load(resources);
    const char* names[]={"idle","walk","attack","hurt","death"};
    for(int action=0;action<5;++action)
    {
        preview.Reset();BossPreviewInput input;input.action=action;preview.Update(0,input);
        int frames=action==0?20:action==1?16:action==2?20:action==3?8:24;
        for(int i=0;i<frames;++i)
        {
            if(i>0)preview.Update(.05f,{});
            BeginDrawing();preview.Draw(world,font);rlDrawRenderBatchActive();
            TakeScreenshot(TextFormat("C:/Users/yang9/source/repos/MyFirstGame/outputs/boss-preview/%s-%02d.png",names[action],i));EndDrawing();
        }
    }
    BossPreviewInput input;input.action=2;input.facing=1;preview.Update(.45f,input);
    BeginDrawing();preview.Draw(world,font);rlDrawRenderBatchActive();TakeScreenshot("C:/Users/yang9/source/repos/MyFirstGame/outputs/boss-preview/attack-right.png");EndDrawing();
    TitleInput credits;credits.down=true;title.Update(0,credits);credits={};credits.confirm=true;title.Update(0,credits);
    assert(title.IsShowingCredits());BeginDrawing();title.Draw();rlDrawRenderBatchActive();TakeScreenshot("C:/Users/yang9/source/repos/MyFirstGame/outputs/boss-preview/credits.png");EndDrawing();
    preview.Unload();title.Unload();world.Unload();CloseWindow();assert(warnings==0);
    puts("PASS 39 original non-magic frames, both directions, 8/8 loops, 10/3/10 end holds/replay, missing assets fallback, fonts/credits and actual preview rendering.");
}

#include "BossPreview.h"
#include "KeyPrompts.h"
#include "World.h"
#include "CameraController.h"
#include "GameText.h"

BossPreviewInput ReadBossPreviewInput()
{
    BossPreviewInput input;
    const int keys[]={KEY_ONE,KEY_TWO,KEY_THREE,KEY_FOUR,KEY_FIVE};
    for(int i=0;i<5;++i)if(IsKeyPressed(keys[i]))input.action=i;
    if(IsKeyPressed(KEY_A))input.facing=-1.0f;
    if(IsKeyPressed(KEY_D))input.facing=1.0f;
    input.replay=IsKeyPressed(KEY_SPACE);
    return input;
}
void BossPreview::Load(const char* resourceDirectory)
{
    visual.Load(resourceDirectory);
    referencePlayer.Load(resourceDirectory);
    Reset();
}
void BossPreview::Unload(){visual.Unload();referencePlayer.Unload();}
void BossPreview::Reset()
{
    visual.SetMotion(BossMotion::Idle,true);facing=-1.0f;
    PlayerVisualState state;state.grounded=true;referencePlayer.Update(0.0f,state);
}
void BossPreview::Update(float deltaTime,const BossPreviewInput& input)
{
    if(input.action>=0&&input.action<5)visual.SetMotion(static_cast<BossMotion>(input.action),true);
    else if(input.replay)visual.SetMotion(visual.GetMotion(),true);
    if(input.facing!=0.0f)facing=input.facing;
    visual.Update(deltaTime);
    PlayerVisualState state;state.grounded=true;referencePlayer.Update(deltaTime,state);
}
void BossPreview::Draw(const World& world,const Font& font,const KeyPrompts& prompts) const
{
    Rectangle reference={world.GetWidth()-990.0f,510,40,40};
    Vector2 feet={world.GetWidth()-650.0f,550.0f};
    CameraController camera;camera.Update({world.GetWidth()-750.0f,510,40,40},world.GetWidth());
    ClearBackground(SKYBLUE);world.DrawBackground();
    BeginMode2D(camera.GetCamera());
    world.DrawDecorations();world.DrawPlatforms();
    referencePlayer.Draw(reference);visual.Draw(feet,facing);
    EndMode2D();
    DrawRectangle(0,0,GameConfig::ScreenWidth,156,Fade(Color{24,30,42,255},0.90f));
    DrawTextEx(font,GameText::BossPreviewTitle,{20,14},24,0,{255,230,157,255});
    const char* action=GameText::BossActionNames[static_cast<int>(visual.GetMotion())];
    DrawTextEx(font,TextFormat(GameText::BossPreviewStatus,action,visual.GetFrame()+1,visual.GetFrameCount()),{20,48},24,0,RAYWHITE);
    prompts.Draw(font,GameText::BossPreviewHelp[0],{20,82},24,RAYWHITE);
    prompts.Draw(font,GameText::BossPreviewHelp[1],{20,116},24,RAYWHITE);
    if(!visual.IsReady())
    {
        DrawRectangle(20,175,960,72,Fade(BLACK,0.8f));
        DrawTextEx(font,GameText::BossMissingAssets,{32,188},24,0,RAYWHITE);
    }
}

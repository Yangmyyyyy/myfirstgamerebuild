#include "raylib.h"
#include "rlgl.h"
#include "C:/Users/yang9/source/repos/myfirstgamerebuild/myfirstgamerebuild/World.h"
#include "C:/Users/yang9/source/repos/myfirstgamerebuild/myfirstgamerebuild/PlayerVisual.h"
#include <cassert>
int main()
{
    SetConfigFlags(FLAG_WINDOW_HIDDEN);SetTraceLogLevel(LOG_WARNING);InitWindow(1000,600,"Tree silhouettes");
    const char* resources="C:/Users/yang9/source/repos/myfirstgamerebuild/myfirstgamerebuild/resources";
    World world;world.Load(resources);world.SetLevel(LevelId::Main);
    PlayerVisual player;player.Load(resources);PlayerVisualState state;state.grounded=true;player.Update(.1f,state);
    const char* files[]={"tree_oak_v1.png","tree_pine_v1.png","tree_birch_v1.png"};
    const Rectangle source[]={{21,267,1079,912},{226,82,660,1272},{153,109,813,1190}};
    const float heights[]={128,152,142};
    const float feetX[]={450,700,950};
    const float anchorX[]={535,334,357}; // 相对各裁切矩形的实心根部中心，桦树保留偏斜造型
    Texture2D textures[3]={};
    for(int i=0;i<3;++i)
    {
        textures[i]=LoadTexture(TextFormat("%s/decorations/candidates/%s",resources,files[i]));
        assert(IsTextureValid(textures[i]));SetTextureFilter(textures[i],TEXTURE_FILTER_POINT);
    }
    BeginDrawing();ClearBackground(SKYBLUE);world.DrawBackground();
    Camera2D camera={};camera.offset={500,300};camera.target={700,350};camera.zoom=1.2f;BeginMode2D(camera);
    for(int i=0;i<3;++i)
    {
        float scale=heights[i]/source[i].height;
        DrawTexturePro(textures[i],source[i],{feetX[i]-anchorX[i]*scale,550-heights[i],source[i].width*scale,heights[i]},{0,0},0,WHITE);
    }
    world.DrawPlatforms();player.Draw({810,510,40,40});EndMode2D();rlDrawRenderBatchActive();
    TakeScreenshot("C:/Users/yang9/source/repos/MyFirstGame/outputs/tree-type-candidates/tree-types-context.png");EndDrawing();
    for(Texture2D t:textures)UnloadTexture(t);player.Unload();world.Unload();CloseWindow();
}

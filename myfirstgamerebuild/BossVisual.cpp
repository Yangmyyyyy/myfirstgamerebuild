#include "BossVisual.h"
#include "GameConfig.h"
#include <algorithm>
#include <cmath>
#include <filesystem>
#include <string>

namespace
{
    struct Clip { const char* folder; int count; float seconds; bool loop; };
    const Clip clips[] = {
        {"Idle",8,0.12f,true}, {"Walk",8,0.10f,true},
        {"Attack",10,0.10f,false}, {"Hurt",3,0.09f,false}, {"Death",10,0.12f,false}
    };
    void DrawWarningStar(Vector2 center,bool blue)
    {
        constexpr float pixel=GameConfig::WarningStarPixelSize;
        for(int y=-6;y<=6;++y)for(int x=-6;x<=6;++x)
        {
            int ax=std::abs(x),ay=std::abs(y);
            if(!((ax<=1&&ay<=6)||(ay<=1&&ax<=6)||ax+ay<=4))continue;
            Color color=blue?Color{20,65,230,255}:Color{185,15,35,255};
            if(ax+ay<=3||((x==0||y==0)&&ax+ay<=5))color=blue?Color{35,170,255,255}:Color{255,45,65,255};
            if(ax+ay<=1)color=blue?Color{105,235,255,255}:Color{255,175,155,255};
            DrawRectangleRec({center.x+(x-.5f)*pixel,center.y+(y-.5f)*pixel,pixel,pixel},color);
        }
    }
    constexpr float CellWidth = 140.0f, CellHeight = 93.0f;
    constexpr Vector2 Anchor = {105.0f,92.0f}; // 原图身体中心/脚底基准，所有帧共用
}
bool BossVisual::Load(const char* resourceDirectory)
{
    Unload();
    const auto folder=std::filesystem::path(resourceDirectory)/"boss"/"bringer_of_death";
    if(!std::filesystem::exists(folder/"Idle"/"Bringer-of-Death_Idle_1.png"))
        return false; // 公开仓库不含许可禁止再分发的原图，缺图时预览显示说明，正常游戏仍可运行
    bool complete=true;
    for(int action=0;action<5;++action)
        for(int frame=0;frame<clips[action].count;++frame)
        {
            std::string file=std::string("Bringer-of-Death_")+clips[action].folder+"_"+std::to_string(frame+1)+".png";
            auto path=folder/clips[action].folder/file;
            textures[action][frame]=LoadTexture(path.string().c_str());
            if(IsTextureValid(textures[action][frame]))SetTextureFilter(textures[action][frame],TEXTURE_FILTER_POINT);
            else complete=false;
        }
    auto staggerPath=folder/"Staggered_user_20261201.png";
    if(std::filesystem::exists(staggerPath))
    {
        staggerTexture=LoadTexture(staggerPath.string().c_str());
        if(IsTextureValid(staggerTexture))SetTextureFilter(staggerTexture,TEXTURE_FILTER_POINT);
    }
    ready=complete;
    magicReady=ready;
    float spellLeft=CellWidth,spellRight=0.0f,spellBottom=0.0f;
    for (int i=0; i<24; ++i)
    {
        bool cast = i<8;
        int frame = cast ? i : i-8;
        std::string action = cast ? "Cast" : "Spell";
        auto path = folder/action/("Bringer-of-Death_"+action+"_"+std::to_string(frame+1)+".png");
        Texture2D& texture = cast ? castTextures[frame] : spellTextures[frame];
        if (std::filesystem::exists(path))
        {
            Image image=LoadImage(path.string().c_str());
            if(IsImageValid(image))
            {
                texture=LoadTextureFromImage(image);
                if(!cast)
                {
                    Rectangle visible=GetImageAlphaBorder(image,0.0f);
                    if(visible.width>0.0f)
                    {
                        spellLeft=std::min(spellLeft,visible.x);
                        spellRight=std::max(spellRight,visible.x+visible.width);
                        spellBottom=std::max(spellBottom,visible.y+visible.height);
                    }
                }
                UnloadImage(image);
            }
        }
        if (IsTextureValid(texture)) SetTextureFilter(texture,TEXTURE_FILTER_POINT);
        else magicReady=false; // 缺魔法素材时保留旧五动作预览，但不生成隐形法术
    }
    if(magicReady)spellAnchor={(spellLeft+spellRight)/2.0f,spellBottom};
    return ready;
}
void BossVisual::Unload()
{
    for(auto& action:textures)for(Texture2D& texture:action)
    {
        if(IsTextureValid(texture))UnloadTexture(texture);
        texture={};
    }
    for (Texture2D& texture : castTextures) { if(IsTextureValid(texture))UnloadTexture(texture); texture={}; }
    for (Texture2D& texture : spellTextures) { if(IsTextureValid(texture))UnloadTexture(texture); texture={}; }
    if(IsTextureValid(staggerTexture))UnloadTexture(staggerTexture);
    staggerTexture={};
    magicReady=false;
    ready=false;motion=BossMotion::Idle;elapsed=0.0f;
}
void BossVisual::SetMotion(BossMotion next,bool restart)
{
    if(next!=motion||restart){motion=next;elapsed=0.0f;}
}
void BossVisual::Update(float deltaTime)
{
    const Clip& clip=clips[static_cast<int>(motion)];
    elapsed+=std::max(0.0f,deltaTime);
    float duration=clip.count*clip.seconds;
    if(clip.loop)elapsed=std::fmod(elapsed,duration); // 待机/行走循环，持续预览也不会无限累计
    else elapsed=std::min(elapsed,duration); // 攻击/受击/死亡播一次并保持末帧，Space可以重播
}
bool BossVisual::IsFinished() const
{
    const Clip& clip=clips[static_cast<int>(motion)];
    return !clip.loop&&elapsed>=clip.count*clip.seconds; // 非循环且时间用完，才得到true
}
int BossVisual::GetFrame() const
{
    const Clip& clip=clips[static_cast<int>(motion)];
    return std::min(static_cast<int>(elapsed/clip.seconds),clip.count-1);
}
int BossVisual::GetFrameCount() const { return clips[static_cast<int>(motion)].count; }
void BossVisual::Draw(Vector2 feet,float facing) const
{
    if(!ready)return;
    Texture2D texture=textures[static_cast<int>(motion)][GetFrame()];
    Rectangle source={0,0,CellWidth,CellHeight};
    // 原素材面向左。向右时同时镜像图片和锚点，避免身体位置突然跳变。
    float anchorX=Anchor.x;
    if(facing>0){source.width=-CellWidth;anchorX=CellWidth-Anchor.x;}
    float scale=GameConfig::BossVisualScale;
    DrawTexturePro(texture,source,{feet.x-anchorX*scale,feet.y-Anchor.y*scale,
        CellWidth*scale,CellHeight*scale},{0,0},0,WHITE); // 等比例画原色；武器/刀光不计入人物体型
}

void BossVisual::DrawCast(Vector2 feet, float facing, int frame, bool warning) const
{
    if (!magicReady) return;
    frame=std::clamp(frame,0,7);
    float scale=GameConfig::BossVisualScale;
    bool right=facing>0.0f;
    float anchorX=right ? CellWidth-Anchor.x : Anchor.x;
    Rectangle destination={feet.x-anchorX*scale,feet.y-Anchor.y*scale,CellWidth*scale,CellHeight*scale};
    DrawTexturePro(castTextures[frame],{0,0,right ? -CellWidth : CellWidth,CellHeight},destination,{0,0},0,WHITE);
    if (!warning) return;
    // 与哥布林蓝星相同的像素十字形状，只把颜色改红；原Cast PNG完全不重画。
    float orbX=right ? CellWidth-84.0f : 84.0f;
    Vector2 center={destination.x+orbX*scale,destination.y+66.0f*scale};
    DrawWarningStar(center,false);
}
void BossVisual::DrawMelee(Vector2 feet,float facing,int frame,bool warning) const
{
    if(!ready)return;
    frame=std::clamp(frame,0,9);
    bool right=facing>0.0f;
    float scale=GameConfig::BossVisualScale;
    float anchorX=right?CellWidth-Anchor.x:Anchor.x;
    Rectangle destination={feet.x-anchorX*scale,feet.y-Anchor.y*scale,CellWidth*scale,CellHeight*scale};
    DrawTexturePro(textures[2][frame],{0,0,right?-CellWidth:CellWidth,CellHeight},destination,{0,0},0,WHITE);
    if(warning)
    {
        const Vector2 bladeTips[]={{111,62},{122,67},{128,31},{130,26}};
        Vector2 tip=bladeTips[std::min(frame,3)];
        if(right)tip.x=CellWidth-tip.x;
        DrawWarningStar({destination.x+tip.x*scale,destination.y+tip.y*scale},true);
    }
}

void BossVisual::DrawSpell(const Rectangle& player, int frame) const
{
    if (!magicReady) return;
    frame=std::clamp(frame,0,15);
    float scale=GameConfig::BossVisualScale;
    float centerX=player.x+player.width/2.0f;
    float footY=player.y+player.height;
    DrawTexturePro(spellTextures[frame],{0,0,CellWidth,CellHeight},
        {centerX-spellAnchor.x*scale,footY-spellAnchor.y*scale,CellWidth*scale,CellHeight*scale},
        {0,0},0,WHITE);
}

void BossVisual::DrawStaggered(Vector2 feet,float facing,float timeLeft) const
{
    if(!IsTextureValid(staggerTexture)){Draw(feet,facing);return;}
    float progress=GameConfig::BossStaggerDuration-timeLeft;
    float edgeDuration=4.0f*GameConfig::BossStaggerPoseFrame;
    int frame=0;
    if(progress<edgeDuration)
        frame=std::clamp(static_cast<int>(progress/GameConfig::BossStaggerPoseFrame),0,3);
    else if(timeLeft<=edgeDuration)
        frame=8+std::clamp(static_cast<int>((edgeDuration-timeLeft)/GameConfig::BossStaggerPoseFrame),0,3);
    else
        frame=4+static_cast<int>((progress-edgeDuration)/GameConfig::BossStaggerLoopFrame)%4;
    bool right=facing>0.0f;
    float scale=GameConfig::BossVisualScale;
    float anchorX=right?CellWidth-Anchor.x:Anchor.x;
    Rectangle destination={feet.x-anchorX*scale,feet.y-Anchor.y*scale,CellWidth*scale,CellHeight*scale};
    DrawTexturePro(staggerTexture,{frame*CellWidth,0,right?-CellWidth:CellWidth,CellHeight},destination,{0,0},0,WHITE);
    // 和小怪一样的黄色眩晕星，绕头顶转动；只叠加特效，不重绘人物或改体型。
    if(frame>=4 && frame<=7)
    {
        for(int i=0;i<3;++i)
        {
            float angle=progress*6.0f+i*2.0943951f;
            float nativeX=105.0f+std::cos(angle)*13.0f;
            if(right)nativeX=CellWidth-nativeX;
            Vector2 star={destination.x+nativeX*scale,destination.y+(42.0f+std::sin(angle)*3.0f)*scale};
            float pixel=scale;
            DrawRectangleRec({star.x-pixel,star.y-2*pixel,pixel,3*pixel},{255,213,64,255});
            DrawRectangleRec({star.x-2*pixel,star.y-pixel,3*pixel,pixel},{255,213,64,255});
            DrawRectangleRec({star.x-pixel,star.y-pixel,pixel,pixel},{255,246,160,255});
        }
    }
}

// 重做Day14日末复习：位置、动作时间和伤害各有职责，外观只读取结果。
// 用户12帧眩晕原图不重绘：1～4进入，5～8循环，9～12恢复；旋转黄星由代码另画。
// Spell透明画布边缘不等于可见底边；16帧共用锚点(67.5,92)，完整柱体贴玩家脚底。
// 图片与伤害都读取本帧玩家位置。法术先绘制、人物后绘制，所以人物显示在法术前面。

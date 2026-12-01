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
    ready=complete;
    magicReady=ready;
    for (int i=0; i<24; ++i)
    {
        bool cast = i<8;
        int frame = cast ? i : i-8;
        std::string action = cast ? "Cast" : "Spell";
        auto path = folder/action/("Bringer-of-Death_"+action+"_"+std::to_string(frame+1)+".png");
        Texture2D& texture = cast ? castTextures[frame] : spellTextures[frame];
        if (std::filesystem::exists(path)) texture = LoadTexture(path.string().c_str());
        if (IsTextureValid(texture)) SetTextureFilter(texture,TEXTURE_FILTER_POINT);
        else magicReady=false; // 缺魔法素材时保留旧五动作预览，但不生成隐形法术
    }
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
    constexpr float pixel=2.0f;
    for (int y=-6;y<=6;++y) for (int x=-6;x<=6;++x)
    {
        int ax=std::abs(x), ay=std::abs(y);
        if (!((ax<=1 && ay<=6)||(ay<=1 && ax<=6)||ax+ay<=4))continue;
        Color color={185,15,35,255};
        if(ax+ay<=3||((x==0||y==0)&&ax+ay<=5))color={255,45,65,255};
        if(ax+ay<=1)color={255,175,155,255};
        DrawRectangleRec({center.x+(x-0.5f)*pixel,center.y+(y-0.5f)*pixel,pixel,pixel},color);
    }
}
void BossVisual::DrawSpell(const Rectangle& player, int frame) const
{
    if (!magicReady) return;
    frame=std::clamp(frame,0,15);
    float scale=GameConfig::BossVisualScale;
    float centerX=player.x+player.width/2.0f;
    float bottomY=player.y+player.height-GameConfig::PlayerVisualHeight-GameConfig::BossSpellHeadGap; // 角色外观约72像素高；用真实头顶而不是40像素受击框顶
    DrawTexturePro(spellTextures[frame],{0,0,CellWidth,CellHeight},
        {centerX-CellWidth*scale/2.0f,bottomY-CellHeight*scale,CellWidth*scale,CellHeight*scale},
        {0,0},0,WHITE);
}

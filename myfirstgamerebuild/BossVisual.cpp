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
    return ready;
}
void BossVisual::Unload()
{
    for(auto& action:textures)for(Texture2D& texture:action)
    {
        if(IsTextureValid(texture))UnloadTexture(texture);
        texture={};
    }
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

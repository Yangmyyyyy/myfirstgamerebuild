#include "ParryEffects.h"
#include "GameConfig.h"
#include <algorithm>
#include <cmath>

namespace
{
    constexpr float Pixel = 2.0f; // 与角色原图放大后的像素密度相近
    void Dot(Vector2 position, Color color, float size = Pixel)
    {
        float x = std::round(position.x/Pixel)*Pixel;
        float y = std::round(position.y/Pixel)*Pixel;
        DrawRectangleRec({x-size/2,y-size/2,size,size},color);
    }
    void PixelRay(Vector2 tail, Vector2 tip, Color color)
    {
        float dx=tip.x-tail.x, dy=tip.y-tail.y;
        int steps=static_cast<int>(std::max(std::fabs(dx),std::fabs(dy))/Pixel)+1;
        for(int i=0;i<=steps;++i)
        {
            float t=static_cast<float>(i)/steps;
            Dot({tail.x+dx*t,tail.y+dy*t},color); // 用方形像素串成短亮线，不画柔糊光晕
        }
    }
}

void ParryEffects::Spawn(Vector2 position,float direction)
{
    bursts[nextBurst] = {position,direction < 0 ? -1.0f : 1.0f,0.0f};
    nextBurst = (nextBurst+1)%static_cast<int>(bursts.size()); // 池满时复用最早的位置
}
void ParryEffects::Update(float deltaTime)
{
    for(Burst& burst:bursts)
    {
        if(burst.age<0.0f) continue;
        burst.age+=std::max(0.0f,deltaTime);
        if(burst.age>=GameConfig::ParrySparkDuration) burst.age=-1.0f;
    }
}
void ParryEffects::Clear()
{
    for(Burst& burst:bursts) burst.age=-1.0f;
    nextBurst=0;
}
void ParryEffects::Draw() const
{
    for(const Burst& burst:bursts)
    {
        if(burst.age<0.0f) continue;
        float progress=burst.age/GameConfig::ParrySparkDuration;
        // 初始白芯很短，随后主要靠蓝白碎屑向外飞散，没有全屏闪白或停顿。
        if(burst.age<0.055f)
        {
            float radius=8.0f*(1.0f-burst.age/0.055f)+2.0f;
            PixelRay({burst.origin.x-radius,burst.origin.y},{burst.origin.x+radius,burst.origin.y},{99,216,255,255});
            PixelRay({burst.origin.x,burst.origin.y-radius*.7f},{burst.origin.x,burst.origin.y+radius*.7f},{166,239,255,255});
            Dot(burst.origin,{248,254,255,255},4.0f);
        }
        constexpr int count=12;
        for(int i=0;i<count;++i)
        {
            float lifetime=GameConfig::ParrySparkDuration*(0.65f+0.35f*(i%4)/3.0f);
            if(burst.age>=lifetime) continue;
            float angle=(i*30.0f-14.0f+(i%3)*6.0f)*DEG2RAD;
            Vector2 direction={std::cos(angle)*burst.direction,std::sin(angle)};
            float speed=125.0f+(i%4)*31.0f;
            float travel=3.0f+speed*burst.age/(1.0f+3.0f*burst.age); // 前快后慢，模拟碎屑阻力
            float length=(5.0f+(i%3)*2.0f)*(1.0f-progress);
            Vector2 tip={burst.origin.x+direction.x*travel,burst.origin.y+direction.y*travel+90.0f*burst.age*burst.age};
            Vector2 tail={tip.x-direction.x*length,tip.y-direction.y*length};
            float opacity=std::clamp((lifetime-burst.age)/0.075f,0.0f,1.0f);
            Color blue={58,158,255,255};
            Color bright=i%4==0 ? Color{255,235,185,255} : Color{223,250,255,255};
            PixelRay(tail,tip,Fade(blue,opacity));
            Dot(tip,Fade(bright,opacity)); // 蓝白为主，少量暖色金属碎屑强调撞击
        }
    }
}

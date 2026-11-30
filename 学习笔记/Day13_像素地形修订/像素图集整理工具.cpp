#include "raylib.h"
#include <cassert>
#include <climits>
#include <cstdio>
int main()
{
    Image source=LoadImage("C:/Users/yang9/.codex/generated_images/01a18277-8110-7952-82e4-eac17c0264d3/exec-e827ee51-beea-434a-b40f-52113773c14f.png");
    assert(source.data&&source.width==source.height);
    // 只做生成素材的交付规格整理：每格32像素，统一有限色板，保留平台透明区。
    const Color palette[]={
        {133,149,62,255},{104,124,48,255},{73,91,37,255},{52,68,32,255},
        {66,42,29,255},{66,42,29,255},{77,49,32,255},{89,58,38,255},
        {106,73,47,255},{121,87,57,255},{103,93,73,255},{136,123,95,255}
    };
    Image packed=GenImageColor(64,64,BLANK);
    Color* pixels=static_cast<Color*>(packed.data);
    float half=source.width/2.0f;
    for(int y=0;y<64;++y)for(int x=0;x<64;++x)
    {
        int qx=x/32,qy=y/32;
        // 采每个目标像素中心，并避开图集边界细线；不混合相邻像素。
        int sx=static_cast<int>(qx*half+2+(x%32+.5f)*(half-4)/32);
        int sy=static_cast<int>(qy*half+2+(y%32+.5f)*(half-4)/32);
        Color color=GetImageColor(source,sx,sy);
        if(qx==1&&qy==1&&color.a<128){pixels[y*64+x]=BLANK;continue;}
        int nearest=0,best=INT_MAX;
        for(int i=0;i<12;++i)
        {
            int dr=color.r-palette[i].r,dg=color.g-palette[i].g,db=color.b-palette[i].b;
            int distance=dr*dr+dg*dg+db*db;
            if(distance<best){best=distance;nearest=i;}
        }
        pixels[y*64+x]=palette[nearest];
    }
    assert(ExportImage(packed,"C:/Users/yang9/source/repos/myfirstgamerebuild/myfirstgamerebuild/resources/terrain_tiles_pixel_v2.png"));
    UnloadImage(packed);UnloadImage(source);
    puts("Packed generated atlas: 64x64, four 32px tiles, 12 colors + transparency.");
}

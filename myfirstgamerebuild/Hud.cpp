#include "Hud.h"
#include "Player.h"
#include "Enemy.h"
#include "Combat.h"
#include "PlayerVisual.h"
#include "GameConfig.h"
#include "GameText.h"
#include "World.h"
#include <cstring>

void DrawHud(const Player& player, const Enemy& enemy, const Combat& combat,
    const PlayerVisual& visual, const World& world, bool showCollision, const Font& font)
{
    // 用户正在重新设计UI：暂时不绘制体力、敌人血量、攻击文字和操作教学提示。
    // 实际生命值、移动、战斗和教学地图仍正常运行；标题/失败菜单由各自模块绘制。
    if (showCollision)
    {
        const char* names[] = {"Idle","Walk","Run","Dash","Rise","Fall","Land","Dead",
            "AttackChop","AttackSlash","AttackThrust","Hurt","Parry","Kick"};
        const char* translated = GameText::MotionNames[0];
        for (int i=0;i<14;++i)
            if (std::strcmp(visual.GetMotionName(),names[i])==0) translated=GameText::MotionNames[i];
        DrawTextEx(font,TextFormat(GameText::Debug,translated,visual.GetFrame()+1,
            visual.GetFrameCount(),player.IsGrounded(),GetFPS()),{20,20},24,0,BLACK); // 只有主动按F1时才显示调试信息
    }
}

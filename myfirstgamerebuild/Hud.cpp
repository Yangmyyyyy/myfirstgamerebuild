#include "Hud.h"
#include "Player.h"
#include "Enemy.h"
#include "Combat.h"
#include "PlayerVisual.h"
#include "GameConfig.h"
#include "GameText.h"
#include <cstring>

void DrawHud(const Player& player, const Enemy& enemy, const Combat& combat,
    const PlayerVisual& visual, bool showCollision, const Font& font)
{
    // 使用支持日文的字体；默认DrawText字体不包含这些汉字和假名。
    if (player.IsDead())
    {
        Vector2 size = MeasureTextEx(font, GameText::Defeat, 48, 0);
        DrawTextEx(font, GameText::Defeat, {(GameConfig::ScreenWidth-size.x)/2,230},48,0,{160,38,47,255});
        size = MeasureTextEx(font, GameText::Restart, 32, 0);
        DrawTextEx(font, GameText::Restart, {(GameConfig::ScreenWidth-size.x)/2,300},32,0,BLACK);
    }
    DrawTextEx(font,TextFormat(GameText::Health,player.GetHealth()),{20,16},32,0,BLACK);
    DrawTextEx(font,TextFormat(GameText::EnemyHealth,enemy.GetHealth()),{20,104},24,0,BLACK);
    if (combat.IsAttacking()) DrawTextEx(font,GameText::Attacking,{20,136},24,0,ORANGE);
    DrawTextEx(font,GameText::Controls,{20,58},16,0,BLACK);
    if (showCollision)
    {
        const char* names[] = {"Idle","Walk","Run","Dash","Rise","Fall","Land","Dead",
            "AttackChop","AttackSlash","AttackThrust","Hurt","Parry"};
        const char* translated = GameText::MotionNames[0];
        for (int i=0;i<13;++i)
            if (std::strcmp(visual.GetMotionName(),names[i])==0) translated=GameText::MotionNames[i];
        DrawTextEx(font,TextFormat(GameText::Debug,translated,visual.GetFrame()+1,
            visual.GetFrameCount(),player.IsGrounded(),GetFPS()),{20,80},16,0,BLACK);
    }
}

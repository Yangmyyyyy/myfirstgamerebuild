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
    // 使用清楚的日文位图字；24/48/72点整数倍绘制，避免不均匀缩放。
    DrawTextEx(font,TextFormat(GameText::Health,player.GetHealth()),{20,16},48,0,BLACK);
    if (world.IsTutorial())
    {
        DrawTextEx(font,GameText::TutorialName,{820,22},24,0,BLACK);
        DrawRectangleRec({20,64,960,64},{132,184,186,235});
        DrawRectangleLinesEx({20,64,960,64},2,{39,43,70,255});
        DrawTextEx(font,world.GetTutorialHint(player.GetBounds().x),{32,82},24,0,{39,43,70,255});
        if (player.GetBounds().x >= 1350)
            DrawTextEx(font,TextFormat(GameText::EnemyHealth,enemy.GetHealth()),{20,144},24,0,BLACK);
    }
    else
    {
        DrawTextEx(font,TextFormat(GameText::EnemyHealth,enemy.GetHealth()),{20,104},48,0,BLACK);
        if (combat.IsAttacking()) DrawTextEx(font,GameText::Attacking,{20,144},48,0,ORANGE);
        DrawTextEx(font,GameText::Controls,{20,58},24,0,BLACK);
    }
    if (showCollision)
    {
        const char* names[] = {"Idle","Walk","Run","Dash","Rise","Fall","Land","Dead",
            "AttackChop","AttackSlash","AttackThrust","Hurt","Parry"};
        const char* translated = GameText::MotionNames[0];
        for (int i=0;i<13;++i)
            if (std::strcmp(visual.GetMotionName(),names[i])==0) translated=GameText::MotionNames[i];
        DrawTextEx(font,TextFormat(GameText::Debug,translated,visual.GetFrame()+1,
            visual.GetFrameCount(),player.IsGrounded(),GetFPS()),{20,world.IsTutorial() ? 180.0f : 80.0f},24,0,BLACK);
    }
}

#include "PlayerInput.h"
#include "raylib.h"

PlayerInput ReadPlayerInput()
{
    PlayerInput input;
    input.left = IsKeyDown(KEY_A) || IsKeyDown(KEY_LEFT);
    input.right = IsKeyDown(KEY_D) || IsKeyDown(KEY_RIGHT);
    input.leftPressed = IsKeyPressed(KEY_A) || IsKeyPressed(KEY_LEFT);
    input.rightPressed = IsKeyPressed(KEY_D) || IsKeyPressed(KEY_RIGHT);
    // 不再读取Shift：跑步是Player记住的双击状态，C键仍是原滑铲。
    input.jumpPressed = IsKeyPressed(KEY_SPACE);
    input.jumpReleased = IsKeyReleased(KEY_SPACE);
    input.attackPressed = IsKeyPressed(KEY_J);
    input.kickPressed = IsKeyPressed(KEY_L); // 踢击不占用J普通攻击和K弹反
    input.parryPressed = IsKeyPressed(KEY_K); // 本帧刚按下K得到true，否则得到false
    input.dashPressed = IsKeyPressed(KEY_C);
    input.restartPressed = IsKeyPressed(KEY_R);
    input.interactPressed = IsKeyPressed(KEY_E); // 按下一次只产生一帧交互输入
    input.debugPressed = IsKeyPressed(KEY_F1);
    return input;
}

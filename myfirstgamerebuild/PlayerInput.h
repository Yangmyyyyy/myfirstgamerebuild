#pragma once
// 一帧的按键快照，不是玩家状态。放开按键后下一帧会重新读取。
struct PlayerInput
{
    bool left = false;
    bool right = false;
    bool leftPressed = false; // 区分“刚按下”和一直按住，供双击识别
    bool rightPressed = false;
    bool jumpPressed = false;
    bool jumpReleased = false;
    bool attackPressed = false;
    bool kickPressed = false; // L：发动踢击；快照只保存这一帧的按下
    bool parryPressed = false; // 保存本帧是否刚按下弹反键，初始为没有按下
    bool dashPressed = false;
    bool restartPressed = false;
    bool interactPressed = false; // E：与教学出口交互
    bool debugPressed = false;
};
PlayerInput ReadPlayerInput(); // 主循环每帧读取一次，方便检查输入和做回归测试

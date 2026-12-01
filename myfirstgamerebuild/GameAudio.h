#pragma once
#include "raylib.h"

enum class AudioScene { Title, Level, Defeat }; // 两张地图属于同一种音乐场景，不换曲也不重头播放

// 负责两首BGM、战斗与滑铲音效；UI和脚步仍由main播放。
class GameAudio
{
public:
    GameAudio() = default;
    GameAudio(const GameAudio&) = delete;
    GameAudio& operator=(const GameAudio&) = delete; // 音频句柄不能复制后重复释放
    void Load(const char* resourceDirectory); // 先由main创建声音设备，再加载一次
    void Update(AudioScene scene, float deltaTime); // 每帧补流，并用真实秒数计循环前的间隔
    void PlaySlide(); // 只在滑铲成功发动的当帧调用一次
    void PlaySwing(); // 每段挥剑进入生效阶段时调用一次
    void PlayBossHit(); // BOSS先只用已有武器命中声，不播放哥布林痛叫
    void PlayEnemyHit(); // 一次真实伤害同时播放命中声和怪物痛叫
    void PlayEnemySwing(); // 小怪这一刀首次进入生效阶段，空挥也能响
    void PlayEnemyAttackHit(); // 仅实际扣血时播放匕首命中和已有受伤声音
    void PlayJump(); // 成功起跳事件，包括允许的二段跳
    void PlayLand(); // 从空中落在平台上时播放一次
    void PlayPlayerHurt(); // 玩家确实扣血才调用，无敌/弹反/红块不调用
    void PlayParrySuccess(); // 成功接触事件被取走时，和盾沿火花一起触发
    void Unload(); // 必须先释放，再由main关闭声音设备
private:
    enum class Track { None, Title, Level };
    Track currentTrack = Track::None;
    bool waitingForLoop = false; // 音乐播完后，先等待而不是立即循环
    float loopWaitLeft = 0.0f; // 循环前还要等待多少现实秒
    Music titleMusic = {};
    Music levelMusic = {};
    Sound slide = {};
    Sound swing = {};
    Sound hit = {};
    Sound enemyHurt = {};
    Sound playerHurt = {};
    Sound parrySuccess = {};
    Sound enemySwing = {};
    Sound enemyAttackHit = {};
    Sound playerJump = {};
    Sound playerLand = {};
};

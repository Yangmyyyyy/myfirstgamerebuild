#pragma once
#include "raylib.h"
#include <array>

enum class AudioScene { Title, Level, Defeat, Boss, BossDefeat, BossVictory }; // 前两图共用关卡曲；第三图使用独立BOSS曲

// 负责标题/关卡/BOSS三首BGM及战斗音效；UI和脚步仍由main播放。
class GameAudio
{
public:
    GameAudio() = default;
    GameAudio(const GameAudio&) = delete;
    GameAudio& operator=(const GameAudio&) = delete; // 音频句柄不能复制后重复释放
    void Load(const char* resourceDirectory); // 先由main创建声音设备，再加载一次
    void Update(AudioScene scene, float deltaTime); // 每帧补流，并用真实秒数计循环前的间隔
    void SetPaused(bool value); // 暂停/恢复音乐和当时正在播放的音效，计时也停止
    void StopAllEffects(); // 返回标题/开始结尾前清理旧战斗声音
    bool IsBossVictoryFinished() const; // 必须等实际音效结束，不用猜它有多少秒
    void StopSlide(); // 开场时间停止时，擦土声也及时停止
    void PlaySlide(); // 只在滑铲成功发动的当帧调用一次
    void PlaySwing(); // 每段挥剑进入生效阶段时调用一次
    void PlayBossHit(); // 玩家武器接触声；BOSS自己的受击/死亡声由事件另播
    void SetBossCharging(bool charging); // 状态发生变化才启停，不在每帧重新播放
    void PlayBossSwing();
    void PlayBossSpell();
    void PlayBossHurt();
    void PlayBossDeath();
    void PlayBossStep();
    void StopBossSounds(); // 切图、重试或离开战斗时，清理旧动作的声音
    void PlayEnemyHit(); // 一次真实伤害同时播放命中声和怪物痛叫
    void PlayEnemySwing(); // 小怪这一刀首次进入生效阶段，空挥也能响
    void PlayEnemyAttackHit(); // 仅实际扣血时播放匕首命中和已有受伤声音
    void PlayJump(); // 成功起跳事件，包括允许的二段跳
    void PlayLand(); // 从空中落在平台上时播放一次
    void PlayPlayerHurt(); // 玩家确实扣血才调用，无敌/弹反/红块不调用
    void PlayParrySuccess(); // 成功接触事件被取走时，和盾沿火花一起触发
    void Unload(); // 必须先释放，再由main关闭声音设备
private:
    enum class Track { None, Title, Level, Boss };
    std::array<Sound,17> GetEffects() const; // 只复制句柄用于遍历，所有权仍在GameAudio
    bool paused = false;
    bool resumeMusic = false;
    std::array<bool,17> resumeEffects = {};
    Music& GetMusic(Track track); // 返回当前曲目的句柄，不复制音乐资源
    void UpdateBossVictory(float deltaTime, bool changedTrack); // 先淡出，再播放一次胜利声
    void ResetBossVictory(); // 离开胜利场景或重试时清理旧音效和计时
    bool bossVictory = false;
    bool victoryPlayed = false;
    float victoryFadeTimeLeft = 0.0f;
    float victoryFadeStartVolume = 0.0f;
    float currentMusicVolume = 0.0f; // 记住当前BGM响度，淡出从这里开始
    Sound victory = {};
    Track currentTrack = Track::None;
    bool waitingForLoop = false; // 音乐播完后，先等待而不是立即循环
    float loopWaitLeft = 0.0f; // 循环前还要等待多少现实秒
    Music titleMusic = {};
    Music levelMusic = {};
    Music bossMusic = {};
    Sound bossCharge={}, bossSpell={}, bossSwing={}, bossHurt={}, bossDeath={}, bossStep={};
    bool bossCharging=false;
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

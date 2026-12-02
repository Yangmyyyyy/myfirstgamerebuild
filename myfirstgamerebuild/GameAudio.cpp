#include "GameAudio.h"
#include "GameConfig.h"
#include <filesystem>
#include <algorithm> // 计时最低归零，避免音量变为负数
#include <initializer_list> // 遍历几项音效句柄，不转移它们的所有权

void GameAudio::Load(const char* resourceDirectory)
{
    Unload();
    if (!IsAudioDeviceReady()) return; // 电脑无声音设备时，游戏仍能正常运行
    const auto audio = std::filesystem::path(resourceDirectory) / "audio";
    // BGM较长，使用流式音乐；短音效一次读入，避免每次攻击重新读文件。
    titleMusic = LoadMusicStream((audio/"bgm_title.ogg").string().c_str());
    levelMusic = LoadMusicStream((audio/"bgm_stages.mp3").string().c_str());
    bossMusic=LoadMusicStream((audio/"bgm_boss.mp3").string().c_str());
    bossMusic.looping=false;
    victory = LoadSound((audio/"boss_victory.mp3").string().c_str());
    if (IsSoundValid(victory)) SetSoundVolume(victory,GameConfig::BossVictoryVolume);
    bossCharge=LoadSound((audio/"boss_charge.wav").string().c_str());
    bossSpell=LoadSound((audio/"boss_spell.wav").string().c_str());
    bossSwing=LoadSound((audio/"boss_swing.wav").string().c_str());
    bossHurt=LoadSound((audio/"boss_hurt.wav").string().c_str());
    bossDeath=LoadSound((audio/"boss_death.wav").string().c_str());
    bossStep=LoadSound((audio/"boss_step.wav").string().c_str());
    if(IsSoundValid(bossCharge))SetSoundVolume(bossCharge,GameConfig::BossChargeVolume);
    if(IsSoundValid(bossSpell))SetSoundVolume(bossSpell,GameConfig::BossSpellVolume);
    if(IsSoundValid(bossSwing))SetSoundVolume(bossSwing,GameConfig::BossSwingVolume);
    if(IsSoundValid(bossHurt))SetSoundVolume(bossHurt,GameConfig::BossHurtVolume);
    if(IsSoundValid(bossDeath))SetSoundVolume(bossDeath,GameConfig::BossDeathVolume);
    if(IsSoundValid(bossStep))SetSoundVolume(bossStep,GameConfig::BossStepVolume);
    titleMusic.looping = false; // 关闭库的无间隔循环，改由下面的倒计时重播
    levelMusic.looping = false;
    slide = LoadSound((audio/"slide_dirt.wav").string().c_str()); // 已确认的0.46秒擦土音效
    swing = LoadSound((audio/"weapon_swing.wav").string().c_str());
    hit = LoadSound((audio/"weapon_hit.mp3").string().c_str());
    enemyHurt = LoadSound((audio/"enemy_hurt.mp3").string().c_str());
    playerHurt = LoadSound((audio/"player_hurt.mp3").string().c_str());
    parrySuccess = LoadSound((audio/"parry_success.wav").string().c_str());
    enemySwing = LoadSound((audio/"enemy_dagger_swing.wav").string().c_str());
    enemyAttackHit = LoadSound((audio/"enemy_dagger_hit.wav").string().c_str());
    playerJump = LoadSound((audio/"player_jump.wav").string().c_str());
    playerLand = LoadSound((audio/"player_land.wav").string().c_str());
    if (IsSoundValid(enemySwing)) SetSoundVolume(enemySwing,GameConfig::EnemyDaggerSwingVolume);
    if (IsSoundValid(enemyAttackHit)) SetSoundVolume(enemyAttackHit,GameConfig::EnemyDaggerHitVolume);
    if (IsSoundValid(playerJump)) SetSoundVolume(playerJump,GameConfig::PlayerJumpVolume);
    if (IsSoundValid(playerLand)) SetSoundVolume(playerLand,GameConfig::PlayerLandVolume);
    if (IsSoundValid(slide)) SetSoundVolume(slide,GameConfig::SlideVolume);
    if (IsSoundValid(swing)) SetSoundVolume(swing,GameConfig::WeaponSwingVolume);
    if (IsSoundValid(hit)) SetSoundVolume(hit,GameConfig::WeaponHitVolume);
    if (IsSoundValid(enemyHurt)) SetSoundVolume(enemyHurt,GameConfig::EnemyHurtVolume);
    if (IsSoundValid(playerHurt)) SetSoundVolume(playerHurt,GameConfig::PlayerHurtVolume);
    if (IsSoundValid(parrySuccess)) SetSoundVolume(parrySuccess,GameConfig::ParrySuccessVolume);
}

Music& GameAudio::GetMusic(Track track)
{
    if(track==Track::Title)return titleMusic;
    if(track==Track::Boss)return bossMusic;
    return levelMusic;
}

void GameAudio::Update(AudioScene scene, float deltaTime)
{
    if (paused) return; // 不推进淡出/循环间隔，也不重启被暂停的声音
    bool leavingVictory = bossVictory && scene != AudioScene::BossVictory;
    if (leavingVictory) ResetBossVictory();
    Track wanted=Track::Level;
    if(scene==AudioScene::Title)wanted=Track::Title;
    else if(scene==AudioScene::Boss || scene==AudioScene::BossDefeat || scene==AudioScene::BossVictory)wanted=Track::Boss;
    bool changedTrack = wanted != currentTrack;
    if (changedTrack || leavingVictory) // 胜利后原曲已停止，同图重试也必须重新启动
    {
        if (IsMusicValid(titleMusic)) StopMusicStream(titleMusic);
        if (IsMusicValid(levelMusic)) StopMusicStream(levelMusic);
        if(IsMusicValid(bossMusic))StopMusicStream(bossMusic);
        Music& next=GetMusic(wanted);
        if (IsMusicValid(next)) PlayMusicStream(next); // 仅切曲时启动，不能放成每帧重播
        currentTrack = wanted;
        waitingForLoop = false; // 切到另一首曲目时立即播，不继承旧曲的等待
        loopWaitLeft = 0.0f;
    }
    if (scene == AudioScene::BossVictory)
    {
        UpdateBossVictory(deltaTime,changedTrack);
        return; // 胜利期间不进入普通循环逻辑，淡出后也不能重播BOSS曲
    }
    Music& active=GetMusic(currentTrack);
    if (!IsMusicValid(active)) return;
    float volume = GameConfig::StageBgmVolume;
    if (scene == AudioScene::Title) volume = GameConfig::TitleBgmVolume;
    else if(scene==AudioScene::Boss)volume=GameConfig::BossBgmVolume;
    else if (scene == AudioScene::Defeat || scene==AudioScene::BossDefeat) volume = GameConfig::DefeatBgmVolume;
    currentMusicVolume = volume;
    SetMusicVolume(active,volume); // 失败面板沿用关卡曲，轻一些；重试不重头播放
    if (waitingForLoop)
    {
        if (deltaTime > 0.0f) loopWaitLeft -= deltaTime; // 只消耗正的真实经过时间
        if (loopWaitLeft > 0.0f) return; // 间隔内不播放，也不忙等卡住主循环
        waitingForLoop = false;
        loopWaitLeft = 0.0f;
        SeekMusicStream(active,0.0f);
        PlayMusicStream(active); // 等满2.5秒，才开始下一轮
    }
    UpdateMusicStream(active); // 播放期间每帧补缓冲
    if (!IsMusicStreamPlaying(active))
    {
        waitingForLoop = true;
        loopWaitLeft = GameConfig::BgmLoopGap; // 这一轮自然结束，开始计下一次播放前的间隔
    }
}

void GameAudio::ResetBossVictory()
{
    if (IsSoundValid(victory)) StopSound(victory);
    bossVictory = false;
    victoryPlayed = false;
    victoryFadeTimeLeft = 0.0f;
    victoryFadeStartVolume = 0.0f;
}
void GameAudio::UpdateBossVictory(float deltaTime, bool changedTrack)
{
    bool justStarted = !bossVictory;
    if (justStarted)
    {
        bossVictory = true;
        victoryPlayed = false;
        victoryFadeTimeLeft = GameConfig::BossVictoryFadeDuration;
        victoryFadeStartVolume = changedTrack ? GameConfig::BossBgmVolume : currentMusicVolume;
        waitingForLoop = false; // 若刚好处于2.5秒曲间等待，也取消下一次循环
        loopWaitLeft = 0.0f;
    }
    if (victoryPlayed) return; // 连续停留在胜利场景，不会每帧重播音效
    if (!justStarted)
        victoryFadeTimeLeft = std::max(0.0f,victoryFadeTimeLeft-std::max(0.0f,deltaTime));
    float volumeRatio = victoryFadeTimeLeft / GameConfig::BossVictoryFadeDuration;
    currentMusicVolume = victoryFadeStartVolume * volumeRatio;
    if (IsMusicValid(bossMusic))
    {
        SetMusicVolume(bossMusic,currentMusicVolume);
        UpdateMusicStream(bossMusic); // 淡出时仍补流，不能只改数字却停止声音更新
    }
    if (victoryFadeTimeLeft <= 0.0f)
    {
        if (IsMusicValid(bossMusic)) StopMusicStream(bossMusic);
        if (IsSoundValid(victory)) PlaySound(victory);
        victoryPlayed = true; // 先记本轮已播，后面不因IsDead持续为true而再播
    }
}

std::array<Sound,17> GameAudio::GetEffects() const
{
    return {bossCharge,bossSpell,bossSwing,bossHurt,bossDeath,bossStep,victory,
        slide,swing,hit,enemyHurt,playerHurt,parrySuccess,enemySwing,enemyAttackHit,playerJump,playerLand};
}
void GameAudio::SetPaused(bool value)
{
    if (paused == value) return;
    paused = value;
    Music& active = GetMusic(currentTrack);
    auto effects = GetEffects();
    if (paused)
    {
        resumeMusic = currentTrack != Track::None && IsMusicValid(active) && IsMusicStreamPlaying(active);
        if (resumeMusic) PauseMusicStream(active);
        for (size_t i=0;i<effects.size();++i)
        {
            resumeEffects[i] = IsSoundValid(effects[i]) && IsSoundPlaying(effects[i]);
            if (resumeEffects[i]) PauseSound(effects[i]);
        }
    }
    else
    {
        if (resumeMusic && IsMusicValid(active)) ResumeMusicStream(active);
        for (size_t i=0;i<effects.size();++i)
            if (resumeEffects[i] && IsSoundValid(effects[i])) ResumeSound(effects[i]);
        resumeMusic = false;
        resumeEffects = {};
    }
}
void GameAudio::StopAllEffects()
{
    for (Sound effect : GetEffects()) if (IsSoundValid(effect)) StopSound(effect);
    resumeEffects = {}; // 已清理的声音不能在解除暂停时又被恢复
    bossCharging = false;
}
bool GameAudio::IsBossVictoryFinished() const
{
    return !paused && bossVictory && victoryPlayed &&
        (!IsSoundValid(victory) || !IsSoundPlaying(victory));
}

void GameAudio::StopSlide(){if(IsSoundValid(slide))StopSound(slide);}
void GameAudio::PlaySlide()
{
    if (IsSoundValid(slide)) PlaySound(slide); // 播放一次完整短音效，不在滑铲每帧重播
}
void GameAudio::PlaySwing()
{
    if (IsSoundValid(swing)) PlaySound(swing);
}
void GameAudio::PlayBossHit()
{
    if(IsSoundValid(hit))PlaySound(hit);
}
void GameAudio::SetBossCharging(bool charging)
{
    if(charging==bossCharging)return; // 连续多帧处于前摇，只启动一次
    bossCharging=charging;
    if(!IsSoundValid(bossCharge))return;
    if(charging)PlaySound(bossCharge);
    else StopSound(bossCharge); // 被踢断、死亡或前摇结束，蓄力声立即结束
}
void GameAudio::PlayBossSwing(){if(IsSoundValid(bossSwing))PlaySound(bossSwing);}
void GameAudio::PlayBossSpell(){if(IsSoundValid(bossSpell))PlaySound(bossSpell);}
void GameAudio::PlayBossHurt(){if(IsSoundValid(bossHurt))PlaySound(bossHurt);}
void GameAudio::PlayBossStep(){if(IsSoundValid(bossStep))PlaySound(bossStep);}
void GameAudio::PlayBossDeath()
{
    StopBossSounds(); // 死亡不叠着旧蓄力声或挥刀声
    if(IsSoundValid(bossDeath))PlaySound(bossDeath);
}
void GameAudio::StopBossSounds()
{
    for(Sound sound:{bossCharge,bossSpell,bossSwing,bossHurt,bossDeath,bossStep})
        if(IsSoundValid(sound))StopSound(sound);
    bossCharging=false;
}
void GameAudio::PlayEnemyHit()
{
    if (IsSoundValid(hit)) PlaySound(hit);
    if (IsSoundValid(enemyHurt)) PlaySound(enemyHurt);
}
void GameAudio::PlayEnemySwing()
{
    if (IsSoundValid(enemySwing)) PlaySound(enemySwing);
}
void GameAudio::PlayEnemyAttackHit()
{
    if (IsSoundValid(enemyAttackHit)) PlaySound(enemyAttackHit);
    PlayPlayerHurt(); // 武器接触声与原有受伤声职责不同，不覆盖其他伤害的声音入口
}
void GameAudio::PlayJump()
{
    if (IsSoundValid(playerJump)) PlaySound(playerJump);
}
void GameAudio::PlayLand()
{
    if (IsSoundValid(playerLand)) PlaySound(playerLand);
}
void GameAudio::PlayPlayerHurt()
{
    if (IsSoundValid(playerHurt)) PlaySound(playerHurt);
}
void GameAudio::PlayParrySuccess()
{
    if (IsSoundValid(parrySuccess)) PlaySound(parrySuccess);
}

void GameAudio::Unload()
{
    paused = false;
    resumeMusic = false;
    resumeEffects = {};
    ResetBossVictory();
    if (IsSoundValid(victory)) UnloadSound(victory);
    victory = {};
    currentMusicVolume = 0.0f;
    StopBossSounds();
    for(Sound sound:{bossCharge,bossSpell,bossSwing,bossHurt,bossDeath,bossStep})
        if(IsSoundValid(sound))UnloadSound(sound);
    bossCharge={};bossSpell={};bossSwing={};bossHurt={};bossDeath={};bossStep={};
    if(IsMusicValid(bossMusic))UnloadMusicStream(bossMusic);
    bossMusic={};
    if (IsMusicValid(titleMusic)) UnloadMusicStream(titleMusic);
    if (IsMusicValid(levelMusic)) UnloadMusicStream(levelMusic);
    if (IsSoundValid(slide)) UnloadSound(slide);
    if (IsSoundValid(swing)) UnloadSound(swing);
    if (IsSoundValid(hit)) UnloadSound(hit);
    if (IsSoundValid(enemyHurt)) UnloadSound(enemyHurt);
    if (IsSoundValid(playerHurt)) UnloadSound(playerHurt);
    if (IsSoundValid(parrySuccess)) UnloadSound(parrySuccess);
    if (IsSoundValid(enemySwing)) UnloadSound(enemySwing);
    if (IsSoundValid(enemyAttackHit)) UnloadSound(enemyAttackHit);
    if (IsSoundValid(playerJump)) UnloadSound(playerJump);
    if (IsSoundValid(playerLand)) UnloadSound(playerLand);
    enemySwing={}; enemyAttackHit={}; playerJump={}; playerLand={};
    titleMusic = {}; levelMusic = {};
    slide = {}; swing = {}; hit = {}; enemyHurt = {}; playerHurt = {}; parrySuccess = {};
    currentTrack = Track::None;
    waitingForLoop = false;
    loopWaitLeft = 0.0f;
}

// 重做Day14日末复习：短动作Sound一次加载，长BGM用Music流并每帧Update补缓冲。
// 标题/前两图/BOSS房三首曲，切场景才换曲；自然结束等2.5秒，不靠sleep卡住主循环。
// 蓄力属于持续状态：false到true启动，连续true不重播，结束/取消/死亡时停止。
// 其他BOSS声音用一次性事件；实际走动才响脚步，实际扣血才响受伤，死亡清旧动作声。
// 用户反馈太小后，六项动作素材峰值调到约-1dBFS，播放音量0.9～1.0；BGM保持0.20。
// 音量参数与素材原响度不同，音量调高不等于改变音高；桌面音频源没有覆盖。

// Day15复习：停止更新画面逻辑不会自动暂停声卡，声音须单独Pause/Resume。
// 暂停前记录哪些声音正在播，恢复时只恢复这些声音，不重新播放所有音效。
// IsBossVictoryFinished查询实际播放状态，避免按估计秒数提前截断胜利音效。

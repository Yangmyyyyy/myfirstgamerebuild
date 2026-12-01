#pragma once
// 会经常调手感的数值集中在这里。constexpr表示编译期常量，不是每帧变化的状态。
namespace GameConfig
{
    // Day14：踢击与施法都按秒计时，换帧率不改变招式总时长。
    constexpr float KickDuration = 0.48f; // 只播放蓄力到踢出，末尾保持伸腿，不加入收腿帧
    constexpr float KickFrameWeights[] = {0.18f,0.18f,0.14f,0.07f,0.06f,0.14f,0.11f,0.12f};
    // 前三帧占一半时间蓄力，第4/5帧快速伸腿，第6～8帧保持踢出姿势。
    constexpr float KickActiveStart = KickDuration * 0.63f; // 第6帧腿完全伸出时生效
    constexpr float KickActiveEnd = KickDuration; // 保持到踢出动作结束，同一脚仍只结算一次
    constexpr float KickReach = 44.0f; // 身体前方的踢击范围，单位为世界像素
    constexpr float BossCastWindup = 1.0f; // 第1帧加第2～4帧循环，总共1秒可踢断
    constexpr float BossCastFirstFrame = 0.12f;
    constexpr float BossCastLoopFrame = 0.10f;
    constexpr float BossCastReleaseFrame = 0.10f; // 第5～8帧顺序播放，各0.1秒
    constexpr float PlayerVisualHeight = 72.0f; // FreeKnight原人物约36原像素，2倍显示
    constexpr float BossSpellHeadGap = 8.0f; // 法术底部距离角色可见头顶的间隙
    constexpr float BossSpellFrame = 0.08f; // Spell16帧播一次，不在一帧内全部播放
    constexpr float BossCastCooldown = 2.5f; // 本次法术结束/被打断后，等待再施法
    constexpr float BossCastRange = 520.0f; // 本阶段只在玩家接近时原地施法
    constexpr int BossMaxHealth = 300; // Day14测试血量，现有每刀20点，后续按战斗难度再调
    constexpr float BossBodyWidth = 60.0f; // 躯干受击宽度，不含武器/刀光
    constexpr float BossBodyHeight = 150.0f; // 脚底到身体上部的受击高度
    constexpr float BossVisualScale = 3.0f; // 原54像素高的身体显示约162世界像素，和玩家对比后可调
    constexpr float CameraZoom = 1.2f; // 镜头放大1.2倍，方便观察角色动作
    // Day13新增音频音量：0静音，1为素材原音量；只调混音，不改变原文件音高。
    constexpr float BgmLoopGap = 2.5f; // 本轮播完后等2.5秒再从头播放，使用真实deltaTime
    constexpr float TitleBgmVolume = 0.28f;
    constexpr float StageBgmVolume = 0.22f;
    constexpr float DefeatBgmVolume = 0.12f;
    constexpr float WeaponSwingVolume = 0.55f;
    constexpr float WeaponHitVolume = 0.55f;
    constexpr float EnemyHurtVolume = 0.45f;
    constexpr float PlayerHurtVolume = 0.65f;
    constexpr float SlideVolume = 0.85f; // 滑铲擦土声的独立音量，0静音、1为原素材音量
    constexpr float ParrySuccessVolume = 0.92f; // 突出盾沿接触的金属声，保留混音余量
    constexpr int ScreenWidth = 1000;
    constexpr int ScreenHeight = 600;
    constexpr float WorldWidth = 3000.0f;
    constexpr float TutorialWorldWidth = 4000.0f; // 按草图预留开场平地、跳跃/冲刺练习区和右侧战斗空地
    constexpr float PlayerWidth = 40.0f;
    constexpr float PlayerHeight = 40.0f;
    constexpr float PlayerHurtDuration = 0.18f; // 原版单帧受击姿势的显示时间，独立于1秒受伤冷却
    constexpr float ParrySparkDuration = 0.24f; // 像素火花只持续0.24秒，不改变战斗时间
    constexpr float ParryDuration = 0.5f; // 每次弹反的有效时间，单位秒，先用这个数值测试
    constexpr int PlayerMaxHealth = 100;
    constexpr int EnemyMaxHealth = 100;
    constexpr int EnemyMaxPoise = 100; // 敌人的最大韧性，初始设为100点
    constexpr int ParryPoiseDamage = 100; // 成功弹反一次，削减敌人100点韧性
    constexpr float EnemyStaggerDuration = 2.0f; // 破防总计2秒现实时间，包含受击与恢复动作
    constexpr float StaggerImpactDuration = 0.4f; // 破防前0.4秒播放受击过渡，不改变游戏时间流速
    constexpr float StaggerPoseFrameDuration = 0.06f; // 失衡进入、起身恢复各4帧，每帧现实秒数
    constexpr float StaggerLoopFrameDuration = 0.1f; // 中间带星星4帧循环的每帧现实秒数
    constexpr float EnemyPatrolDuration = 2.0f;     // 每段巡逻行走2秒
    constexpr float EnemyAttackDuration = 0.72f; // 原0.48秒延长1.5倍，玩法计时与8帧动画共用
    constexpr int EnemyAttackDamage = 10; // 敌人每刀命中造成10点伤害
    constexpr float EnemyPatrolWaitDuration = 1.5f; // 每段行走结束后，原地等待1.5秒
    constexpr float WalkSpeed = 200.0f;
    constexpr float RunSpeed = 300.0f;
    constexpr float WalkAnimationCycle = 0.72f; // 行走左右脚完成一轮的秒数，只影响外观
    constexpr float RunAnimationCycle = 0.50f; // 跑步一轮更快，仍保留12帧
    constexpr float Gravity = 900.0f;
    constexpr float JumpSpeed = 400.0f;
    constexpr int AirJumps = 1;
    constexpr float CoyoteTime = 0.1f;
    constexpr float DashSpeed = 600.0f;
    constexpr float DashDuration = 0.4f;
    constexpr float DashCooldown = 0.8f;
    constexpr float DashInvincibleTime = 0.4f;
    constexpr float AttackDuration = 0.44f; // 每段总时长0.44秒；当前三段分别4/6/4帧
    constexpr float AttackChopFrameWeights[] = { 0.43f, 0.12f, 0.20f, 0.25f }; // 新素材按真实帧数分配时间，合计1
    constexpr float AttackActiveStart = AttackDuration * 0.43f; // 攻击进行到总时长的43%时，开始允许伤害
    constexpr float AttackActiveEnd = AttackDuration * 0.55f;   // 进行到55%时，结束伤害生效阶段
    constexpr float AttackSlashFrameWeights[] = { 0.24f, 0.18f, 0.18f, 0.12f, 0.12f, 0.16f }; // 新素材按真实帧数分配时间，合计1
    constexpr float AttackThrustFrameWeights[] = { 0.28f, 0.38f, 0.17f, 0.17f }; // 新素材按真实帧数分配时间，合计1
    constexpr float AttackSlashActiveStart = AttackDuration * 0.24f; // 前两帧结束，剑开始横向挥出
    constexpr float AttackSlashActiveEnd = AttackDuration * 0.60f; // 横劈第3帧结束后收招，关闭伤害
    constexpr float AttackThrustActiveStart = AttackDuration * 0.28f; // 第三段第1帧准备结束
    constexpr float AttackThrustActiveEnd = AttackDuration * 0.66f; // 第三段第2帧结束，随后下蹲横扫收招
    constexpr float AttackChopStepDistance = 12.0f; // 第一段前踏总距离，像素
    constexpr float AttackSlashStepDistance = 18.0f; // 第二段横劈向前带一步
    constexpr float AttackThrustStepDistance = 28.0f; // 第三段突刺前踏稍远
    constexpr float AttackStepStart = AttackDuration * 0.18f; // 准备动作后开始踏步
    constexpr float AttackStepEnd = AttackDuration * 0.66f; // 挥动结束附近停止，不在收招时持续滑行
    constexpr float AttackReach = 60.0f;
    constexpr int PlayerAttackDamage = 20; // 玩家每次普通攻击造成20点伤害
    constexpr float DamageCooldown = 1.0f;
}

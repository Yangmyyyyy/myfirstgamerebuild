#pragma once
// 会经常调手感的数值集中在这里。constexpr表示编译期常量，不是每帧变化的状态。
namespace GameConfig
{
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

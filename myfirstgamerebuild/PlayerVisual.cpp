#include "PlayerVisual.h"
#include "rlgl.h" // 原角色分层组合，镜像仍围绕同一个脚底锚点
#include "HeroAnimationData.h"
#include "HeroStyle.h"
#include "GameConfig.h"
#include <algorithm>
#include <filesystem>

void PlayerVisual::Load(const char* resourceDirectory)
{
    Unload(); // 重新加载前先释放旧纹理；窗口必须已创建
    const std::filesystem::path folder = std::filesystem::path(resourceDirectory) / "hero";
    for (int i = 0; i < 13; ++i) // 依次加载编号0～12的动作图集
    {
        const auto& clip = HeroAnimationData::GetClip(i);
        heroTextures[i] = LoadTexture((folder / clip.file).string().c_str());
        if (heroTextures[i].id != 0)
            SetTextureFilter(heroTextures[i], TEXTURE_FILTER_POINT);
    }
    paletteReady = false; // 原作者配色直接显示，避免旧角色调色器改变盔甲颜色。
}

bool PlayerVisual::Update(float deltaTime, const PlayerVisualState& state)
{
    hitOffset = state.hitOffset;
    carrying = state.carrying;
    int flashStep = static_cast<int>(state.dashInvincibleTime / 0.08f);
    int damageStep = static_cast<int>(state.damageCooldown / 0.08f);
    tint = ((state.dashInvincibleTime > 0 && flashStep % 2 == 0) || (state.damageCooldown > 0 && damageStep % 2 == 0))
               ? YELLOW
               : WHITE;

    if (state.hurtTimeLeft > 0.0f)
        tint = WHITE; // 显示受击姿势时保留原图配色，结束后沿用原有冷却闪烁。

    // 使用物理报告的落地变化，只播放外观缓冲，不改速度/跳跃/碰撞。
    if (!grounded && state.grounded && (motion == Motion::Rise || motion == Motion::Fall))
        landingTimeLeft = 0.12f;
    else
        landingTimeLeft = std::max(0.0f, landingTimeLeft - deltaTime);

    motion = Motion::Idle;
    if (state.dead)
        motion = Motion::Dead;
    else if (state.hurtTimeLeft > 0.0f)
        motion = Motion::Hurt; // 死亡优先，其次显示本次受击
    else if (state.dashTimeLeft > 0)
        motion = Motion::Dash;
    else if (state.parryTimeLeft > 0.0f)
        motion = Motion::Parry; // 弹反时间没结束，显示挥盾
    else if (state.kickTimeLeft > 0.0f)
        motion = Motion::Kick; // 高于普通攻击
    else if (state.attacking)
    {
        if (state.comboStep == 2)
        {
            motion = Motion::AttackSlash; // 第二段播放横劈
        }
        else if (state.comboStep == 3)
        {
            motion = Motion::AttackThrust; // 第三段播放下蹲横扫，Thrust是历史名称
        }
        else
        {
            motion = Motion::AttackChop; // 第一段播放竖劈
        }
    }
    else if (!state.grounded)
        motion = state.velocityY < 0 ? Motion::Rise : Motion::Fall;
    else if (state.moving)
        motion = state.running ? Motion::Run : Motion::Walk;
    else if (landingTimeLeft > 0)
        motion = Motion::Land;

    bool locomoting = motion == Motion::Walk || motion == Motion::Run;
    bool wasLocomoting = previousAnimation == Motion::Walk || previousAnimation == Motion::Run;
    if (!locomoting || !wasLocomoting)
        locomotionPhase = 0.0f; // 停下、起跳或攻击后，下次重新迈步；走跑互切保留阶段
    bool footstep = false;
    if (locomoting)
    {
        float cycle = motion == Motion::Run ? GameConfig::RunAnimationCycle : GameConfig::WalkAnimationCycle;
        float nextPhase = locomotionPhase + deltaTime / cycle; // 先保留可能超过1的进度，才能检查跨轮落脚
        constexpr int contactFrames[] = {1, 6}; // 图集第2和第7帧的脚第一次踩实；下标从0开始
        constexpr int frameCount = HeroAnimationData::Clips[1].count; // 走和跑共用10帧原图
        for (int contactFrame : contactFrames)
        {
            float contactPhase = static_cast<float>(contactFrame) / frameCount;
            if (contactPhase <= locomotionPhase)
                contactPhase += 1.0f; // 本轮已播过，检查下一轮
            if (nextPhase >= contactPhase)
                footstep = true; // 掉帧跨过落脚帧时，也只请求播放一次
        }
        locomotionPhase = nextPhase - static_cast<int>(nextPhase); // 绘制只读取当前轮的0到1进度
    }
    if (motion != previousAnimation)
    {
        animationTime = 0.0f;
        previousAnimation = motion;
    }
    animationTime += deltaTime;
    animation = 0;
    if (motion == Motion::Walk)
        animation = 1;
    else if (motion == Motion::Run)
        animation = 2;
    else if (motion == Motion::Rise)
        animation = 3;
    else if (motion == Motion::Fall)
        animation = 8;
    else if (motion == Motion::Hurt)
        animation = 10; // 原作者自带的受击图
    else if (motion == Motion::Parry)
        animation = 11; // 弹反动作使用第11号盾牌图集
    else if (motion == Motion::Kick)
        animation = 12; // 第13张图集为用户选定的踢击
    else if (motion == Motion::Dead)
        animation = 9; // 独立死亡动画，播放结束后保持倒地。
    else if (motion == Motion::Land)
        animation = 0; // 包内没有落地动画，回到待机。
    else if (motion == Motion::Dash)
        animation = 4;
    else if (motion == Motion::AttackChop)
        animation = 5; // 第六张纹理是竖劈图片
    else if (motion == Motion::AttackSlash)
        animation = 6; // 横劈纹理与数据的编号
    else if (motion == Motion::AttackThrust)
        animation = 7; // 下蹲横扫纹理与数据的编号

    const auto& clip = HeroAnimationData::GetClip(animation); // 按编号取得对应动作数据
    frame = static_cast<int>(animationTime / clip.seconds) % clip.count;
    // 跳跃跟随实际物理阶段，不循环整段动画，也不再叠加预览页模拟的位移。
    if (locomoting)
        frame = std::min(clip.count - 1, static_cast<int>(locomotionPhase * clip.count)); // 用共享步态进度选择走跑帧
    else if (motion == Motion::Parry)
    {
        float elapsed = GameConfig::ParryDuration - state.parryTimeLeft; // 总时间减剩余时间，得到已过时间
        frame = static_cast<int>(elapsed / clip.seconds); // 每经过0.04秒，前进一帧

        if (frame >= clip.count)
        {
            frame = clip.count - 1; // 超出帧数时保持最后一帧，不重新举盾
        }
    }
    else if (motion == Motion::Kick)
    {
        float elapsed = GameConfig::KickDuration - state.kickTimeLeft;
        float progress = std::clamp(elapsed / GameConfig::KickDuration, 0.0f, 1.0f);
        float frameEnd = 0.0f;
        frame = clip.count - 1; // 到末尾仍保持踢出，不倒放、不循环收腿
        for (int i = 0; i < clip.count; ++i)
        {
            frameEnd += GameConfig::KickFrameWeights[i]; // 累加各姿势所占时间，蓄力慢、伸腿快
            if (progress < frameEnd)
            {
                frame = i;
                break; // 已找到本帧姿势，不再继续选择后面的帧
            }
        }
    }
    else if (motion == Motion::Rise)
        frame = std::min(clip.count - 1, static_cast<int>(animationTime / clip.seconds));
    else if (motion == Motion::Fall)
        frame = std::min(clip.count - 1, static_cast<int>(animationTime / clip.seconds));
    else if (motion == Motion::Land)
        frame = 0;
    else if (motion == Motion::Dash)
    {
        float progress = (GameConfig::DashDuration - state.dashTimeLeft) / GameConfig::DashDuration;
        // 一次冲刺播放8个滑铲阶段：先入铲，中段贴地滑行，最后收势。
        frame = std::clamp(static_cast<int>(progress * clip.count), 0, clip.count - 1);
    }
    else if (motion == Motion::AttackChop || motion == Motion::AttackSlash || motion == Motion::AttackThrust)
    {
        float elapsed = GameConfig::AttackDuration - state.attackTimeLeft; // 本次攻击已经经过的时间
        float progress = std::clamp(elapsed / GameConfig::AttackDuration, 0.0f, 1.0f); // 总进度限制在0到1
        const float* frameWeights = GameConfig::AttackChopFrameWeights; // 默认读取第一段的帧时长表
        if (motion == Motion::AttackSlash)
            frameWeights = GameConfig::AttackSlashFrameWeights;
        else if (motion == Motion::AttackThrust)
            frameWeights = GameConfig::AttackThrustFrameWeights;
        float frameEnd = 0.0f; // 累加每帧比例，得到这一帧结束时的进度
        frame = clip.count - 1; // 如果进度已到末尾，保留最后一帧，不循环回举剑
        for (int i = 0; i < clip.count; ++i)
        {
            frameEnd += frameWeights[i]; // 前面帧的时长加起来，形成当前帧的结束边界
            if (progress < frameEnd)
            {
                frame = i; // 进度落在这一帧的区间，选择这一帧
                break; // 已找到本次要画的帧，不再检查后面的帧
            }
        }
    }
    else if (motion == Motion::Dead)
        frame =
            std::min(clip.count - 1, static_cast<int>(animationTime / clip.seconds)); // 到最后一帧后保持，不循环站起

    grounded = state.grounded;
    lookDirection = motion == Motion::Dash ? state.dashDirection : state.facingDirection;
    return footstep;
}

Vector2 PlayerVisual::GetParrySparkOrigin(const Rectangle& player, Vector2 contact, float direction) const
{
    // 只有来刀侧确实显示盾时才用盾沿。背后来刀沿用碰撞接触点，玩法判定不依赖外观。
    if (motion != Motion::Parry || lookDirection * direction <= 0.0f || heroTextures[animation].id == 0)
        return contact;
    const auto& clip = HeroAnimationData::Parry;
    const auto& pose = clip.frames[frame];
    Vector2 shield = HeroAnimationData::ParryShieldEdges[frame];
    float offsetX = (pose.source.x + shield.x - pose.anchor.x) * clip.scale;
    float offsetY = (pose.source.y + shield.y - pose.anchor.y) * clip.scale;
    return {player.x + player.width / 2 + lookDirection * offsetX, player.y + player.height + offsetY};
}

void PlayerVisual::Draw(const Rectangle& body) const
{
    Rectangle player = body;
    player.x += hitOffset.x;
    player.y += hitOffset.y; // 后面整个人物一起偏移，不改变宽高、图集或锚点
    if (carrying && motion != Motion::Dead)
    {
        DrawCarryPose(player);
        return;
    }
    if (heroTextures[animation].id == 0)
    {
        DrawRectangleRec(player, tint);
        return;
    }
    const auto& clip = HeroAnimationData::GetClip(animation); // 按编号取得对应动作数据
    const auto& pose = clip.frames[frame];
    Rectangle source = pose.source;
    float width = source.width * clip.scale;
    float height = source.height * clip.scale;
    float xFromAnchor = (source.x - pose.anchor.x) * clip.scale;
    float centerX = player.x + player.width / 2;
    float footY = player.y + player.height; // 外观脚底与碰撞体底部一致，空中也沿用同一基准。
    if (grounded)
        DrawEllipse(static_cast<int>(centerX), static_cast<int>(footY), 12, 2, Fade(BLACK, 0.16f));
    // 围绕脚底锚点翻转，剑伸得更远时也不会把身体挤到碰撞框另一侧。
    float x = centerX + xFromAnchor;
    if (lookDirection < 0)
    {
        source.width = -source.width;
        x = centerX - xFromAnchor - width;
    }
    if (paletteReady)
    {
        int profileIndex = animation; // 移动动作先沿用原编号
        if (animation == 5)
            profileIndex = 7; // 竖劈对应调色表下标7
        else if (animation == 6)
            profileIndex = 5; // 横劈对应下标5
        else if (animation == 7)
            profileIndex = 6; // 历史Thrust配置对应下标6，现用下蹲横扫
        const auto& profile = HeroStyle::Profiles[profileIndex]; // 读取该动作的调色配置
        SetShaderValue(paletteShader, clothGainLocation, profile.cloth, SHADER_UNIFORM_VEC3);
        SetShaderValue(paletteShader, leatherGainLocation, profile.leather, SHADER_UNIFORM_VEC3);
        SetShaderValue(paletteShader, skinGainLocation, profile.skin, SHADER_UNIFORM_VEC3);
        float referenceMode = 1.0f; // 新图已按冲刺统一配色，保留原色和刀光；tint仍负责受伤闪烁 // 行走是原色基准
        SetShaderValue(paletteShader, referenceModeLocation, &referenceMode, SHADER_UNIFORM_FLOAT);
        BeginShaderMode(paletteShader); // 只有这一张角色贴图使用调色，平台和背景不变
    }
    DrawTexturePro(heroTextures[animation], source,
                   {x, footY + (pose.source.y - pose.anchor.y) * clip.scale, width, height}, {0, 0}, 0, tint);
    if (paletteReady)
        EndShaderMode();
}

void PlayerVisual::Unload()
{
    for (auto& texture : heroTextures)
    {
        if (texture.id != 0)
            UnloadTexture(texture);
        texture = {};
    }
    if (paletteShader.id != 0)
        UnloadShader(paletteShader);
    paletteShader = {};
    paletteReady = false;
    clothGainLocation = leatherGainLocation = skinGainLocation = referenceModeLocation = -1;
    animationTime = 0.0f;
    locomotionPhase = 0.0f; // 释放/重新加载时也清理步态
    landingTimeLeft = 0.0f;
    motion = previousAnimation = Motion::Idle;
    animation = frame = 0;
    grounded = false;
    lookDirection = 1.0f;
    tint = WHITE;
    hitOffset = {};
    carrying = false;
}

const char* PlayerVisual::GetMotionName() const
{
    const char* names[] = {
        "Idle", "Walk",       "Run",         "Dash",         "Rise", "Fall",  "Land",
        "Dead", "AttackChop", "AttackSlash", "AttackThrust", "Hurt", "Parry", "Kick" // 调试名称与枚举顺序一致
    }; // 名称顺序必须与Motion中的顺序一致
    return names[static_cast<int>(motion)];
}

int PlayerVisual::GetFrame() const
{
    return frame;
}
int PlayerVisual::GetFrameCount() const
{
    return HeroAnimationData::GetClip(animation).count; // 先取得当前动作数据，再返回它的帧数
}

// Day09 助手代做/待学习：使用用户素材包接入5组外观，原frames.json与攻击图完整归档。
// 仅换贴图及播放；Player/Combat/Enemy/Collision规则未改，攻击动画与刀光尚未接入。
// 死亡暂用待机首帧；预览页的offsetX/offsetY不作为游戏位移，避免跳跃冲刺叠加。
// 昨日课堂知识：Load准备纹理，Update选帧，Draw显示，Unload释放；const引用只读原数据。
// 三元表达式选择真假值；static_cast<int>截小数；%循环帧号或切换黄白闪烁。

// Day09统一外观：HeroStyle按行走配色校准，HeroAnimationData按站姿校准整体大小。
// 调色器只在Draw期间影响角色；所有PNG、动作帧、脚底锚点、碰撞与位移保持原样。

// Day09修正：旧待机的肩腰/四肢与行走不一致，现已换成按行走体型重绘的slim_v2图。
// 所有已启用动作共用行走色板；攻击修订稿仍仅归档，未改变战斗逻辑。
// Day10 助手代做：按冲刺参考重绘7组图；保留原冲刺图与所有旧版备份。
// 刀光属于贴图外观，不会扩大攻击判定框；人物缩放与包含剑、刀光的截图总范围分开校准。
// HeroAnimationData记录新版截图/脚底锚点/缩放；横劈与突刺仅备好数据，尚未接入三段连击。
// referenceMode保留新版原色与浅金刀光；tint仍负责黄白受伤/无敌闪烁。

// Day10 助手修正：行走/跑步锚点按躯干，不按摆动脚；跑步使用固定地面基线保留腾空起伏。
// 走跑共用locomotionPhase，Shift切换保留左右脚阶段；速度与碰撞仍由Player处理。

// Day10修正：待机/走跑/跳跃统一躯干横向参考；跳跃按躯干相对基准定位，不追随收起的脚。

// Day11 助手代改：统一三段躯干锚点；横劈/突刺各用独立帧时长表和伤害窗口，竖劈节奏保留。

// 重做Day11最终外观复盘（2026-11-26，覆盖上方历史说明）：FreeKnight原始PNG，统一2倍。
// 玩法先更新，main再把Combat段数/时间填进快照；Visual据此选图，不在这里推进连击或扣血。
// 三段现为原第一刀4帧/第二刀6帧/下蹲4帧，各用自己的时间比例表，不能按旧8帧理解。
// C键当前用SlideFull：4张原姿势组成8播放阶段，中段交替；8阶段不是8张新绘。
// 新绘的变形冲刺和双手突刺留档但不启用，旧跨纹理Run/Dash硬拼也已撤销。
// footY与碰撞底部一致，原图每格脚底锚点80；地块顶面同样画在碰撞面。
// 死亡10帧播完保持末帧。当前关闭旧色板Shader，保留原作者颜色。
// 素材接入、锚点、死亡适配和最终滑铲均为助手代做，未算用户独立掌握。

// Day12助手接入：原_Hit.png单帧受击显示0.18秒，独立计时；原PNG不改，死亡优先，未改变控制/攻击/无敌规则。

// 重做Day12外观复盘（2026-11-29至30）：Parry由用户按提示接入，盾牌图由助手生成。
// State.parryTimeLeft从Player复制而来；显示链当前顺序Dead/Hurt/Dash/Parry/Attack。
// Motion::Parry是枚举值12，animation=11是纹理编号，两种编号通过明确映射连接。
// 12张图集用数组下标0到11；盾牌8姿势在同一张4列2行PNG内，不是8张纹理。
// (.5-剩余时间)/.04转int选帧，超过8帧后保持下标7；不循环回头、不新增收盾。
// 动作约0.32秒，逻辑有效窗0.5秒；成功不提前清时间，避免动作被立刻截断。
// 用户实际游戏截图未通过模型一致性：待机与弹反头身/腿型/风格不同；下次第一项修原图体型。
// 锚点只对齐脚底，等比缩放只改整体大小，不能修复新绘模型内部的比例差异。

// Day12模型修正补记（2026-11-30）：旧v3生成的人物体型不合格，已换成原像素重组的native_v4。
// 头身来自_Idle原图，仅整体下移2个原像素；腿部来自_CrouchTransition，不缩放或重画人体。
// 新盾牌局部采用生成结果，再匹配原角色9色；手臂沿用原图像素，单独调整关节位置。
// 图集回到120x80单格、(55,80)脚底参考、2倍显示；计时/伤害/按键规则完全沿用。
// 体型一致性已做像素和同尺寸渲染检查，最终观感仍等待用户确认。

// Day12姿势澄清补记v5（2026-11-30）：用户不接受v4拼接姿势，要求保留v3的屈膝前倾架势。
// 当前改用_ParryShield_pose_v5.png：保留批准的身体姿势和盾路径，只修模型身份/色调/像素密度。
// 头部复制原_Idle像素；身体按批准的姿势做外观修订，匹配原9色；没有再移植v4腿部。
// 格子仍为120x80、(55,80)脚底参考、2倍显示、每帧0.04秒；操作与伤害逻辑未变。
// 同屏和左右全帧检查通过后仍需用户确认模型观感，不将预览或构建当作用户验收。

void PlayerVisual::DrawCarryPose(const Rectangle& player) const
{
    const auto& clip = HeroAnimationData::GetClip(animation);
    const auto& pose = clip.frames[frame];
    float centerX = player.x + player.width / 2;
    float feetY = player.y + player.height;
    if (grounded)
        DrawEllipse(static_cast<int>(centerX), static_cast<int>(feetY), 12, 2, Fade(BLACK, .16f));
    // 原腿部逐帧继续走/跑/跳；上半身复用原Idle盔甲、头盔，双臂单独抬到头顶。
    // 没有重画整个人，也没有缩放身体比例；所有部件仍按原来的2倍像素显示。
    // 负缩放会翻转三角形绕序；只在这段双面像素部件绘制时关闭背面剔除。
    rlDrawRenderBatchActive();
    rlDisableBackfaceCulling();
    rlPushMatrix();
    rlTranslatef(centerX, feetY, 0);
    rlScalef(lookDirection < 0 ? -1.0f : 1.0f, 1, 1);
    DrawTexturePro(heroTextures[animation], {pose.source.x, 68, 120, 12}, {-110, -24, 240, 24}, {0, 0}, 0, tint);
    DrawTexturePro(heroTextures[0], {44, 54, 7, 15}, {-12, -54, 14, 30}, {7, 1}, 160, tint);
    DrawTexturePro(heroTextures[0], {44, 54, -7, 15}, {12, -54, 14, 30}, {7, 1}, 200, tint);
    DrawTexturePro(heroTextures[0], {50, 42, 14, 26}, {-10, -76, 28, 52}, {0, 0}, 0, tint);
    rlPopMatrix();
    rlDrawRenderBatchActive();
    rlEnableBackfaceCulling();
}

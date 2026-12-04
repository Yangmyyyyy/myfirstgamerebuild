#include "EnemyVisual.h"
#include "GameConfig.h" // 动画与敌人逻辑共用同一个攻击总时长
#include <algorithm>
#include <filesystem>

namespace
{
constexpr float FrameSize = 150.0f; // 原包每格150×150，透明留白也在格内。
constexpr float Scale = 2.0f; // Goblin本体约36像素高，2倍约72，与玩家接近。
constexpr float OutlineWidth = Scale; // 外描边厚度：原图1像素，随角色一起等比放大。
constexpr float HurtDuration = 0.24f; // 三张原色受击姿势，每张0.08秒。
constexpr float DeathDuration = 0.48f; // 死亡4帧，播放一次后隐藏。
constexpr float WalkFrameDuration = 0.09f;
constexpr int WalkFrameCount = 8;

void DrawBlueStar(Vector2 center)
{
    // 像素十字星用代码叠加，保留原PNG和模型；提示像素尺寸独立配置。
    constexpr float Pixel = GameConfig::WarningStarPixelSize; // 只放大提示，不改变哥布林模型
    for (int y = -6; y <= 6; ++y)
    {
        for (int x = -6; x <= 6; ++x)
        {
            const int ax = x < 0 ? -x : x;
            const int ay = y < 0 ? -y : y;
            if (!((ax <= 1 && ay <= 6) || (ay <= 1 && ax <= 6) || ax + ay <= 4))
                continue;
            Color color = {20, 65, 230, 255}; // 蓝色尖角，不用黑边和白光。
            if (ax + ay <= 3 || ((x == 0 || y == 0) && ax + ay <= 5))
                color = {35, 170, 255, 255}; // 明亮蓝色十字。
            if (ax + ay <= 1)
                color = {105, 235, 255, 255}; // 青蓝中心。
            DrawRectangleRec({center.x + (x - 0.5f) * Pixel, center.y + (y - 0.5f) * Pixel, Pixel, Pixel}, color);
        }
    }
}

} // namespace

void EnemyVisual::Load(const char* resourceDirectory)
{
    Unload();
    const auto folder = std::filesystem::path(resourceDirectory) / "enemies" / "goblin";
    const char* files[] = {
        "Idle.png", // 下标0：待机
        "Run.png", // 下标1：跑步
        "Take Hit.png", // 下标2：受击
        "Death.png", // 下标3：死亡
        "Attack.png", // 下标4：攻击；后面还有一项，所以补上逗号
        "Staggered_user_20261130.png" // 下标5：你选的12帧破防图集
    };
    for (int i = 0; i < 6; ++i) // i依次取0到5，把6张动作图集全部加载
    {
        textures[i] = LoadTexture((folder / files[i]).string().c_str());
        if (textures[i].id != 0)
            SetTextureFilter(textures[i], TEXTURE_FILTER_POINT);
    }
}
void EnemyVisual::Reset()
{
    motion = Motion::Idle; // 恢复待机动作
    animationTime = 0.0f; // 动画从头开始
    hurtTimeLeft = 0.0f; // 清除受击时间
    staggerTimeLeft = 0.0f; // 清除眩晕外观时间
    attackElapsed = 0.0f; // 清除攻击动画进度
    facingDirection = 1.0f; // 恢复初始朝右
}
void EnemyVisual::OnDamage(bool dead)
{
    if (dead)
        staggerTimeLeft = 0.0f; // 致命伤清破防；非致命伤保留真实眩晕进度
    motion = dead ? Motion::Dead : Motion::Hurt;
    animationTime = 0.0f; // 结算发生在Draw前，命中当帧就能显示首帧。
    hurtTimeLeft = dead ? 0.0f : HurtDuration;
}

void EnemyVisual::OnStaggered()
{
    motion = Motion::Staggered;
    staggerTimeLeft = GameConfig::EnemyStaggerDuration; // 命中当帧就能绘制第一张受击图
    hurtTimeLeft = 0.0f; // 普通受击计时与这次完整破防分开
    animationTime = 0.0f;
}

bool EnemyVisual::Update(float deltaTime, bool moving, bool dead, float facing, bool attacking, float timeLeft,
                         float staggerLeft) // 与头文件中的参数对应
{
    facingDirection = facing;
    staggerTimeLeft = dead ? 0.0f : staggerLeft; // 直接读取真实计时快照，不再用缩放时间重复扣一次
    attackElapsed = GameConfig::EnemyAttackDuration - timeLeft; // 出刀总时长减剩余时间，得到已经过的时间
    Motion next = Motion::Idle;
    if (dead)
        next = Motion::Dead; // 死亡优先
    else if (hurtTimeLeft > 0.0f)
        next = Motion::Hurt; // 眩晕中挨打也先短播受击
    else if (staggerLeft > 0.0f)
        next = Motion::Staggered; // 受击结束后回当前眩晕阶段，不从头眩晕
    else if (attacking)
        next = Motion::Attack; // 正在出刀，选择攻击
    else if (moving)
        next = Motion::Walk; // 其他情况再考虑走路

    if (motion != next)
    {
        motion = next;
        animationTime = 0.0f;
    }
    float previousTime = animationTime;
    animationTime += deltaTime;
    hurtTimeLeft = std::max(0.0f, hurtTimeLeft - deltaTime);

    if (motion != Motion::Walk)
        return false;
    int previousFrame = static_cast<int>(previousTime / WalkFrameDuration);
    int currentFrame = static_cast<int>(animationTime / WalkFrameDuration);
    int cycleStart = (previousFrame / WalkFrameCount) * WalkFrameCount;
    constexpr int contactFrames[] = {1, 5}; // 原图第2、6帧分别为左右脚踩实；下标从0开始
    for (int contactFrame : contactFrames)
    {
        int nextContact = cycleStart + contactFrame;
        if (nextContact <= previousFrame)
            nextContact += WalkFrameCount; // 这一步已过，检查下一轮
        if (currentFrame >= nextContact)
            return true; // 跨过落脚帧也只返回一次
    }
    return false;
}

void EnemyVisual::Draw(const Rectangle& body) const
{
    int animation = static_cast<int>(motion);
    float staggerElapsed = GameConfig::EnemyStaggerDuration - staggerTimeLeft;
    bool staggerImpact = motion == Motion::Staggered && staggerElapsed < GameConfig::StaggerImpactDuration;
    if (staggerImpact)
        animation = static_cast<int>(Motion::Hurt); // 前0.4秒使用原受击图，仍属于破防状态
    if (motion == Motion::Dead && animationTime >= DeathDuration)
        return;
    if (textures[animation].id == 0)
    {
        if (motion != Motion::Dead)
            DrawRectangleRec(body, BLUE);
        return; // 资源缺失时保留原测试方块。
    }

    int frame = 0;
    if (staggerImpact)
    {
        const int originalFrames[] = {0, 2, 3}; // 与普通受击相同，跳过原图的白色帧
        float progress = staggerElapsed / GameConfig::StaggerImpactDuration; // 现实0.4秒内完整播放三张受击
        int step = std::clamp(static_cast<int>(progress * 3.0f), 0, 2);
        frame = originalFrames[step];
    }
    else if (motion == Motion::Hurt)
    {
        // 原图第2张是纯白闪光：明确跳过，只读原色的第1、3、4张。
        const int originalFrames[] = {0, 2, 3};
        const int step = std::min(2, static_cast<int>(animationTime / 0.08f));
        frame = originalFrames[step];
    }
    else if (motion == Motion::Dead)
        frame = std::min(3, static_cast<int>(animationTime / 0.12f));
    else if (motion == Motion::Attack)
    {
        frame = std::clamp(
            static_cast<int>(attackElapsed / (GameConfig::EnemyAttackDuration / 8.0f)), // 每0.09秒前进一帧，8帧共0.72秒
            0, 7 // 帧下标限制在0到7，避免超出图片
        );
    }
    else if (motion == Motion::Staggered) // 当前选择的是破防动作
    {
        float poseDuration = GameConfig::StaggerPoseFrameDuration;
        float enterDuration = poseDuration * 4.0f; // 原图第1～4帧：受击后进入失衡
        float recoverDuration = poseDuration * 4.0f; // 原图第9～12帧：眩晕结束前起身
        float afterImpact = staggerElapsed - GameConfig::StaggerImpactDuration;
        if (afterImpact < enterDuration)
        {
            frame = std::clamp(static_cast<int>(afterImpact / poseDuration), 0, 3);
        }
        else if (staggerTimeLeft <= recoverDuration)
        {
            float recoverElapsed = recoverDuration - staggerTimeLeft;
            frame = 8 + std::clamp(static_cast<int>(recoverElapsed / poseDuration), 0, 3);
        }
        else
        {
            float loopElapsed = afterImpact - enterDuration;
            int loopFrame = static_cast<int>(loopElapsed / GameConfig::StaggerLoopFrameDuration) % 4;
            frame = 4 + loopFrame; // 只循环第5～8帧，不反复站起；计时结束才恢复行动
        }
    }
    else if (motion == Motion::Walk)
        frame = static_cast<int>(animationTime / WalkFrameDuration) % WalkFrameCount; // 绘制和落脚共用步态时间
    else
        frame = static_cast<int>(animationTime / 0.18f) % 4; // 待机4帧。

    Rectangle source = {frame * FrameSize, 0, FrameSize, FrameSize};
    const float centerX = body.x + body.width / 2.0f;
    const float footY = body.y + body.height;
    float x = centerX - 75.0f * Scale; // 固定身体参考点，不跟随武器和摆动脚左右跳。
    if (facingDirection < 0.0f)
    {
        source.width = -source.width;
        x = centerX - (FrameSize - 75.0f) * Scale;
    }
    Rectangle destination = {x, footY - 101.0f * Scale, FrameSize * Scale, FrameSize * Scale};
    // 先在周围8个方向画黑色剪影，透明部分仍透明，不会形成矩形黑框。
    // 最后原位置画原图，覆盖剪影内部，只在轮廓外留下1个原图像素宽的黑边。
    for (int offsetY = -1; offsetY <= 1; ++offsetY)
    {
        for (int offsetX = -1; offsetX <= 1; ++offsetX)
        {
            if (offsetX == 0 && offsetY == 0)
                continue; // 中心留给原色角色。
            Rectangle outline = destination;
            outline.x += offsetX * OutlineWidth;
            outline.y += offsetY * OutlineWidth;
            DrawTexturePro(textures[animation], source, outline, {0, 0}, 0, BLACK);
        }
    }
    // WHITE乘色保留原色，并非闪白；受击仍跳过素材里的白色轮廓帧。
    DrawTexturePro(textures[animation], source, destination, {0, 0}, 0, WHITE);

    if (motion == Motion::Attack && frame >= 2) // 从第3张到第8张；第1/2张不显示。
    {
        // 每帧匕首刀尖的原图坐标；最后挥刀时刀尖在角色后上方，蓝星跟随武器而非刀光。
        const Vector2 bladeTips[8] = {{0, 0},         {0, 0},         {86.5f, 71.5f}, {86.5f, 71.5f},
                                      {86.5f, 71.5f}, {90.5f, 76.5f}, {41.5f, 55.5f}, {41.5f, 55.5f}};
        Vector2 tip = bladeTips[frame];
        if (facingDirection < 0.0f)
            tip.x = FrameSize - tip.x; // 与原角色同步左右翻转。
        DrawBlueStar({destination.x + tip.x * Scale, destination.y + tip.y * Scale});
        // 这里只是视觉提示，未增加任何弹反输入、成功判定或伤害规则。
    }
}

void EnemyVisual::Unload()
{
    for (auto& texture : textures)
    {
        if (texture.id != 0)
            UnloadTexture(texture);
        texture = {};
    }
    motion = Motion::Idle;
    animationTime = hurtTimeLeft = staggerTimeLeft = 0.0f;
    facingDirection = 1.0f;
}

// 重做Day12外观复盘（助手代做）：当前为Goblin原图，描边用8邻接黑色轮廓绘制。
// 原TakeHit第2张为纯白姿势，播放0/2/3以保持原色；WHITE tint表示原图颜色，不是涂白。
// 蓝色四角星由代码叠加到匕首，从Attack第3张起显示，左右位置随朝向镜像。
// 蓝光约出刀0.18秒出现，伤害约0.54秒开始，当前提前约0.36秒；不是0.5秒蓝光预警。
// AttackDuration在GameConfig集中配置为0.72秒，8帧同步按此推进；原Attack.png未被画蓝星覆盖。

void EnemyVisual::DrawHorizontal(const Rectangle& body) const
{
    int animation = staggerTimeLeft > 0.0f ? 5 : 0; // 飞行中眩晕结束，就不再显示星星
    if (textures[animation].id == 0)
        return;
    int frame = (animation == 5 ? 4 : 0) + static_cast<int>(animationTime / GameConfig::StaggerLoopFrameDuration) % 4;
    Rectangle source = {frame * FrameSize, 0, FrameSize, FrameSize};
    if (facingDirection < 0)
        source.width = -source.width;
    // 围绕身体中心旋转，不围绕150像素透明画布的左上角旋转。
    Rectangle destination = {body.x + body.width / 2, body.y + body.height / 2, FrameSize * Scale, FrameSize * Scale};
    Vector2 origin = {75 * Scale, 83 * Scale};
    for (int y = -1; y <= 1; ++y)
        for (int x = -1; x <= 1; ++x)
        {
            if (x == 0 && y == 0)
                continue;
            Rectangle outline = destination;
            outline.x += x * Scale;
            outline.y += y * Scale;
            DrawTexturePro(textures[animation], source, outline, origin, 90.0f, BLACK);
        }
    DrawTexturePro(textures[animation], source, destination, origin, 90.0f, WHITE);
}

#include "raylib.h"
#include "GameTime.h"
#include "Enemy.h"
#include "Player.h"
#include "Combat.h"
#include "World.h"
#include <cassert>
#include <cmath>
#include <cstdio>
#include <cstdarg>
#include <cstring>

const char* resources = "C:/Users/yang9/source/repos/myfirstgamerebuild/myfirstgamerebuild/resources";
static int successCount = 0;
static void Log(int, const char* format, va_list args)
{
    char line[2048]; vsnprintf(line, sizeof(line), format, args);
    if (strstr(line, "PARRY SUCCESS")) ++successCount;
    if (strstr(line, "Failed") || strstr(line, "failed")) puts(line);
}

// 真实输入与Combat接触结算：音效事件不是每帧的状态，重复Resolve不能重复发出。
static void CheckCombatContact()
{
    World world; Enemy enemy; Player player; Combat combat;
    bool contacted = false;
    for (int n = 0; n < 1500; ++n)
    {
        const float dt = 1.0f / 120.0f;
        enemy.Update(dt, world, player.GetBounds(), dt);
        PlayerInput input; input.left = player.GetBounds().x > 320.0f;
        player.Update(dt, input, world, combat, enemy);
        if (!enemy.IsAttackActive() || !CheckCollisionRecs(enemy.GetAttackBox(), player.GetBounds())) continue;
        PlayerInput parry; parry.parryPressed = true;
        player.Update(0.0f, parry, world, combat, enemy);
        int before = successCount;
        combat.ResolveEnemyAttack(player, enemy);
        assert(player.GetHealth() == 100 && enemy.GetHealth() == 100);
        assert(successCount == before + 1 && enemy.HasHitPlayer());
        assert(!enemy.IsAttackActive());
        assert(std::fabs(enemy.GetStaggerImpactTimeLeft() - 0.4f) < 0.0001f);
        assert(enemy.ConsumeStaggerStarted());
        for (int j = 0; j < 10; ++j)
        {
            combat.ResolveEnemyAttack(player, enemy);
            assert(!enemy.ConsumeStaggerStarted());
        }
        assert(successCount == before + 1);
        contacted = true; break;
    }
    assert(contacted);
}

static void CheckClocks(int fps)
{
    World world; Enemy enemy;
    const float dt = 1.0f / fps;
    Rectangle target = { 450, 510, 40, 40 };
    for (int i = 0; i < fps; ++i) enemy.Update(dt, world, target, dt); // 先落地并进入追击
    enemy.OnParried(); assert(enemy.ConsumeStaggerStarted());
    Rectangle before = enemy.GetBounds();
    target.x = before.x + 200;
    float real = 0.0f, game = 0.0f, slow = 0.0f;
    bool resumed = false;
    for (int i = 0; i < fps * 3; ++i)
    {
        float left = enemy.GetStaggerImpactTimeLeft();
        float scaled = GameTime::GetDeltaTime(dt, left);
        assert(scaled >= dt * 0.7f - 0.00001f && scaled <= dt + 0.00001f);
        if (i < fps * 2) { game += scaled; slow += std::min(dt, left); }
        enemy.Update(scaled, world, target, dt);
        real += dt;
        if (i == fps / 5) // 受击不会延长破防，也不能重复触发事件。
        {
            enemy.TakeDamage(1);
            enemy.OnParried();
            assert(!enemy.ConsumeStaggerStarted());
        }
        if (real < 2.0f - dt * 0.25f)
        {
            assert(std::fabs(enemy.GetBounds().x - before.x) < 0.001f);
            assert(!enemy.IsAttackActive());
        }
        if (std::fabs(enemy.GetBounds().x - before.x) > 0.001f)
        {
            assert(real >= 2.0f - dt * 1.1f && real <= 2.0f + dt * 2.1f);
            resumed = true;
            if (i >= fps * 2 - 1) break;
        }
    }
    assert(resumed);
    assert(std::fabs(slow - 0.4f) < 0.0001f);
    assert(std::fabs(game - 1.88f) < 0.001f); // 现实2秒=0.4*.7+1.6游戏秒
    enemy.OnParried(); assert(enemy.ConsumeStaggerStarted()); // 到期恢复满韧性，可再次破防
    enemy.TakeDamage(1000);
    assert(enemy.GetStaggerImpactTimeLeft() == 0 && !enemy.ConsumeStaggerStarted());
    enemy.OnParried(); assert(!enemy.ConsumeStaggerStarted());
    printf("PASS clocks %d FPS: slow %.4f real seconds, 2s -> %.4f game seconds, AI resumes %.4f\n", fps, slow, game, real);
}

static void DrawReference(Texture2D texture, int frame, float facing, Rectangle body)
{
    Rectangle src = { frame * 150.0f, 0, 150, 150 };
    if (facing < 0) src.width = -150;
    Rectangle dst = { body.x + body.width / 2 - 150, body.y + body.height - 202, 300, 300 };
    for (int y = -1; y <= 1; ++y) for (int x = -1; x <= 1; ++x)
    {
        if (!x && !y) continue;
        Rectangle outline = dst; outline.x += x * 2; outline.y += y * 2;
        DrawTexturePro(texture, src, outline, {0,0}, 0, BLACK);
    }
    DrawTexturePro(texture, src, dst, {0,0}, 0, WHITE);
}

static void CheckPhases()
{
    EnemyVisual visual; visual.Load(resources);
    Texture2D hit = LoadTexture(TextFormat("%s/enemies/goblin/Take Hit.png", resources));
    Texture2D stagger = LoadTexture(TextFormat("%s/enemies/goblin/Staggered_user_20261130.png", resources));
    struct Sample { float elapsed; int texture; int frame; };
    const Sample samples[] = {
        {0,0,0}, {.15f,0,2}, {.30f,0,3}, {.41f,1,0}, {.48f,1,1}, {.54f,1,2}, {.60f,1,3},
        {.66f,1,4}, {.76f,1,5}, {.86f,1,6}, {.96f,1,7}, {1.06f,1,4},
        {1.78f,1,8}, {1.84f,1,9}, {1.90f,1,10}, {1.98f,1,11}
    };
    RenderTexture2D actual = LoadRenderTexture(160,150), expected = LoadRenderTexture(160,150);
    RenderTexture2D sheet = LoadRenderTexture(1280,360);
    BeginTextureMode(sheet); ClearBackground({42,52,58,255}); EndTextureMode();
    Rectangle body = {60,90,40,40};
    for (int side = 0; side < 2; ++side) for (int i = 0; i < 16; ++i)
    {
        float facing = side ? -1.0f : 1.0f;
        visual.OnStaggered();
        visual.Update(0.0f, false, false, facing, false, 0, 2.0f - samples[i].elapsed);
        visual.OnDamage(false); // 普通命中不应覆盖或重启当前阶段。
        BeginTextureMode(actual); ClearBackground({42,52,58,255}); visual.Draw(body); EndTextureMode();
        BeginTextureMode(expected); ClearBackground({42,52,58,255});
        DrawReference(samples[i].texture ? stagger : hit, samples[i].frame, facing, body);
        EndTextureMode();
        Image a = LoadImageFromTexture(actual.texture), b = LoadImageFromTexture(expected.texture);
        assert(a.width == b.width && a.height == b.height);
        Color* aa = LoadImageColors(a); Color* bb = LoadImageColors(b);
        assert(memcmp(aa, bb, a.width * a.height * sizeof(Color)) == 0);
        UnloadImageColors(aa); UnloadImageColors(bb); UnloadImage(a); UnloadImage(b);
        int col = i / 2, row = i % 2;
        // 选8个阶段，每个方向一行；其余阶段仍已逐像素验证。
        if (i % 2 == 0)
        {
            BeginTextureMode(sheet);
            DrawTextureRec(actual.texture, {0,0,160,-150}, {col*160.0f,side*180.0f}, WHITE);
            DrawText(TextFormat("%.2fs %s%d", samples[i].elapsed, samples[i].texture ? "S" : "H", samples[i].frame+1), col*160+5, side*180+155, 16, WHITE);
            EndTextureMode();
        }
    }
    visual.OnDamage(true);
    BeginTextureMode(actual); ClearBackground(BLACK); visual.Draw(body); EndTextureMode();
    Image image = LoadImageFromTexture(sheet.texture); ImageFlipVertical(&image);
    ExportImage(image, "C:/Users/yang9/source/repos/MyFirstGame/outputs/day13-stagger-feedback/phase-check.png");
    UnloadImage(image); UnloadRenderTexture(sheet); UnloadRenderTexture(actual); UnloadRenderTexture(expected);
    UnloadTexture(hit); UnloadTexture(stagger); visual.Unload();
    puts("PASS: 16 phase samples x 2 directions match exact source frames including no-white hurt and recovery; nonfatal hit preserves phase.");
}

int main()
{
    SetTraceLogCallback(Log);
    SetConfigFlags(FLAG_WINDOW_HIDDEN);
    InitWindow(1280,360,"Stagger feedback verification");
    CheckCombatContact(); CheckClocks(30); CheckClocks(60); CheckClocks(120);
    assert(std::fabs(GameTime::GetDeltaTime(.1f,.03f)-.091f) < .00001f); // 跨慢动作结束点
    assert(GameTime::GetDeltaTime(.1f,0) == .1f);
    CheckPhases();
    Wave wave = LoadWave(TextFormat("%s/audio/parry.ogg",resources));
    assert(IsWaveValid(wave) && wave.frameCount > 0);
    printf("PASS audio decode: %u frames, %u Hz, %u channels, %.3f seconds\n",wave.frameCount,wave.sampleRate,wave.channels,static_cast<float>(wave.frameCount)/wave.sampleRate);
    UnloadWave(wave);
    InitAudioDevice();
    if (IsAudioDeviceReady())
    {
        Sound sound=LoadSound(TextFormat("%s/audio/parry.ogg",resources));
        assert(IsSoundValid(sound)); PlaySound(sound);
        SetTargetFPS(60);
        for(int i=0;i<12;++i){BeginDrawing();ClearBackground(BLACK);EndDrawing();}
        UnloadSound(sound); CloseAudioDevice();
        puts("PASS: audio device initialized, sound loaded, playback requested once and cleaned up.");
    }
    else puts("Audio device unavailable: decode passed; actual playback needs user check.");
    CloseWindow(); puts("PASS: stagger feedback verification complete.");
}

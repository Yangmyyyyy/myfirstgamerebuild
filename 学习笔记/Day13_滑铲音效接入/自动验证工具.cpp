#include "raylib.h"
#include "C:/Users/yang9/source/repos/myfirstgamerebuild/myfirstgamerebuild/Player.h"
#include "C:/Users/yang9/source/repos/myfirstgamerebuild/myfirstgamerebuild/World.h"
#include "C:/Users/yang9/source/repos/myfirstgamerebuild/myfirstgamerebuild/Enemy.h"
#include "C:/Users/yang9/source/repos/myfirstgamerebuild/myfirstgamerebuild/Combat.h"
#include "C:/Users/yang9/source/repos/myfirstgamerebuild/myfirstgamerebuild/GameAudio.h"
#include <cassert>
#include <cstring>
#include <cstdio>
static Sound loadedSlide = {};
static int slideLoads = 0, slidePlays = 0, slideUnloads = 0;
static Sound TrackLoad(const char* path)
{
    Sound sound = LoadSound(path);
    assert(IsSoundValid(sound));
    if (strstr(path,"slide_dirt.wav"))
    {
        loadedSlide = sound; ++slideLoads;
        float duration = float(sound.frameCount) / sound.stream.sampleRate;
        assert(duration > .459f && duration < .461f);
    }
    return sound;
}
static void TrackPlay(Sound sound)
{
    if (sound.stream.buffer == loadedSlide.stream.buffer) ++slidePlays;
    PlaySound(sound);
}
static void TrackUnload(Sound sound)
{
    if (sound.stream.buffer == loadedSlide.stream.buffer) ++slideUnloads;
    UnloadSound(sound);
}
#define LoadSound TrackLoad
#define PlaySound TrackPlay
#define UnloadSound TrackUnload
#include "C:/Users/yang9/source/repos/myfirstgamerebuild/myfirstgamerebuild/GameAudio.cpp"
#undef LoadSound
#undef PlaySound
#undef UnloadSound

int main()
{
    SetTraceLogLevel(LOG_WARNING);
    InitAudioDevice();
    assert(IsAudioDeviceReady());
    GameAudio audio;
    audio.Load("C:/Users/yang9/source/repos/myfirstgamerebuild/myfirstgamerebuild/resources");
    assert(slideLoads == 1);
    World world;
    world.SetLevel(LevelId::Tutorial);
    Player player;
    Combat combat;
    Enemy enemy;
    auto tick = [&](PlayerInput input = {})
    {
        player.Update(1.0f/60.0f,input,world,combat,enemy);
        if (player.ConsumeDashStarted()) audio.PlaySlide();
        assert(!player.ConsumeDashStarted()); // 同一次发动第二次取通知必须为false
    };
    PlayerInput dash = {}; dash.dashPressed = true;
    player.Reset({100,510});
    tick(); assert(slidePlays == 0);
    tick(dash); assert(slidePlays == 1);
    for (int i=0; i<25; ++i) tick(dash); // 冷却期反复按也不响，滑铲持续帧不重播
    assert(slidePlays == 1);
    for (int i=0; i<30; ++i) tick();
    tick(dash); assert(slidePlays == 2); // 冷却恢复后再次成功才响
    player.Reset({100,510});
    player.TakeDamage(GameConfig::PlayerMaxHealth);
    tick(dash); assert(slidePlays == 2); // 死亡不发动
    player.Reset({100,100});
    tick(dash); assert(slidePlays == 3); // 保留原本允许空中发动的规则

    world.SetLevel(LevelId::Main);
    player.Reset({160,400}); // 右侧就是平台侧面，发动同帧撞墙后持续时间归零
    tick(dash);
    assert(player.GetDashTimeLeft() == 0.0f);
    assert(slidePlays == 4); // 播放依据成功事件，不依赖撞墙后的剩余时间
    tick(); assert(slidePlays == 4);
    player.Reset({100,100});
    player.Update(1.0f/60.0f,dash,world,combat,enemy);
    player.Reset(); assert(!player.ConsumeDashStarted()); // 重开清理未取走的事件
    player.Update(1.0f/60.0f,dash,world,combat,enemy);
    player.RespawnAt({100,100}); assert(!player.ConsumeDashStarted());

    audio.Unload(); assert(slideUnloads == 1);
    audio.Unload(); assert(slideUnloads == 1); // 重复释放不重复销毁句柄
    audio.Load("C:/Users/yang9/source/repos/myfirstgamerebuild/myfirstgamerebuild/resources");
    assert(slideLoads == 2);
    audio.PlaySlide(); assert(slidePlays == 5);
    audio.Unload(); assert(slideUnloads == 2);
    CloseAudioDevice();
    puts("PASS: real slide decode/play/unload; once per success; cooldown/death; air/wall; reset/respawn.");
}

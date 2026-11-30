#include "raylib.h"
#include "C:/Users/yang9/source/repos/myfirstgamerebuild/myfirstgamerebuild/Player.h"
#include "C:/Users/yang9/source/repos/myfirstgamerebuild/myfirstgamerebuild/Enemy.h"
#include "C:/Users/yang9/source/repos/myfirstgamerebuild/myfirstgamerebuild/Combat.h"
#include "C:/Users/yang9/source/repos/myfirstgamerebuild/myfirstgamerebuild/TitleScreen.h"
#include "C:/Users/yang9/source/repos/myfirstgamerebuild/myfirstgamerebuild/Hud.h"
#include <cassert>
#include <cstdio>
#include <cstdarg>

static int scenario=0,loops=0,draws=0,resets=0,secondResetAt=0,warnings=0;
static void CaptureLog(int level,const char* format,va_list args)
{
    if(level>=LOG_WARNING){char buffer[2048];vsnprintf(buffer,sizeof(buffer),format,args);puts(buffer);++warnings;}
}
// 只在测试里让首次进入游戏的玩家死亡，不修改正式Player或战斗逻辑。
struct TestPlayer : Player
{
    void Reset()
    {
        Player::Reset(); ++resets;
        if(resets==1) TakeDamage(1000);
        if(resets==2) secondResetAt=loops;
    }
};

// raylib官方AutomationEventType：1/2键抬起/按下，5/6鼠标抬起/按下，7鼠标位置。
static void Event(unsigned type,int a,int b=0)
{
    AutomationEvent event={};event.type=type;event.params[0]=a;event.params[1]=b;
    PlayAutomationEvent(event);
}
static void TestInitWindow(int width,int height,const char* title)
{
    SetConfigFlags(FLAG_WINDOW_HIDDEN); InitWindow(width,height,title);
}
static bool TestWindowShouldClose()
{
    ++loops;
    assert(loops<16); // 意外未退出或主循环卡住会明确失败，不无限运行。
    if(loops==1) Event(2,KEY_ENTER); // 从标题开始，首次Reset由测试置为死亡
    if(loops==2) Event(1,KEY_ENTER);
    if(scenario==0)
    {
        if(loops==3){Event(7,500,410);Event(6,MOUSE_BUTTON_LEFT);} // 同时覆盖失败返回标题与标题退出的位置
        if(loops>=4 && loops<=8) Event(6,MOUSE_BUTTON_LEFT); // 持续按住，同一次按下不能再次触发
        if(loops==9) Event(5,MOUSE_BUTTON_LEFT);
        if(loops==10) Event(6,MOUSE_BUTTON_LEFT); // 松开后新的点击，才允许退出
        return loops>12;
    }
    if(loops==3) Event(2,KEY_DOWN); // 选中失败菜单第二项
    if(loops==4) Event(1,KEY_DOWN);
    if(loops>=5 && loops<=8) Event(2,KEY_ENTER); // 返回标题并持续按住，不应自动开始
    if(loops==9) Event(1,KEY_ENTER);
    if(loops==10) Event(2,KEY_ENTER); // 新的按下才开始第二局
    if(loops==11) Event(1,KEY_ENTER);
    return loops>12;
}
static void TestEndDrawing()
{
    EndDrawing(); ++draws; // 必须执行真实EndDrawing，由raylib推进前后输入状态
    if(scenario==0 && loops==3)
    {
        assert(!IsMouseButtonPressed(MOUSE_BUTTON_LEFT));
        TakeScreenshot("C:/Users/yang9/source/repos/MyFirstGame/outputs/title-screen/returned-title-click-fix.png");
    }
}

#define Player TestPlayer
#define main ActualGameMain
#define InitWindow TestInitWindow
#define WindowShouldClose TestWindowShouldClose
#define EndDrawing TestEndDrawing
#include "C:/Users/yang9/source/repos/myfirstgamerebuild/myfirstgamerebuild/main.cpp"
#undef Player
#undef main
#undef InitWindow
#undef WindowShouldClose
#undef EndDrawing

int main()
{
    SetTraceLogCallback(CaptureLog);
    assert(ActualGameMain()==0);
    assert(loops==10 && draws==10 && resets==1 && warnings==0);
    puts("PASS: one mouse click returns to title, held click stays open, new click after release quits; every loop reached actual EndDrawing.");
    scenario=1;loops=draws=resets=secondResetAt=warnings=0;
    assert(ActualGameMain()==0);
    assert(draws==12 && resets==2 && secondResetAt==10 && warnings==0);
    puts("PASS: held Enter returns to title without automatic restart; release and new press starts next game.");
}

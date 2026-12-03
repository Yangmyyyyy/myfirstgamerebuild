#include "Game.h"

int main()
{
    Game game; // 创建管理整局流程的对象，资源在Run内部加载。
    return game.Run(); // 调用Run，并把它的退出码返回给操作系统。
}

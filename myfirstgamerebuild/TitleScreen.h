#pragma once
#include "raylib.h"
#include "KeyPrompts.h"

// 单独保存标题界面输入，方便检查菜单，不混入玩家的战斗按键。
struct TitleInput
{
    bool up = false;
    bool down = false;
    bool confirm = false;
    bool back = false;
    bool pointerMoved = false;
    bool pointerPressed = false;
    Vector2 pointer = { -1, -1 };
};
TitleInput ReadTitleInput();
enum class TitleAction { None, Start, Quit };

class TitleScreen
{
public:
    TitleScreen() = default;
    TitleScreen(const TitleScreen&) = delete;
    TitleScreen& operator=(const TitleScreen&) = delete;
    void Load(const char* resourceDirectory); // 窗口创建后加载一次，包含可分发的日文字体
    void Unload(); // 关闭窗口前释放，避免纹理和字体泄漏
    TitleAction Update(float deltaTime, const TitleInput& input);
    void Draw() const;
    void DrawDefeatMenu(int selectedOption) const; // 绘制失败菜单，参数表示当前选中哪一项
    Rectangle GetDefeatButtonBounds(int index) const; // 根据选项编号，返回对应按钮的矩形范围
    const Font& GetFont() const { return font; } // 游戏HUD复用同一份日文字体
    const KeyPrompts& GetKeyPrompts() const { return keyPrompts; } // 与地图/开场共享同一份按键图集
    int GetSelectedButton() const { return selected; }
    bool IsShowingCredits() const { return showingCredits; }
    int GetRunnerFrame() const; // 只查询原地跑步的当前帧，不移动游戏玩家

private:
    Rectangle ButtonBounds(int index) const;
    void DrawPanel(Rectangle bounds) const;
    void DrawButton(Rectangle bounds, const char* label, bool selected) const;
    void DrawCentered(const char* text, Rectangle bounds, float size, Color color) const;
    KeyPrompts keyPrompts;
    Texture2D background = {};
    Texture2D panel = {};
    Texture2D button = {};
    Texture2D runner = {};
    Font font = {};
    int selected = 0;
    float runTime = 0.0f;
    bool showingCredits = false;
};

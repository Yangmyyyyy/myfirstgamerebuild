#pragma once
class TitleScreen;
struct TitleInput;
enum class PauseAction { None, Resume, ReturnTitle };

// 只管理暂停确认选项；是否停止游戏更新由main统一决定。
class PauseMenu
{
public:
    void Open() { open = true; selected = 1; } // 默认“否”，避免误操作退出关卡。
    void Close() { open = false; selected = 1; }
    bool IsOpen() const { return open; }
    int GetSelected() const { return selected; }
    PauseAction Update(const TitleInput& input, const TitleScreen& ui);
    void Draw(const TitleScreen& ui) const;
private:
    bool open = false;
    int selected = 1;
};

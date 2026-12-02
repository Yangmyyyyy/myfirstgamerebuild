#pragma once
#include "raylib.h"
#include <string_view>

// 显示“按键图标＋日文说明”，不读取按键、不改变角色动作。
class KeyPrompts
{
public:
    KeyPrompts() = default;
    KeyPrompts(const KeyPrompts&) = delete;
    KeyPrompts& operator=(const KeyPrompts&) = delete;
    void Load(const char* resourceDirectory);
    void Unload();
    bool IsReady() const { return atlas.id != 0; }
    Vector2 Measure(const Font& font, const char* text, float size) const;
    void Draw(const Font& font, const char* text, Vector2 position, float size,
        Color color, bool outline = false) const;
    void DrawCentered(const Font& font, const char* text, Vector2 topCenter, float size,
        Color color, bool outline = false) const;
private:
    bool GetSource(std::string_view key, Rectangle& source) const;
    Vector2 Layout(const Font& font, const char* text, Vector2 position, float size,
        Color color, bool draw, bool outline) const;
    Texture2D atlas = {}; // TitleScreen载入/释放一张图集，其他界面只读共享。
};

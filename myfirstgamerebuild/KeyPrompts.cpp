#include "KeyPrompts.h"
#include <algorithm>
#include <cmath>
#include <filesystem>
#include <string>

void KeyPrompts::Load(const char* resourceDirectory)
{
    Unload();
    auto path = std::filesystem::path(resourceDirectory) / "ui" / "keyboard" / "kb_light_all.png";
    if (!std::filesystem::exists(path)) return; // 缺素材时显示按键名称，操作仍能使用。
    atlas = LoadTexture(path.string().c_str());
    if (atlas.id != 0) SetTextureFilter(atlas, TEXTURE_FILTER_POINT);
}
void KeyPrompts::Unload()
{
    if (atlas.id != 0) UnloadTexture(atlas);
    atlas = {};
}
bool KeyPrompts::GetSource(std::string_view key, Rectangle& source) const
{
    // 用户原图按16×16分格；每组第2列是浅色描边款，统一使用同一款式。
    int column = 1, row = -1;
    if (key.size() == 1 && key[0] >= 'A' && key[0] <= 'Z') row = key[0] - 'A';
    else if (key.size() == 1 && key[0] >= '0' && key[0] <= '9')
    {
        column = 5;
        row = key[0] == '0' ? 21 : 12 + key[0] - '1';
    }
    else if (key == "F2" || key == "F3") { column = 5; row = key == "F2" ? 1 : 2; }
    else if (key == "Esc") { column = 9; row = 0; }
    else if (key == "Shift") { column = 9; row = 5; }
    else if (key == "Space") { column = 9; row = 8; }
    else if (key == "Enter") { column = 9; row = 25; }
    else if (key == "Up") { column = 13; row = 12; }
    else if (key == "Down") { column = 13; row = 14; }
    if (row < 0) return false;
    source = {column * 16.0f, row * 16.0f, 16, 16};
    return true;
}
Vector2 KeyPrompts::Layout(const Font& font, const char* text, Vector2 position,
    float size, Color color, bool draw, bool outline) const
{
    float iconScale = std::max(1.0f, std::round(size / 24.0f)) * 2.0f;
    float iconSize = 16.0f * iconScale; // 24点文字配2倍图标，48点配4倍，避免模糊拉伸。
    float height = std::max(size, iconSize), width = 0.0f;
    const Vector2 offsets[] = {{-2,0},{2,0},{0,-2},{0,2}};
    auto textRun = [&](std::string_view run)
    {
        if (run.empty()) return;
        std::string value(run); // 给raylib提供以\0结束的完整UTF-8文字。
        Vector2 at = {std::round(position.x + width), std::round(position.y + (height-size)/2)};
        if (draw)
        {
            if (outline)
                for (Vector2 offset : offsets)
                    DrawTextEx(font,value.c_str(),{at.x+offset.x,at.y+offset.y},size,0,{35,31,28,255});
            DrawTextEx(font,value.c_str(),at,size,0,color);
        }
        width += MeasureTextEx(font,value.c_str(),size,0).x;
    };
    std::string_view line(text);
    size_t cursor = 0;
    while (cursor < line.size())
    {
        size_t open = line.find('{',cursor);
        if (open == std::string_view::npos) { textRun(line.substr(cursor)); break; }
        textRun(line.substr(cursor,open-cursor));
        size_t close = line.find('}',open+1);
        if (close == std::string_view::npos) { textRun(line.substr(open)); break; }
        std::string_view key = line.substr(open+1,close-open-1);
        Rectangle source = {};
        if (GetSource(key,source))
        {
            if (atlas.id != 0)
            {
                if (draw)
                    DrawTexturePro(atlas,source,{std::round(position.x+width),std::round(position.y),iconSize,iconSize},{0,0},0,WHITE);
                width += iconSize;
            }
            else textRun(key); // 未打包原图时保留A、Space等文字，不把提示吞掉。
        }
        else textRun(line.substr(open,close-open+1));
        cursor = close + 1;
    }
    return {width,height}; // Measure和Draw共用同一排版，居中时不会忽略图标宽度。
}
Vector2 KeyPrompts::Measure(const Font& font, const char* text, float size) const
{
    return Layout(font,text,{0,0},size,WHITE,false,false);
}
void KeyPrompts::Draw(const Font& font, const char* text, Vector2 position, float size,
    Color color, bool outline) const
{
    Layout(font,text,position,size,color,true,outline);
}
void KeyPrompts::DrawCentered(const Font& font, const char* text, Vector2 topCenter,
    float size, Color color, bool outline) const
{
    float width = Measure(font,text,size).x;
    Draw(font,text,{std::round(topCenter.x-width/2),topCenter.y},size,color,outline);
}

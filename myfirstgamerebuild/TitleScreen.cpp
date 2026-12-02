#include "TitleScreen.h"
#include "GameConfig.h"
#include "GameText.h"
#include "HeroAnimationData.h"
#include <algorithm>
#include <cmath>
#include <filesystem>
#include <vector>

namespace
{
    constexpr Color Ink = { 39, 43, 70, 255 };
    constexpr Rectangle CreditsView = {192,178,608,250}; // 正文裁切区，滚动文字不能盖住标题/按钮
    constexpr Rectangle CreditsBack = {372,486,256,56}; // 绘制和鼠标点击共用同一矩形
    constexpr float CreditsLineHeight = 28.0f;
    float MaxCreditsScroll()
    {
        constexpr int count = sizeof(GameText::CreditsLines) / sizeof(GameText::CreditsLines[0]);
        return std::max(0.0f,count * CreditsLineHeight - CreditsView.height);
    }
    // 用户提供的背景是带外框的截图；绘制时只取内部草原，原PNG原样保留。
    constexpr Rectangle MeadowSource = { 55, 180, 2701, 1518 };
    Texture2D LoadPixelTexture(const std::filesystem::path& path, int scale = 1)
    {
        Image image = LoadImage(path.string().c_str());
        if (!IsImageValid(image)) return {};
        if (scale > 1) ImageResizeNN(&image, image.width * scale, image.height * scale);
        Texture2D texture = LoadTextureFromImage(image);
        UnloadImage(image);
        SetTextureFilter(texture, TEXTURE_FILTER_POINT);
        return texture;
    }
}

TitleInput ReadTitleInput()
{
    TitleInput input;
    input.up = IsKeyPressed(KEY_UP) || IsKeyPressed(KEY_W);
    input.down = IsKeyPressed(KEY_DOWN) || IsKeyPressed(KEY_S);
    input.confirm = IsKeyPressed(KEY_ENTER);
    input.back = IsKeyPressed(KEY_ESCAPE);
    input.scroll = GetMouseWheelMove();
    Vector2 movement = GetMouseDelta();
    input.pointerMoved = movement.x != 0 || movement.y != 0;
    input.pointerPressed = IsMouseButtonPressed(MOUSE_BUTTON_LEFT);
    input.pointer = GetMousePosition();
    return input;
}

void TitleScreen::Load(const char* resourceDirectory)
{
    Unload();
    const auto folder = std::filesystem::path(resourceDirectory);
    keyPrompts.Load(resourceDirectory); // 先载入，所有界面只读取，不每帧重载
    background = LoadPixelTexture(folder / "title" / "meadow_reference.png");
    panel = LoadPixelTexture(folder / "title" / "20240707dragon9SlicesC.png", 2);
    button = LoadPixelTexture(folder / "title" / "20240707dragonHeaderB.png", 2);
    runner = LoadPixelTexture(folder / "hero" / HeroAnimationData::Clips[2].file);

    std::vector<int> glyphs;
    for (int code = 32; code <= 126; ++code) glyphs.push_back(code);
    auto addText = [&glyphs](const char* text)
    {
        int count = 0;
        int* codes = LoadCodepoints(text, &count);
        for (int i = 0; i < count; ++i)
            if (std::find(glyphs.begin(), glyphs.end(), codes[i]) == glyphs.end()) glyphs.push_back(codes[i]);
        UnloadCodepoints(codes);
    };
    for (const char* text : { GameText::Title, GameText::Start, GameText::Credits, GameText::Quit,
        GameText::Back, GameText::PauseQuestion, GameText::Yes, GameText::No, GameText::MenuHelp, GameText::CreditsTitle, GameText::CreditsHelp, GameText::Defeat, GameText::Restart,
        GameText::Health, GameText::EnemyHealth, GameText::Attacking, GameText::Controls, GameText::Debug }) addText(text);
    for (const char* text : { GameText::Retry, GameText::ReturnTitle, GameText::TutorialName,
        GameText::TutorialMove, GameText::TutorialJump, GameText::TutorialDash,
        GameText::TutorialCombat, GameText::TutorialExit }) addText(text); // 新提示的日文字形也需要预先载入
    for(const char* text:{GameText::IntroKickTitle,GameText::IntroKickHint,GameText::IntroMenuHint})addText(text); // 开场新日文字形也要载入
    for (const char* text : GameText::WorldGuideLines) addText(text); // 地图提示的新日文字形也一并打进字体
    for (const char* text : GameText::CreditsLines) addText(text);
    for (const char* text : {GameText::BossMissingAssets,GameText::BossHealthDebug,GameText::BossArenaEntrance}) addText(text);
    for (const char* text : GameText::MotionNames) addText(text);
    // FONT_BITMAP直接生成不带灰色抗锯齿边缘的字形，放大后笔画清楚，不把小号灰边一起放大。
    int dataSize = 0;
    unsigned char* fontData = LoadFileData((folder / "fonts" / "DotGothic16-Regular.ttf").string().c_str(), &dataSize);
    if (fontData != nullptr)
    {
        font.baseSize = 24; // 24点能容纳完整日文字形；使用24/48/72点整数倍绘制
        font.glyphPadding = 1;
        font.glyphs = LoadFontData(fontData, dataSize, font.baseSize, glyphs.data(),
            static_cast<int>(glyphs.size()), FONT_BITMAP, &font.glyphCount);
        UnloadFileData(fontData); // 字形已读取，释放原字体文件的临时数据
        if (font.glyphs != nullptr && font.glyphCount > 0)
        {
            Image atlas = GenImageFontAtlas(font.glyphs, &font.recs, font.glyphCount,
                font.baseSize, font.glyphPadding, 0);
            font.texture = LoadTextureFromImage(atlas);
            UnloadImage(atlas);
            SetTextureFilter(font.texture, TEXTURE_FILTER_POINT); // 最近邻取样，禁止把相邻像素混成模糊边缘
        }
    }
    if (!IsFontValid(font)) font = GetFontDefault(); // 资源缺失时保留可运行的文字回退

    selected = 0;
    showingCredits = false;
    runTime = 0.0f;
}

Rectangle TitleScreen::ButtonBounds(int index) const
{
    return { (GameConfig::ScreenWidth - 256.0f) / 2, 218.0f + index * 80.0f, 256, 64 };
}

TitleAction TitleScreen::Update(float deltaTime, const TitleInput& input)
{
    runTime = std::fmod(runTime + deltaTime, GameConfig::RunAnimationCycle); // 只换跑步帧，位置固定
    if (showingCredits)
    {
        float movement = -input.scroll * 56.0f; // 滚轮向下时，正文向上移动
        if (input.down) movement += CreditsLineHeight;
        if (input.up) movement -= CreditsLineHeight;
        creditsScroll = std::clamp(creditsScroll + movement,0.0f,MaxCreditsScroll());
        if (input.back || input.confirm || (input.pointerPressed && CheckCollisionPointRec(input.pointer, CreditsBack)))
            showingCredits = false;
        return TitleAction::None; // 返回说明页不同时发动开始/退出
    }
    if (input.up) selected = (selected + 2) % 3;
    if (input.down) selected = (selected + 1) % 3;
    bool clicked = false;
    if (input.pointerMoved || input.pointerPressed)
    {
        for (int i = 0; i < 3; ++i)
        {
            if (!CheckCollisionPointRec(input.pointer, ButtonBounds(i))) continue;
            selected = i;
            clicked = input.pointerPressed;
        }
    }
    if (!input.confirm && !clicked) return TitleAction::None;
    if (selected == 0) return TitleAction::Start;
    if (selected == 1) { showingCredits = true; creditsScroll = 0.0f; return TitleAction::None; }
    return TitleAction::Quit;
}

int TitleScreen::GetRunnerFrame() const
{
    const auto& clip = HeroAnimationData::Clips[2];
    return std::clamp(static_cast<int>(runTime / GameConfig::RunAnimationCycle * clip.count), 0, clip.count - 1);
}

void TitleScreen::DrawCentered(const char* text, Rectangle bounds, float size, Color color) const
{
    Vector2 extent = MeasureTextEx(font, text, size, 0);
    Vector2 position = { std::round(bounds.x + (bounds.width - extent.x) / 2),
        std::round(bounds.y + (bounds.height - extent.y) / 2) };
    DrawTextEx(font, text, position, size, 0, color);
}

void TitleScreen::DrawPanel(Rectangle bounds) const
{
    if (panel.id == 0) { DrawRectangleRec(bounds, { 132, 184, 186, 255 }); return; }
    NPatchInfo patch = { {0,0,static_cast<float>(panel.width),static_cast<float>(panel.height)}, 16,16,16,16,NPATCH_NINE_PATCH };
    DrawTextureNPatch(panel, patch, bounds, {0,0}, 0, WHITE); // 保留四角，只拉伸中间区域
}

void TitleScreen::DrawButton(Rectangle bounds, const char* label, bool active) const
{
    if (button.id != 0)
    {
        NPatchInfo patch = { {0,0,static_cast<float>(button.width),static_cast<float>(button.height)}, 40,0,40,0,NPATCH_THREE_PATCH_HORIZONTAL };
        DrawTextureNPatch(button, patch, bounds, {0,0}, 0, active ? Color{245,255,232,255} : WHITE);
    }
    else DrawPanel(bounds);
    DrawCentered(label, bounds, 48, Ink);
    if (active)
    {
        int x = static_cast<int>(bounds.x) - 19, y = static_cast<int>(bounds.y + bounds.height / 2);
        DrawRectangle(x-2,y-6,4,12,{255,231,155,255});
        DrawRectangle(x-6,y-2,12,4,{255,231,155,255});
    }
}

void TitleScreen::Draw() const
{
    Rectangle screen = {0,0,static_cast<float>(GameConfig::ScreenWidth),static_cast<float>(GameConfig::ScreenHeight)};
    if (background.id != 0) DrawTexturePro(background, MeadowSource, screen, {0,0}, 0, WHITE);
    else ClearBackground(SKYBLUE);
    Rectangle title = {236,98,528,80};
    DrawPanel(title);
    DrawCentered(GameText::Title, title, 72, Ink);

    // 复用现有骑士原图与脚底锚点，放大3倍；没有重绘、变形或黑色背景框。
    const auto& clip = HeroAnimationData::Clips[2];
    const auto& pose = clip.frames[GetRunnerFrame()];
    constexpr float scale = 3.0f;
    constexpr Vector2 feet = {192,493};
    DrawEllipse(static_cast<int>(feet.x),static_cast<int>(feet.y),19,3,Fade(Ink,0.18f));
    Rectangle destination = {feet.x+(pose.source.x-pose.anchor.x)*scale,
        feet.y+(pose.source.y-pose.anchor.y)*scale,pose.source.width*scale,pose.source.height*scale};
    if (runner.id != 0) DrawTexturePro(runner,pose.source,destination,{0,0},0,WHITE);

    DrawButton(ButtonBounds(0),GameText::Start,selected==0);
    DrawButton(ButtonBounds(1),GameText::Credits,selected==1);
    DrawButton(ButtonBounds(2),GameText::Quit,selected==2);
    keyPrompts.DrawCentered(font,GameText::MenuHelp,{580,520},24,Ink); // 图标与文字一起居中，和底部预览提示错开
    if (showingCredits)
    {
        DrawRectangleRec(screen,Fade(Ink,0.28f));
        DrawPanel({160,96,680,464});
        DrawCentered(GameText::CreditsTitle,{180,110,640,48},48,Ink);
        BeginScissorMode(static_cast<int>(CreditsView.x),static_cast<int>(CreditsView.y),
            static_cast<int>(CreditsView.width),static_cast<int>(CreditsView.height));
        float y = CreditsView.y - creditsScroll;
        for (const char* line : GameText::CreditsLines)
        {
            DrawTextEx(font,line,{CreditsView.x,std::round(y)},24,0,Ink);
            y += CreditsLineHeight;
        }
        EndScissorMode();
        float maximum = MaxCreditsScroll();
        if (maximum > 0.0f)
        {
            float thumbHeight = std::max(24.0f,CreditsView.height * CreditsView.height /
                (maximum + CreditsView.height));
            float thumbY = CreditsView.y + creditsScroll / maximum * (CreditsView.height-thumbHeight);
            DrawRectangleRec({812,CreditsView.y,4,CreditsView.height},Fade(Ink,0.15f));
            DrawRectangleRec({812,thumbY,4,thumbHeight},Fade(Ink,0.65f));
        }
        keyPrompts.DrawCentered(font,GameText::CreditsHelp,{500,440},24,Ink);
        DrawButton(CreditsBack,GameText::Back,true);
    }
}
Rectangle TitleScreen::GetDefeatButtonBounds(int index) const
{
    Rectangle bounds = {}; // 创建一个临时矩形，各项先设为0
    bounds.x = 372.0f; // 两个按钮使用相同的横坐标
    bounds.y = 290.0f + index * 80.0f; // 第0项在290，第1项在370
    bounds.width = 256.0f; // 按钮宽度
    bounds.height = 64.0f; // 按钮高度

    return bounds; // 把算好的矩形交给调用处
}
void TitleScreen::ResetMenu()
{
    selected = 0;
    showingCredits = false;
    creditsScroll = 0.0f;
    runTime = 0.0f;
}
Rectangle TitleScreen::GetPauseButtonBounds(int index) const
{
    return GetDefeatButtonBounds(index); // 复用两行按钮的现有布局，点击与绘制读同一矩形
}
void TitleScreen::DrawPauseMenu(int selectedOption) const
{
    DrawRectangle(0,0,GameConfig::ScreenWidth,GameConfig::ScreenHeight,Fade(BLACK,0.50f));
    DrawPanel({240,172,520,310});
    DrawCentered(GameText::PauseQuestion,{260,190,480,72},48,Ink);
    DrawButton(GetPauseButtonBounds(0),GameText::Yes,selectedOption==0);
    DrawButton(GetPauseButtonBounds(1),GameText::No,selectedOption==1);
}
void TitleScreen::DrawDefeatMenu(int selectedOption) const
{
    DrawRectangle(0, 0, GameConfig::ScreenWidth, GameConfig::ScreenHeight,
        Fade(BLACK, 0.45f)); // 用半透明黑色压暗游戏画面

    DrawPanel({ 280, 172, 440, 310 }); // 绘制失败菜单的底板

    DrawCentered(GameText::Defeat, { 300, 192, 400, 80 },
        72, Ink); // 在面板上方居中显示失败文字

    DrawButton(GetDefeatButtonBounds(0),
        GameText::Retry, selectedOption == 0); // 读取第0项的范围，画重新挑战按钮

    DrawButton(GetDefeatButtonBounds(1),
        GameText::ReturnTitle, selectedOption == 1); // 读取第1项的范围，画返回标题按钮
}
void TitleScreen::Unload()
{
    keyPrompts.Unload();
    creditsScroll = 0.0f;
    for (Texture2D* texture : { &background, &panel, &button, &runner })
    {
        if (texture->id != 0) UnloadTexture(*texture);
        *texture = {};
    }
    if (font.texture.id != 0 && font.texture.id != GetFontDefault().texture.id) UnloadFont(font);
    font = {};
}

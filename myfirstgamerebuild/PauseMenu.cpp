#include "PauseMenu.h"
#include "TitleScreen.h"

PauseAction PauseMenu::Update(const TitleInput& input, const TitleScreen& ui)
{
    if (!open) return PauseAction::None;
    if (input.back) return PauseAction::Resume; // 再按Esc等同于选择“否”。
    if (input.up) selected = 0;
    if (input.down) selected = 1;
    bool clicked = false;
    if (input.pointerMoved || input.pointerPressed)
        for (int i = 0; i < 2; ++i)
            if (CheckCollisionPointRec(input.pointer,ui.GetPauseButtonBounds(i)))
            {
                selected = i;
                clicked = input.pointerPressed;
            }
    if (!input.confirm && !clicked) return PauseAction::None;
    return selected == 0 ? PauseAction::ReturnTitle : PauseAction::Resume;
}
void PauseMenu::Draw(const TitleScreen& ui) const
{
    if (open) ui.DrawPauseMenu(selected);
}

#pragma once

// 标题与界面文字集中在这里；用UTF-8编译，并由日文字体绘制。
namespace GameText
{
    inline constexpr const char* Title = "騎士の冒険記";
    inline constexpr const char* Start = "はじめる";
    inline constexpr const char* Credits = "制作情報";
    inline constexpr const char* Quit = "ゲーム終了";
    inline constexpr const char* Back = "もどる";
    inline constexpr const char* MenuHelp = "上下キー / W・S：選択    Enter：決定";
    inline constexpr const char* CreditsTitle = "制作・素材";
    inline constexpr const char* CreditsLines[] = {
        "企画・プログラム：Yangmyyyyy",
        "実装・調整の補助：OpenAI Codex",
        "画面素材：Tiny RPG - Dragon Regalia GUI",
        "素材作者：Gabriel 'tiopalada' Lima / CC0",
        "効果音：Kenney / CC0",
        "書体：DotGothic16 / SIL OFL 1.1",
        "騎士・背景：ユーザー提供素材"
    };
    inline constexpr const char* TutorialName = "操作練習";
    inline constexpr const char* TutorialMove = "A / D で移動。Shift を押しながら走る";
    inline constexpr const char* TutorialJump = "Space でジャンプ。空中でもう一度押すと二段ジャンプ";
    inline constexpr const char* TutorialDash = "C で回避。向いている方向へ素早く移動";
    inline constexpr const char* TutorialCombat = "J：攻撃（続けて押すと三段） / K：敵の攻撃を受け流す";
    inline constexpr const char* TutorialExit = "出口で E を押して次のステージへ";
    // 第一张地图的空中提示。按行保存，World决定它们在世界里的固定位置。
    inline constexpr const char* WorldGuideLines[] = {
        "A / D：移動", "Shift：走る",
        "Space：ジャンプ", "足場に飛び乗ろう",
        "空中でもう一度 Space", "二段ジャンプで高い足場へ",
        "Shiftで助走、二段ジャンプ", "Cで回避、赤い障害物を通過", "落ちても体力は減りません",
        "E：次のステージへ", "出口の中で押そう"
    };
    inline constexpr const char* Defeat = "倒れました";
    inline constexpr const char* Restart = "Rキーで再挑戦 / Enterでタイトルへ"; // 日语：R重新挑战，Enter返回标题
    inline constexpr const char* Retry = "再挑戦"; // 重新挑战按钮
    inline constexpr const char* ReturnTitle = "タイトルへ"; // 返回标题按钮
    inline constexpr const char* Health = "体力：%d";
    inline constexpr const char* EnemyHealth = "敵の体力：%d";
    inline constexpr const char* Attacking = "攻撃中";
    inline constexpr const char* Controls = "A/D：移動  Shift：走る  Space：ジャンプ  C：回避  J：攻撃  K：受け流し";
    inline constexpr const char* Debug = "状態：%s  コマ：%d / %d  接地：%d  FPS：%d";
    inline constexpr const char* MotionNames[] = {
        "待機", "歩く", "走る", "回避", "上昇", "落下", "着地", "死亡",
        "縦斬り", "横斬り", "下段斬り", "被弾", "受け流し"
    };
}

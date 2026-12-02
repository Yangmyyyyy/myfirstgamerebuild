#pragma once

// 标题与界面文字集中在这里；用UTF-8编译，并由日文字体绘制。
namespace GameText
{
    inline constexpr const char* Title = "騎士の冒険記";
    inline constexpr const char* Start = "はじめる";
    inline constexpr const char* Credits = "制作情報";
    inline constexpr const char* Quit = "ゲーム終了";
    inline constexpr const char* Back = "もどる";
    inline constexpr const char* MenuHelp = "{Up} / {Down}・ {W}・{S}：選択    {Enter}：決定";
    inline constexpr const char* CreditsTitle = "制作・素材";
    // 按用户素材清单署名；未明确的作者保留“用户提供”，不猜测补全。
    inline constexpr const char* CreditsLines[] = {
        "企画・プログラム：Yangmyyyyy",
        "実装・調整の補助：OpenAI Codex",
        "",
        "ビジュアル",
        "主役：FreeKnight（ユーザー提供）",
        "ゴブリン・背景・地形：ユーザー提供素材",
        "ボス：Bringer Of Death (Free) / Clembod",
        "木・装飾：Tree Animated / ToffeeCraft",
        "",
        "UI・書体",
        "タイトルUI：Tiny RPG - Dragon Regalia GUI",
        "作者：Gabriel 'tiopalada' Lima",
        "UI素材：Dark Ages UI / Hypnobius",
        "キー：Controller & Keyboard Icons / Vryell",
        "書体：DotGothic16 / SIL OFL 1.1",
        "",
        "音楽",
        "タイトル：Sketchbook 2024-11-20",
        "Abstraction / Music Loop Bundle",
        "第1・第2ステージ：魔王魂「ファンタジー02」",
        "ボス：魔王魂「ファンタジー11」",
        "作曲：森田交一",
        "",
        "効果音",
        "足音・UI：Kenney",
        "Impact Sounds / Interface Sounds（CC0）",
        "武器命中：Karim Nessim / Pixabay",
        "剣の空振り：Dravsass dot com / Pixabay",
        "ゴブリンの短剣：i dont know / Pixabay",
        "ボスの詠唱・魔法：Yodguard / Pixabay",
        "ボス被弾：Driken Stan / Pixabay",
        "被弾・パリィ・ジャンプ・着地：",
        "freesound_community / Pixabay",
        "ボス死亡・勝利：freesound_community / Pixabay",
        "その他の音素材：ユーザー提供",
        "",
        "素材の一部は本作用に加工しています。"
    };
    inline constexpr const char* CreditsHelp = "ホイール / {Up} {Down}：スクロール";
    inline constexpr const char* TutorialName = "操作練習";
    inline constexpr const char* TutorialMove = "{A} / {D} で移動。{Shift} を押しながら走る";
    inline constexpr const char* TutorialJump = "{Space} でジャンプ。空中でもう一度押すと二段ジャンプ";
    inline constexpr const char* TutorialDash = "{C} で回避。向いている方向へ素早く移動";
    inline constexpr const char* TutorialCombat = "{J}：攻撃（続けて押すと三段） / {K}：パリィ";
    inline constexpr const char* TutorialExit = "出口で {E} を押して次のステージへ";
    // 第一张地图的空中提示。按行保存，World决定它们在世界里的固定位置。
    inline constexpr const char* WorldGuideLines[] = {
        "{A} / {D}：移動", "{Shift}：走る",
        "{Space}：ジャンプ",
        "空中で{Space}：二段ジャンプ",
        "{C}：ダッシュ（敵をすり抜けられる）",
        "{E}：次のステージへ", "出口の中で押そう",
        "{J}：攻撃",
        "{K}：パリィ", "（敵の武器が光り始めたら押す）"
    };
    inline constexpr const char* IntroKickTitle = "{L}：キック";
    inline constexpr const char* IntroKickHint = "敵の詠唱を中断しよう！";
    inline constexpr const char* IntroReturnTitle = "{Esc}：タイトルへ";
    inline constexpr const char* BossArenaEntrance = "{E}：ボスエリアへ";
    inline constexpr const char* BossHealthDebug = "ボスHP：%d / %d"; // 仅F1调试时显示
    inline constexpr const char* BossPreviewTitle = "ボス動作プレビュー（戦闘停止中）";
    inline constexpr const char* BossPreviewHint = "{F2}：動作プレビュー　{F3}：ボスエリア（{L}：キック）";
    inline constexpr const char* BossPreviewStatus = "動作：%s　コマ：%d / %d";
    inline constexpr const char* BossPreviewHelp[] = {
        "{1}：待機　{2}：歩行　{3}：攻撃　{4}：被弾　{5}：死亡",
        "{A} / {D}：向き　{Space}：再生し直す　{F2} / {Esc}：もどる"
    };
    inline constexpr const char* BossActionNames[] = {"待機","歩行","攻撃","被弾","死亡"};
    inline constexpr const char* BossMissingAssets = "ボス素材がありません。resources/boss の説明を確認してください。";
    inline constexpr const char* Defeat = "倒れました";
    inline constexpr const char* Restart = "{R}キーで再挑戦 / {Enter}でタイトルへ"; // 日语：R重新挑战，Enter返回标题
    inline constexpr const char* Retry = "再挑戦"; // 重新挑战按钮
    inline constexpr const char* ReturnTitle = "タイトルへ"; // 返回标题按钮
    inline constexpr const char* Health = "体力：%d";
    inline constexpr const char* EnemyHealth = "敵の体力：%d";
    inline constexpr const char* Attacking = "攻撃中";
    inline constexpr const char* Controls = "{A}/{D}：移動  {Shift}：走る  {Space}：ジャンプ  {C}：回避  {J}：攻撃  {K}：パリィ  {L}：キック";
    inline constexpr const char* Debug = "状態：%s  コマ：%d / %d  接地：%d  FPS：%d";
    inline constexpr const char* MotionNames[] = {
        "待機", "歩く", "走る", "回避", "上昇", "落下", "着地", "死亡",
        "縦斬り", "横斬り", "下段斬り", "被弾", "パリィ", "キック"
    };
}

// HUDView.ixx
export module StarSurvivor.Game.Views.HUDView;
import GameFramework.UI.Text;
import GameFramework.UI.UISystem;

import Framework;
import StarSurvivor.HUDState;
import GameFramework.UI.Views.BaseView;

export class HUDView : public BaseView {
public:
    // 初始化视图
    void Initialize() override {
        // 初始大小设置
        SetSize({800.0f, 600.0f});
    }

    // 渲染视图（HUD 状态经 UISystem::GetState 获取，框架不随渲染参数传递）
    void Render(WinRTGraphicsContext* context, ECS::Coordinator& coordinator) override {
        if (!context) return;

        auto uiSystem = coordinator.GetSystemManager().GetSystem<UISystem>();
        auto hud = uiSystem ? uiSystem->GetState<HUDState>() : nullptr;
        if (!hud) return;

        float windowWidth = GetSize().width;

        // 绘制分数（文本经语言包）
        std::wstring scoreText = TFormat(L"HUD.Score", {std::to_wstring(static_cast<int>(hud->score))});
        context->DrawText(scoreText, PointF(windowWidth - 166.0f, 20.0f), ColorF::FromRGB(255, 255, 255), 24.0f);

        // 绘制游戏时间
        int minutes = static_cast<int>(hud->gameTime / 60.0f);
        int seconds = static_cast<int>(hud->gameTime) % 60;
        std::wstring timeText = TFormat(L"HUD.Time", {std::to_wstring(minutes), (seconds < 10 ? L"0" : L"") + std::to_wstring(seconds)});
        context->DrawText(timeText, PointF(windowWidth - 166.0f, 50.0f), ColorF::FromRGB(255, 255, 255), 24.0f);

        // 绘制难度
        std::wstring difficultyText = TFormat(L"HUD.Difficulty", {std::to_wstring(static_cast<int>(hud->difficulty * 100))});
        context->DrawText(difficultyText, PointF(windowWidth - 166.0f, 80.0f), ColorF::FromRGB(255, 255, 255), 24.0f);

        // 绘制血条
        float healthBarWidth = 300.0f;
        float healthBarHeight = 20.0f;
        float healthPercentage = hud->healthMax > 0 ? hud->healthCurrent / hud->healthMax : 0.0f;
        context->FillRectangle(RectF(20.0f, 20.0f, 20 + healthBarWidth, 20 + healthBarHeight), ColorF::FromRGB(50, 50, 50));
        context->FillRectangle(RectF(20.0f, 20.0f, 20 + healthBarWidth * healthPercentage, 20 + healthBarHeight), ColorF::FromRGB(255, 50, 50));
        context->DrawRectangle(RectF(20.0f, 20.0f, 20 + healthBarWidth, 20 + healthBarHeight), ColorF::FromRGB(200, 200, 200), 2.0f);
        std::wstring healthText = TFormat(L"HUD.Health", {std::to_wstring(static_cast<int>(hud->healthCurrent)), std::to_wstring(static_cast<int>(hud->healthMax))});
        context->DrawText(healthText, PointF(20.0f, 20.0f), ColorF::FromRGB(255, 255, 255), 18.0f);

        // 绘制能量条
        float energyBarWidth = 300.0f;
        float energyBarHeight = 20.0f;
        float energyPercentage = hud->energyMax > 0 ? hud->energyCurrent / hud->energyMax : 0.0f;
        context->FillRectangle(RectF(20.0f, 50.0f, 20 + energyBarWidth, 50 + energyBarHeight), ColorF::FromRGB(50, 50, 50));
        context->FillRectangle(RectF(20.0f, 50.0f, 20 + energyBarWidth * energyPercentage, 50 + energyBarHeight), ColorF::FromRGB(50, 150, 255));
        context->DrawRectangle(RectF(20.0f, 50.0f, 20 + energyBarWidth, 50 + energyBarHeight), ColorF::FromRGB(200, 200, 200), 2.0f);
        std::wstring energyText = TFormat(L"HUD.Energy", {std::to_wstring(static_cast<int>(hud->energyCurrent)), std::to_wstring(static_cast<int>(hud->energyMax))});
        context->DrawText(energyText, PointF(20.0f, 50.0f), ColorF::FromRGB(255, 255, 255), 18.0f);

        // 技能冷却时间显示
        std::wstring specialText = TFormat(L"HUD.SkillCooldown", {std::to_wstring(static_cast<int>(hud->specialCooldown))});
        context->DrawText(specialText, PointF(20.0f, 500.0f), ColorF::FromRGB(255, 255, 255), 16.0f);
        float specialBarWidth = 200.0f;
        float specialBarHeight = 10.0f;
        float specialPercentage = hud->specialCooldownTime > 0 ? hud->specialCooldown / hud->specialCooldownTime : 0.0f;
        context->FillRectangle(RectF(20.0f, 520.0f, 20 + specialBarWidth, 520 + specialBarHeight), ColorF::FromRGB(50, 50, 50));
        context->FillRectangle(RectF(20.0f, 520.0f, 20 + specialBarWidth * specialPercentage, 520 + specialBarHeight), ColorF::FromRGB(255, 200, 50));
        context->DrawRectangle(RectF(20.0f, 520.0f, 20 + specialBarWidth, 520 + specialBarHeight), ColorF::FromRGB(200, 200, 200), 1.0f);

        // 魔法状态显示
        std::wstring magicText = TFormat(L"HUD.MagicCooldown", {std::to_wstring(static_cast<int>(hud->magicCooldown))});
        context->DrawText(magicText, PointF(20.0f, 540.0f), ColorF::FromRGB(255, 255, 255), 16.0f);
        float magicBarWidth = 200.0f;
        float magicBarHeight = 10.0f;
        float magicPercentage = hud->magicCooldownTime > 0 ? hud->magicCooldown / hud->magicCooldownTime : 0.0f;
        context->FillRectangle(RectF(20.0f, 560.0f, 20 + magicBarWidth, 560 + magicBarHeight), ColorF::FromRGB(50, 50, 50));
        context->FillRectangle(RectF(20.0f, 560.0f, 20 + magicBarWidth * magicPercentage, 560 + magicBarHeight), ColorF::FromRGB(100, 100, 255));
        context->DrawRectangle(RectF(20.0f, 560.0f, 20 + magicBarWidth, 560 + magicBarHeight), ColorF::FromRGB(200, 200, 200), 1.0f);

        // 武器状态和冷却时间显示
        std::wstring weaponText = TFormat(L"HUD.WeaponCooldown", {std::to_wstring(static_cast<int>(hud->weaponCooldown * 1000))});
        context->DrawText(weaponText, PointF(20.0f, 580.0f), ColorF::FromRGB(255, 255, 255), 16.0f);
        float weaponBarWidth = 200.0f;
        float weaponBarHeight = 10.0f;
        float weaponPercentage = hud->weaponFireRate > 0 ? hud->weaponCooldown / (1.0f / hud->weaponFireRate) : 0.0f;
        context->FillRectangle(RectF(20.0f, 600.0f, 20 + weaponBarWidth, 600 + weaponBarHeight), ColorF::FromRGB(50, 50, 50));
        context->FillRectangle(RectF(20.0f, 600.0f, 20 + weaponBarWidth * weaponPercentage, 600 + weaponBarHeight), ColorF::FromRGB(50, 255, 50));
        context->DrawRectangle(RectF(20.0f, 600.0f, 20 + weaponBarWidth, 600 + weaponBarHeight), ColorF::FromRGB(200, 200, 200), 1.0f);

        BaseView::Render(context, coordinator);
    }

    // 更新视图
    void Update(float deltaTime) override {
        // 更新逻辑
    }
    
    // 窗口大小变化处理
    void Resize(int width, int height) override {
        SetPosition({0.0f, 0.0f});
        SetSize({(float)width, (float)height});
    }
};
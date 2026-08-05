// GameEndView.ixx
export module StarSurvivor.Game.Views.GameEndView;
import GameFramework.UI.HUDState;

import Framework;
import Utils;
import GameFramework.UI.UIEventBus;
import StarSurvivor.Game.UIEvents;
import GameFramework.UI.Views.BaseView;
import GameFramework.UI.Views.ButtonView;

// 游戏通关结束视图
export class GameEndView : public BaseView {
public:
    void Initialize() override {
        // 创建按钮
        CreateButtons();
    }
    
    void Render(WinRTGraphicsContext* context, ECS::Coordinator& coordinator, const HUDState& hudState) override {
        if (!context) return;
        
        // 绘制半透明背景
        context->FillRectangle(RectF(0, 0, size.width, size.height), ColorF(0.0f, 0.0f, 0.0f, 0.7f));
        
        // 绘制标题
        auto title = std::wstring(L"游戏通关！");
        float titleFontSize = 72.0f;
        float titleX = size.width * 0.5f - 100.0f;
        float titleY = size.height * 0.25f;
        
        context->DrawText(title, PointF(titleX, titleY), ColorF(1.0f, 0.8f, 0.2f), titleFontSize);
        
        // 绘制关卡信息
        std::wstring levelText = std::wstring(L"通关关卡: ") + std::to_wstring(level);
        float levelFontSize = 36.0f;
        float levelX = size.width * 0.5f - 80.0f;
        float levelY = size.height * 0.4f;
        
        context->DrawText(levelText, PointF(levelX, levelY), ColorF(1.0f, 1.0f, 1.0f), levelFontSize);
        
        // 绘制得分
        std::wstring scoreText = std::wstring(L"得分: ") + std::to_wstring(score);
        float scoreFontSize = 36.0f;
        float scoreX = size.width * 0.5f - 60.0f;
        float scoreY = size.height * 0.48f;
        
        context->DrawText(scoreText, PointF(scoreX, scoreY), ColorF(1.0f, 1.0f, 1.0f), scoreFontSize);
        
        // 渲染按钮
        for (auto& child : GetChildren()) {
            if (child->IsVisible()) {
                child->Render(context, coordinator, hudState);
            }
        }
    }
    
    void Resize(int width, int height) override {
        SetPosition({0.0f, 0.0f});
        SetSize({(float)width, (float)height});
        
        // 重新定位按钮
        PositionButtons();
    }
    
    void SetLevel(int level) { this->level = level; }
    void SetScore(int score) { this->score = score; }
    
private:
    void CreateButtons() {
        // 创建继续游玩按钮（进入剧情场景；发 UI 事件，由 UISystem 桥接转发为游戏事件）
        continueButton = CreateButton(L"继续游玩", PointF(0, 0), SizeF(300.0f, 60.0f), []() {
            UIEventBus::GetInstance().Emit(StoryClickedEvent{});
        });

        // 创建返回主菜单按钮
        menuButton = CreateButton(L"返回主菜单", PointF(0, 0), SizeF(300.0f, 60.0f), []() {
            UIEventBus::GetInstance().Emit(MainMenuClickedEvent{});
        });
        
        // 添加按钮为子视图
        AddChild(continueButton);
        AddChild(menuButton);
        
        // 设置按钮颜色
        continueButton->SetNormalColor(ColorF::FromRGB(50, 200, 50));
        continueButton->SetFocusColor(ColorF::FromRGB(70, 220, 70));
        
        menuButton->SetNormalColor(ColorF::FromRGB(100, 100, 255));
        menuButton->SetFocusColor(ColorF::FromRGB(120, 120, 255));
    }
    
    void PositionButtons() {
        float buttonWidth = 300.0f;
        float buttonHeight = 60.0f;
        float buttonSpacing = 40.0f;
        float buttonX = (size.width - buttonWidth) * 0.5f;
        float buttonY = size.height * 0.6f;
        
        // 继续游玩按钮
        continueButton->SetPosition({buttonX, buttonY});
        
        // 返回主菜单按钮
        buttonY += buttonHeight + buttonSpacing;
        menuButton->SetPosition({buttonX, buttonY});
    }
    
    int level = 0;
    int score = 0;
    std::shared_ptr<ButtonView> continueButton;
    std::shared_ptr<ButtonView> menuButton;
};
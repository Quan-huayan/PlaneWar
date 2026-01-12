// PauseView.ixx
export module StarSurvivor.Game.Views.PauseView;

import Framework;
import Utils;
import StarSurvivor.Events;
import StarSurvivor.Game.Views.BaseView;
import StarSurvivor.Game.Views.ButtonView;


// 暂停视图
export class PauseView : public BaseView {
public:
    void Initialize() override {
        // 创建按钮
        CreateButtons();
    }
    
    void Render(WinRTGraphicsContext* context, ECS::Coordinator& coordinator) override {
        if (!context) return;
        
        // 绘制半透明背景
        context->FillRectangle(RectF(0, 0, size.width, size.height), ColorF(0.0f, 0.0f, 0.0f, 0.7f));
        
        // 绘制标题
        auto title = std::wstring(L"游戏暂停");
        float titleFontSize = 72.0f;
        float titleX = size.width * 0.5f - 80;
        float titleY = size.height * 0.3f;
        
        context->DrawText(title, PointF(titleX, titleY), ColorF(1.0f, 1.0f, 1.0f), titleFontSize);
        
        // 渲染按钮
        for (auto& child : GetChildren()) {
            if (child->IsVisible()) {
                child->Render(context, coordinator);
            }
        }
    }
    
    void Resize(int width, int height) override {
        SetPosition({0.0f, 0.0f});
        SetSize({(float)width, (float)height});
        
        // 重新定位按钮
        PositionButtons();
    }
    
private:
    void CreateButtons() {
        // 创建继续按钮
        continueButton = CreateButton(L"继续游戏", PointF(0, 0), SizeF(300.0f, 60.0f), []() {
            // 触发继续游戏事件
            ECS::GetCoordinator().GetEventManager().Emit<GamePauseEvent>(0, false);
        });
        
        // 创建重新开始按钮
        restartButton = CreateButton(L"重新开始", PointF(0, 0), SizeF(300.0f, 60.0f), []() {
            // 触发重新开始事件
            ECS::GetCoordinator().GetEventManager().Emit<GameResetEvent>(0);
        });
        
        // 创建返回主菜单按钮
        menuButton = CreateButton(L"返回主菜单", PointF(0, 0), SizeF(300.0f, 60.0f), []() {
            // 触发返回主菜单事件
            ECS::GetCoordinator().GetEventManager().Emit<ReturnToMainMenuEvent>(0);
        });
        
        // 添加按钮为子视图
        AddChild(continueButton);
        AddChild(restartButton);
        AddChild(menuButton);
        
        // 设置按钮颜色
        continueButton->SetNormalColor(ColorF::FromRGB(50, 150, 250));
        continueButton->SetFocusColor(ColorF::FromRGB(70, 170, 255));
        
        restartButton->SetNormalColor(ColorF::FromRGB(255, 150, 50));
        restartButton->SetFocusColor(ColorF::FromRGB(255, 170, 70));
        
        menuButton->SetNormalColor(ColorF::FromRGB(255, 50, 50));
        menuButton->SetFocusColor(ColorF::FromRGB(255, 70, 70));
    }
    
    void PositionButtons() {
        float buttonWidth = 300.0f;
        float buttonHeight = 60.0f;
        float buttonSpacing = 40.0f;
        float buttonX = (size.width - buttonWidth) * 0.5f;
        float buttonY = size.height * 0.5f;
        
        // 继续按钮
        continueButton->SetPosition({buttonX, buttonY});
        
        // 重新开始按钮
        buttonY += buttonHeight + buttonSpacing;
        restartButton->SetPosition({buttonX, buttonY});
        
        // 返回主菜单按钮
        buttonY += buttonHeight + buttonSpacing;
        menuButton->SetPosition({buttonX, buttonY});
    }
    
    std::shared_ptr<ButtonView> continueButton;
    std::shared_ptr<ButtonView> restartButton;
    std::shared_ptr<ButtonView> menuButton;
};


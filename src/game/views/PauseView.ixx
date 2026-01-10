// PauseView.ixx
export module StarSurvivor.Game.Views:PauseView;

import Framework;
import Utils;
import :BaseView;

// 暂停视图
export class PauseView : public BaseView {
public:
    void Render(WinRTGraphicsContext* context, ECS::Coordinator& coordinator) override {
        ShowPauseScreen(context);
    }
    
    void ShowPauseScreen(WinRTGraphicsContext* context) {
        // 绘制半透明背景
        context->FillRectangle(RectF(0, 0, WINDOW_WIDTH, WINDOW_HEIGHT), ColorF(0.0f, 0.0f, 0.0f, 0.7f));
        
        // 绘制标题
        auto title = std::wstring(L"游戏暂停");
        float titleFontSize = 72.0f;
        float titleX = WINDOW_WIDTH * 0.5f;
        float titleY = WINDOW_HEIGHT * 0.3f;
        
        context->DrawText(title, PointF(titleX, titleY), ColorF(1.0f, 1.0f, 1.0f), titleFontSize);
        
        // 绘制按钮区域
        float buttonWidth = 300.0f;
        float buttonHeight = 60.0f;
        float buttonSpacing = 40.0f;
        float buttonX = WINDOW_WIDTH * 0.5f - buttonWidth * 0.5f;
        float buttonY = WINDOW_HEIGHT * 0.5f;
        
        // 继续按钮
        context->FillRectangle(RectF(buttonX, buttonY, buttonX + buttonWidth, buttonY + buttonHeight), 
            ColorF(0.196f, 0.588f, 0.980f));
        
        auto continueText = std::wstring(L"继续游戏");
        float continueTextFontSize = 24.0f;
        
        context->DrawText(continueText, PointF(buttonX + buttonWidth * 0.5f, buttonY + buttonHeight * 0.5f), ColorF(1.0f, 1.0f, 1.0f), continueTextFontSize);
        
        // 重新开始按钮
        buttonY += buttonHeight + buttonSpacing;
        
        context->FillRectangle(RectF(buttonX, buttonY, buttonX + buttonWidth, buttonY + buttonHeight), 
            ColorF(1.0f, 0.588f, 0.196f));
        
        auto restartText = std::wstring(L"重新开始");
        float restartTextFontSize = 24.0f;
        
        context->DrawText(restartText, PointF(buttonX + buttonWidth * 0.5f, buttonY + buttonHeight * 0.5f), ColorF(1.0f, 1.0f, 1.0f), restartTextFontSize);
        
        // 返回主菜单按钮
        buttonY += buttonHeight + buttonSpacing;
        
        context->FillRectangle(RectF(buttonX, buttonY, buttonX + buttonWidth, buttonY + buttonHeight), 
            ColorF(1.0f, 0.196f, 0.196f));
        
        auto menuText = std::wstring(L"返回主菜单");
        float menuTextFontSize = 24.0f;
        
        context->DrawText(menuText, PointF(buttonX + buttonWidth * 0.5f, buttonY + buttonHeight * 0.5f), ColorF(1.0f, 1.0f, 1.0f), menuTextFontSize);
    }
};


// GameStartView.ixx
export module StarSurvivor.Game.Views.GameStartView;
import GameFramework.UI.HUDState;

import Framework;
import GameFramework.UI.Views.BaseView;
import GameFramework.UI.Views.ButtonView;
import UIExtensions;

import std;

// 游戏开始视图类
export class GameStartView : public BaseView {
public:
    // 初始化视图
    void Initialize() override {
        // 初始大小设置
        SetSize({800.0f, 600.0f});
        
        // 创建按钮
        CreateButtons();
    }
    
    // 渲染视图
    void Render(WinRTGraphicsContext* context, ECS::Coordinator& coordinator, const HUDState& hudState) override {
        if (!context) return;
        
        float windowWidth = GetSize().width;
        float windowHeight = GetSize().height;
        
        // 绘制标题
        float titleFontSize = UIExtensions::Responsive::CalculateResponsiveFontSize(48.0f, windowWidth, windowHeight);
        float subtitleFontSize = UIExtensions::Responsive::CalculateResponsiveFontSize(24.0f, windowWidth, windowHeight);
        float hintFontSize = UIExtensions::Responsive::CalculateResponsiveFontSize(20.0f, windowWidth, windowHeight);
        
        context->DrawText(L"Star Survivor", PointF(windowWidth/2-130, 100), ColorF::FromRGB(255, 255, 255), titleFontSize);
        context->DrawText(L"Space Survival Game", PointF(windowWidth/2-110, 160), ColorF::FromRGB(150, 150, 255), subtitleFontSize);
        
        // 绘制提示信息
        context->DrawText(L"Click on the buttons to select", PointF(windowWidth/2-150, windowHeight-100), ColorF::FromRGB(150, 150, 150), hintFontSize);
        
        // 渲染子视图（按钮）
        BaseView::Render(context, coordinator, hudState);
    }
    
    // 更新视图
    void Update(float deltaTime) override {
        // 更新逻辑
    }
    
    // 窗口大小变化处理
    void Resize(int width, int height) override {
        SetPosition({0.0f, 0.0f});
        SetSize({(float)width, (float)height});
        
        // 重新定位按钮
        UpdateButtonPositions();
    }
    
    // 设置回调函数
    void SetStartGameCallback(std::function<void()> callback) {
        startGameCallback = callback;
    }
    
    void SetLevelSelectCallback(std::function<void()> callback) {
        levelSelectCallback = callback;
    }
    
    void SetExitGameCallback(std::function<void()> callback) {
        exitGameCallback = callback;
    }

    void SetHelpCallback(std::function<void()> callback) {
        helpCallback = callback;
    }
    
private:
    // 创建按钮
    void CreateButtons() {
        // 清除现有子视图
        ClearChildren();
        
        // 创建开始游戏按钮
        startGameButton = CreateButton(L"开始游戏", PointF(0, 0), SizeF(200, 40), [this]() {
            if (startGameCallback) {
                startGameCallback();
            }
        });
        
        // 创建关卡选择按钮
        levelSelectButton = CreateButton(L"选择关卡", PointF(0, 0), SizeF(200, 40), [this]() {
            if (levelSelectCallback) {
                levelSelectCallback();
            }
        });
        
        // 创建退出游戏按钮
        exitGameButton = CreateButton(L"离开游戏", PointF(0, 0), SizeF(200, 40), [this]() {
            if (exitGameCallback) {
                exitGameCallback();
            }
        });

        // 创建帮助按钮
        helpButton = CreateButton(L"帮助", PointF(0, 0), SizeF(40, 40), [this]() {
            if (helpCallback) {
                helpCallback();
            }
        });
        
        // 添加按钮到子视图
        AddChild(startGameButton);
        AddChild(levelSelectButton);
        AddChild(exitGameButton);
        AddChild(helpButton);
        
        // 更新按钮位置
        UpdateButtonPositions();
    }
    
    // 更新按钮位置
    void UpdateButtonPositions() {
        float windowWidth = GetSize().width;
        float windowHeight = GetSize().height;
        
        float buttonWidth = 200.0f;
        float buttonHeight = 50.0f;
        float buttonSpacing = 60.0f;
        
        // 使用布局辅助方法计算按钮位置
        std::vector<float> buttonHeights = {buttonHeight, buttonHeight, buttonHeight};
        std::vector<RectF> buttonRects = UIExtensions::Layout::CalculateVerticalLayout(
            buttonHeights, buttonWidth, buttonSpacing, windowWidth, windowHeight
        );
        
        // 设置按钮位置
        if (!buttonRects.empty()) {
            startGameButton->SetPosition(PointF(buttonRects[0].left, buttonRects[0].top));
            if (buttonRects.size() > 1) {
                levelSelectButton->SetPosition(PointF(buttonRects[1].left, buttonRects[1].top));
            }
            if (buttonRects.size() > 2) {
                exitGameButton->SetPosition(PointF(buttonRects[2].left, buttonRects[2].top));
            }
        }
        
        // 设置帮助按钮位置（右上角）
        helpButton->SetPosition(PointF(windowWidth - 60.0f, 20.0f));
    }
    
    // 按钮成员变量
    std::shared_ptr<ButtonView> startGameButton;
    std::shared_ptr<ButtonView> levelSelectButton;
    std::shared_ptr<ButtonView> exitGameButton;
    std::shared_ptr<ButtonView> helpButton;
    
    // 回调函数
    std::function<void()> startGameCallback;
    std::function<void()> levelSelectCallback;
    std::function<void()> exitGameCallback;
    std::function<void()> helpCallback;
};
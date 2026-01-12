export module StarSurvivor.Game.Views.UpgradeView;

import Framework;
import StarSurvivor.Components.CameraComponent;
import StarSurvivor.Systems.RenderSystem;
import StarSurvivor.Systems.UpgradeTypes;
import StarSurvivor.Game.Views.BaseView;
import StarSurvivor.Game.Views.ButtonView;

import <vector>;
import <memory>;
import <functional>;

// 升级视图类
export class UpgradeView : public BaseView {
public:
    // 初始化视图
    void Initialize() override {
        // 初始大小设置
        SetSize({800.0f, 600.0f});
        
        // 创建升级选项按钮
        CreateUpgradeButtons();
    }
    
    // 渲染视图
    void Render(WinRTGraphicsContext* context, ECS::Coordinator& coordinator) override {
        if (!context) return;
        
        float windowWidth = GetSize().width;
        float windowHeight = GetSize().height;
        
        // 绘制背景
        context->FillRectangle(RectF(windowWidth * 0.5f - 350, windowHeight * 0.5f - 200, windowWidth * 0.5f + 350, windowHeight * 0.5f + 200), ColorF::FromRGB(0, 0, 0, 0.9));
        
        // 绘制标题
        context->DrawText(L"Level Up!", PointF(windowWidth/2-100, windowHeight/2-180), ColorF::FromRGB(255, 215, 0), 40.0f);
        context->DrawText(L"Choose an upgrade:", PointF(windowWidth/2-130, windowHeight/2-130), ColorF::FromRGB(255, 255, 255), 20.0f);
        
        // 渲染子视图（升级选项按钮）
        BaseView::Render(context, coordinator);
    }
    
    // 更新视图
    virtual void Update(float deltaTime) {}
    
    // 显示视图
    virtual void Show(WinRTGraphicsContext* context, ECS::Coordinator& coordinator) {
        Render(context, coordinator);
    }
    
    // 隐藏视图
    virtual void Hide() {
        SetVisible(false);
    }
    
    // 窗口大小变化处理
    void Resize(int width, int height) override {
        SetPosition({0.0f, 0.0f});
        SetSize({(float)width, (float)height});
        
        // 重新定位升级选项按钮
        UpdateUpgradeButtonsPosition();
    }
    
    // 设置升级选项
    void SetUpgradeOptions(const std::vector<UpgradeOption>& options) {
        upgradeOptions = options;
        UpdateUpgradeButtonsText();
    }
    
    // 设置选择回调函数
    void SetSelectCallback(std::function<void(int)> callback) {
        selectCallback = callback;
    }
    
private:
    // 创建升级选项按钮
    void CreateUpgradeButtons() {
        for (int i = 0; i < 3; i++) {
            auto button = std::make_shared<ButtonView>();
            button->SetSize({280.0f, 120.0f});
            button->SetOnClickCallback([this, i]() {
                if (selectCallback) {
                    selectCallback(i);
                }
            });
            upgradeButtons.push_back(button);
            AddChild(button);
        }
        UpdateUpgradeButtonsPosition();
    }
    
    // 更新升级选项按钮位置
    void UpdateUpgradeButtonsPosition() {
        float windowWidth = GetSize().width;
        float windowHeight = GetSize().height;
        
        float buttonWidth = 280.0f;
        float buttonHeight = 120.0f;
        float buttonSpacing = 40.0f;
        
        float startY = windowHeight / 2 - 50;
        
        for (int i = 0; i < upgradeButtons.size(); i++) {
            float x = windowWidth / 2 - (buttonWidth * 3 + buttonSpacing * 2) / 2 + i * (buttonWidth + buttonSpacing);
            upgradeButtons[i]->SetPosition(PointF(x, startY));
        }
    }
    
    // 更新升级选项按钮文本
    void UpdateUpgradeButtonsText() {
        for (int i = 0; i < upgradeButtons.size() && i < upgradeOptions.size(); i++) {
            const auto& option = upgradeOptions[i];
            std::wstring text = std::wstring(option.name.begin(), option.name.end()) + L"\n" + 
                               std::wstring(option.description.begin(), option.description.end());
            upgradeButtons[i]->SetText(text);
        }
    }
    
    std::vector<std::shared_ptr<ButtonView>> upgradeButtons;
    std::vector<UpgradeOption> upgradeOptions;
    std::function<void(int)> selectCallback;
};

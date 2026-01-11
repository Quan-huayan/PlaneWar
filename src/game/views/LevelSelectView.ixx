// LevelSelectView.ixx
export module StarSurvivor.Game.Views:LevelSelectView;

import Framework;
import :BaseView;
import :ButtonView;

import <memory>;
import <functional>;
import <vector>;

// 选关视图类
export class LevelSelectView : public BaseView {
public:
    // 初始化视图
    void Initialize() override {
        // 初始大小设置
        SetSize({800.0f, 600.0f});
        
        // 创建按钮
        CreateButtons();
    }
    
    // 渲染视图
    void Render(WinRTGraphicsContext* context, ECS::Coordinator& coordinator) override {
        if (!context) return;
        
        float windowWidth = GetSize().width;
        float windowHeight = GetSize().height;
        
        // 绘制标题
        context->DrawText(L"关卡选择", PointF(windowWidth/2-50, 100), ColorF::FromRGB(255, 255, 255), 48.0f);
        
        // 渲染子视图（按钮）
        for (auto& child : GetChildren()) {
            if (child->IsVisible()) {
                child->Render(context, coordinator);
            }
        }
        
        // 绘制提示信息
        context->DrawText(L"Click on the buttons to select level", PointF(windowWidth/2-120, windowHeight-100), ColorF::FromRGB(255, 255, 255), 24.0f);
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
    void SetLevelSelectCallback(std::function<void(int)> callback) {
        levelSelectCallback = callback;
    }
    
    void SetBackCallback(std::function<void()> callback) {
        backCallback = callback;
    }
    
private:
    // 创建按钮
    void CreateButtons() {
        // 清除现有子视图
        ClearChildren();
        
        // 创建关卡按钮
        for (int i = 1; i <= 5; ++i) {
            std::wstring levelText = L"关卡 " + std::to_wstring(i);
            auto button = CreateButton(levelText, PointF(0, 0), SizeF(200, 50), [this, i]() {
                if (i <= 3 && levelSelectCallback) {
                    levelSelectCallback(i);
                }
            });
            
            // 根据关卡解锁状态设置颜色
            if (i > 3) {
                // 锁定的关卡按钮使用灰色
                button->SetNormalColor(ColorF::FromRGB(100, 100, 100));
                button->SetFocusColor(ColorF::FromRGB(150, 150, 150));
                button->SetBorderColor(ColorF::FromRGB(200, 200, 200));
                button->SetTextColor(ColorF::FromRGB(150, 150, 150));
            }
            
            levelButtons.push_back(button);
            AddChild(button);
        }
        
        // 创建返回按钮
        backButton = CreateButton(L"返回", PointF(0, 0), SizeF(150, 50), [this]() {
            if (backCallback) {
                backCallback();
            }
        });
        AddChild(backButton);
        
        // 更新按钮位置
        UpdateButtonPositions();
    }
    
    // 更新按钮位置
    void UpdateButtonPositions() {
        float windowWidth = GetSize().width;
        float windowHeight = GetSize().height;
        
        // 定位关卡按钮
        float yOffset = 200.0f;
        for (auto& button : levelButtons) {
            button->SetPosition(PointF(windowWidth/2 - 100, yOffset));
            yOffset += 100.0f;
        }
        
        // 定位返回按钮
        backButton->SetPosition(PointF(windowWidth/2 - 75, windowHeight - 80));
    }
    
    // 按钮成员变量
    std::vector<std::shared_ptr<ButtonView>> levelButtons;
    std::shared_ptr<ButtonView> backButton;
    
    // 回调函数
    std::function<void(int)> levelSelectCallback;
    std::function<void()> backCallback;
};
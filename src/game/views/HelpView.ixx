export module StarSurvivor.Game.Views:HelpView;

import Framework;
import StarSurvivor.Components.CameraComponent;
import StarSurvivor.Systems.RenderSystem;
import :BaseView;

export class HelpView : public BaseView {
public:
    // 初始化视图
    void Initialize() override {
        // 初始大小设置
        SetSize({800.0f, 600.0f});
    }
    
    // 渲染视图
    void Render(WinRTGraphicsContext* context, ECS::Coordinator& coordinator) override {
        if (!context) return;
        
        float windowWidth = GetSize().width;
        float windowHeight = GetSize().height;
        
        // 绘制背景
        context->FillRectangle(RectF(windowWidth * 0.5f - 300, windowHeight * 0.5f - 250, windowWidth * 0.5f + 300, windowHeight * 0.5f + 250), ColorF::FromRGB(0, 0, 0, 0.8));
        
        // 绘制标题
        context->DrawText(L"Game Help", PointF(windowWidth/2-70, windowHeight/2-220), ColorF::FromRGB(255, 255, 255), 32.0f);
        
        // 绘制操作说明
        float textY = windowHeight/2-160;
        context->DrawText(L"Controls:", PointF(windowWidth/2-280, textY), ColorF::FromRGB(255, 255, 150), 20.0f);
        textY += 30;
        context->DrawText(L"WASD - Move player", PointF(windowWidth/2-260, textY), ColorF::FromRGB(255, 255, 255), 16.0f);
        textY += 25;
        context->DrawText(L"Mouse - Aim", PointF(windowWidth/2-260, textY), ColorF::FromRGB(255, 255, 255), 16.0f);
        textY += 25;
        context->DrawText(L"Left Click - Fire", PointF(windowWidth/2-260, textY), ColorF::FromRGB(255, 255, 255), 16.0f);
        textY += 25;
        context->DrawText(L"Space - Dash", PointF(windowWidth/2-260, textY), ColorF::FromRGB(255, 255, 255), 16.0f);
        textY += 25;
        context->DrawText(L"E - Use power-up", PointF(windowWidth/2-260, textY), ColorF::FromRGB(255, 255, 255), 16.0f);
        
        // 绘制游戏目标
        textY += 40;
        context->DrawText(L"Game Objective:", PointF(windowWidth/2-280, textY), ColorF::FromRGB(255, 255, 150), 20.0f);
        textY += 30;
        context->DrawText(L"Survive as long as possible against waves", PointF(windowWidth/2-260, textY), ColorF::FromRGB(255, 255, 255), 16.0f);
        textY += 25;
        context->DrawText(L"of enemy spaceships. Collect power-ups", PointF(windowWidth/2-260, textY), ColorF::FromRGB(255, 255, 255), 16.0f);
        textY += 25;
        context->DrawText(L"and upgrade your ship to become stronger.", PointF(windowWidth/2-260, textY), ColorF::FromRGB(255, 255, 255), 16.0f);
        
        // 渲染子视图（按钮）
        BaseView::Render(context, coordinator);
    }
    
    // 更新视图
    virtual void Update(float deltaTime) {}
    
    // 显示视图
    virtual void Show(WinRTGraphicsContext* context, ECS::Coordinator& coordinator) {
        Render(context, coordinator);
    }
    
    // 隐藏视图
    virtual void Hide() {}
private:
    std::shared_ptr<CameraComponent> camera;
};
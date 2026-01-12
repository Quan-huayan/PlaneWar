export module StarSurvivor.Game.Views.HelpView;

import Framework;
import StarSurvivor.Components.CameraComponent;
import StarSurvivor.Systems.RenderSystem;
import StarSurvivor.Game.Views.BaseView;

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
        context->DrawText(L"游戏帮助", PointF(windowWidth/2-70, windowHeight/2-220), ColorF::FromRGB(255, 255, 255), 32.0f);
        
        // 绘制操作说明
        float textY = windowHeight/2-160;
        context->DrawText(L"控制:", PointF(windowWidth/2-280, textY), ColorF::FromRGB(255, 255, 150), 20.0f);
        textY += 30;
        context->DrawText(L"WASD - 移动", PointF(windowWidth/2-260, textY), ColorF::FromRGB(255, 255, 255), 16.0f);
        textY += 25;
        context->DrawText(L"ER - 顺/逆时针旋转", PointF(windowWidth/2-260, textY), ColorF::FromRGB(255, 255, 255), 16.0f);
        textY += 25;
        context->DrawText(L"空格 - 开火", PointF(windowWidth/2-260, textY), ColorF::FromRGB(255, 255, 255), 16.0f);
        textY += 25;
        context->DrawText(L"F - 使用技能", PointF(windowWidth/2-260, textY), ColorF::FromRGB(255, 255, 255), 16.0f);
        textY += 25;
        context->DrawText(L"T - 重启游戏", PointF(windowWidth/2-260, textY), ColorF::FromRGB(255, 255, 255), 16.0f);
        
        // 绘制游戏目标
        textY += 40;
        context->DrawText(L"游戏目标:", PointF(windowWidth/2-280, textY), ColorF::FromRGB(255, 255, 150), 20.0f);
        textY += 30;
        context->DrawText(L"在一波又一波的怪物的攻击下：", PointF(windowWidth/2-260, textY), ColorF::FromRGB(255, 255, 255), 16.0f);
        textY += 25;
        context->DrawText(L"存活下来，收集资源，提升自我，", PointF(windowWidth/2-260, textY), ColorF::FromRGB(255, 255, 255), 16.0f);
        textY += 25;
        context->DrawText(L"然后让自己更加强大！", PointF(windowWidth/2-260, textY), ColorF::FromRGB(255, 255, 255), 16.0f);
        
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
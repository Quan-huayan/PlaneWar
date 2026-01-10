// GameStartView.ixx
export module StarSurvivor.Game.Views:GameStartView;

import Framework;
import :BaseView;

// 游戏开始视图类
export class GameStartView : public BaseView {
public:
    // 初始化视图
    void Initialize() override {
        // 初始化逻辑
    }
    
    // 渲染视图
    void Render(WinRTGraphicsContext* context, ECS::Coordinator& coordinator) override {
        if (!context) return;
        
        // 绘制标题
        context->DrawText(L"Star Survivor", PointF(WINDOW_WIDTH/2-50, 100), ColorF::FromRGB(255, 255, 255), 48.0f);
        context->DrawText(L"Space Survival Game", PointF(WINDOW_WIDTH/2-60, 160), ColorF::FromRGB(150, 150, 255), 24.0f);
        
        // 绘制菜单选项
        context->DrawText(L"1. Start Game", PointF(WINDOW_WIDTH/2-50, WINDOW_HEIGHT/2-50), ColorF::FromRGB(255, 255, 255), 32.0f);
        context->DrawText(L"2. Level Select", PointF(WINDOW_WIDTH/2-50, WINDOW_HEIGHT/2), ColorF::FromRGB(255, 255, 255), 32.0f);
        context->DrawText(L"3. Exit Game", PointF(WINDOW_WIDTH/2-50, WINDOW_HEIGHT/2+50), ColorF::FromRGB(255, 255, 255), 32.0f);
        
        // 绘制提示信息
        context->DrawText(L"Press the corresponding number key to select", PointF(400, 450), ColorF::FromRGB(150, 150, 150), 20.0f);
    }
    
    // 更新视图
    void Update(float deltaTime) override {
        // 更新逻辑
    }
};
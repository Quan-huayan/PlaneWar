// LevelSelectView.ixx
export module StarSurvivor.Game.Views:LevelSelectView;

import Framework;
import :BaseView;

// 选关视图类
export class LevelSelectView : public BaseView {
public:
    // 初始化视图
    void Initialize() override {
        // 初始化逻辑
    }
    
    // 渲染视图
    void Render(WinRTGraphicsContext* context, ECS::Coordinator& coordinator) override {
        if (!context) return;
        
        // 绘制标题
        context->DrawText(L"关卡选择", PointF(400, 100), ColorF::FromRGB(255, 255, 255), 48.0f);
        
        // 绘制关卡列表
        float yOffset = 200.0f;
        for (int i = 1; i <= 5; ++i) {
            std::wstring levelText = L"关卡 " + std::to_wstring(i);
            
            // 根据关卡解锁状态设置颜色（默认解锁前3关）
            ColorF color = (i <= 3) ? ColorF::FromRGB(0, 255, 0) : ColorF::FromRGB(255, 0, 0);
            
            // 绘制关卡名称
            context->DrawText(levelText, PointF(400, yOffset), color, 32.0f);
            
            // 绘制关卡难度
            if (i <= 3) {
                float difficulty = 1.0f + (i - 1) * 0.5f;
                std::wstring difficultyText = L"难度: " + std::to_wstring(static_cast<int>(difficulty * 100)) + L"%";
                context->DrawText(difficultyText, PointF(400, yOffset + 40), ColorF::FromRGB(255, 255, 255), 24.0f);
            }
            
            yOffset += 100.0f;
        }
        
        // 绘制提示信息
        context->DrawText(L"按数字键选择关卡", PointF(400, 600), ColorF::FromRGB(255, 255, 255), 24.0f);
        context->DrawText(L"按ESC返回", PointF(400, 650), ColorF::FromRGB(255, 255, 255), 24.0f);
    }
    
    // 更新视图
    void Update(float deltaTime) override {
        // 更新逻辑
    }
};
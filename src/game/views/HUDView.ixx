// HUDView.ixx
export module StarSurvivor.Game.Views:HUDView;

import Framework;
import :BaseView;
import StarSurvivor.Systems.GameManagerSystem;
import StarSurvivor.Components.PlayerShipComponent;
import StarSurvivor.Components.PropertyComponent;

export class HUDView : public BaseView {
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
        
        // 获取游戏状态
        auto gameManager = coordinator.GetSystemManager().GetSystem<GameManagerSystem>();
        auto gameState = gameManager ? gameManager->GetGlobalGameState() : nullptr;
        
        // 绘制游戏信息HUD
        if (gameState) {
            // 绘制分数
            std::wstring scoreText = L"Score: " + std::to_wstring(static_cast<int>(gameState->score));
            context->DrawText(scoreText, PointF(windowWidth - 150.0f, 20.0f), ColorF::FromRGB(255, 255, 255), 24.0f);
            
            // 绘制游戏时间
            int minutes = static_cast<int>(gameState->gameTime / 60.0f);
            int seconds = static_cast<int>(gameState->gameTime) % 60;
            std::wstring timeText = L"Time: " + std::to_wstring(minutes) + L":" + (seconds < 10 ? L"0" : L"") + std::to_wstring(seconds);
            context->DrawText(timeText, PointF(windowWidth - 150.0f, 50.0f), ColorF::FromRGB(255, 255, 255), 24.0f);
            
            // 绘制难度
            std::wstring difficultyText = L"Difficulty: " + std::to_wstring(static_cast<int>(gameState->difficulty * 100)) + L"%";
            context->DrawText(difficultyText, PointF(windowWidth - 150.0f, 80.0f), ColorF::FromRGB(255, 255, 255), 24.0f);
        }
        
        // 绘制玩家信息HUD
        // 查找玩家实体
        auto playerEntities = coordinator.GetEntitiesWithComponents<PlayerShipComponent, PropertyComponent>();
        if (!playerEntities.empty()) {
            auto playerEntity = playerEntities[0];
            auto propertyComponent = coordinator.GetComponent<PropertyComponent>(playerEntity);
            
            // 检查是否有健康属性
            if (propertyComponent->HasProperty(PropertyType::Health)) {
                float healthCurrent = propertyComponent->GetCurrentValue(PropertyType::Health);
                float healthMax = propertyComponent->GetMaxValue(PropertyType::Health);
                float healthPercentage = healthCurrent / healthMax;
                
                // 绘制血条
                float healthBarWidth = 300.0f;
                float healthBarHeight = 20.0f;
                
                // 血条背景
                context->FillRectangle(RectF(20.0f, 20.0f, 20 + healthBarWidth, 20 + healthBarHeight), ColorF::FromRGB(50, 50, 50));
                // 血条填充
                context->FillRectangle(RectF(20.0f, 20.0f, 20 + healthBarWidth * healthPercentage, 20 + healthBarHeight), ColorF::FromRGB(255, 50, 50));
                // 血条边框
                context->DrawRectangle(RectF(20.0f, 20.0f, 20 + healthBarWidth, 20 + healthBarHeight), ColorF::FromRGB(200, 200, 200), 2.0f);
                // 血条文本
                std::wstring healthText = L"Health: " + std::to_wstring(static_cast<int>(healthCurrent)) + L"/" + std::to_wstring(static_cast<int>(healthMax));
                context->DrawText(healthText, PointF(20.0f, 20.0f), ColorF::FromRGB(255, 255, 255), 18.0f);
            }
            
            // 检查是否有能量属性
            if (propertyComponent->HasProperty(PropertyType::Energy)) {
                float energyCurrent = propertyComponent->GetCurrentValue(PropertyType::Energy);
                float energyMax = propertyComponent->GetMaxValue(PropertyType::Energy);
                float energyPercentage = energyCurrent / energyMax;
                
                // 绘制能量条
                float energyBarWidth = 300.0f;
                float energyBarHeight = 20.0f;
                
                // 能量条背景
                context->FillRectangle(RectF(20.0f, 50.0f, 20 + energyBarWidth, 50 + energyBarHeight), ColorF::FromRGB(50, 50, 50));
                // 能量条填充
                context->FillRectangle(RectF(20.0f, 50.0f, 20 + energyBarWidth * energyPercentage, 50 + energyBarHeight), ColorF::FromRGB(50, 150, 255));
                // 能量条边框
                context->DrawRectangle(RectF(20.0f, 50.0f, 20 + energyBarWidth, 50 + energyBarHeight), ColorF::FromRGB(200, 200, 200), 2.0f);
                // 能量条文本
                std::wstring energyText = L"Energy: " + std::to_wstring(static_cast<int>(energyCurrent)) + L"/" + std::to_wstring(static_cast<int>(energyMax));
                context->DrawText(energyText, PointF(20.0f, 50.0f), ColorF::FromRGB(255, 255, 255), 18.0f);
            }
        }
        
        BaseView::Render(context, coordinator);
        // 这里可以添加更多HUD元素，比如：
        // - 武器信息
        // - 技能冷却
        // - 升级提示
        // - 小地图
        // - 任务目标
    }
    
    // 更新视图
    void Update(float deltaTime) override {
        // 更新逻辑
    }
    
    // 窗口大小变化处理
    void Resize(int width, int height) override {
        SetPosition({0.0f, 0.0f});
        SetSize({(float)width, (float)height});
    }
};
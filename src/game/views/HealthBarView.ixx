// HealthBarView.ixx
export module StarSurvivor.Game.Views.HealthBarView;

import Framework;
import StarSurvivor.Game.Views.BaseView;
import StarSurvivor.Components.PropertyComponent;
import StarSurvivor.Components.TransformComponent;
import StarSurvivor.Components.CameraComponent;
import StarSurvivor.Components.EnemyComponent;
import StarSurvivor.Components.BossComponent;

// 血条视图
export class HealthBarView : public BaseView {
public:
    void Initialize() override {
        // 初始化血条相关参数
        healthBarHeight = 4.0f;
        healthBarPadding = 2.0f;
        bossHealthBarHeight = 8.0f;
        bossHealthBarPadding = 4.0f;
    }
    
    void Render(WinRTGraphicsContext* context, ECS::Coordinator& coordinator) override {
        // 使用传入的ECS协调器
        
        // 获取相机实体（假设只有一个相机）
        auto cameraEntities = coordinator.GetEntitiesWithComponents<CameraComponent>();
        if (cameraEntities.empty()) return;
        
        auto cameraEntity = cameraEntities[0];
        auto camera = coordinator.GetComponent<CameraComponent>(cameraEntity);
        
        // 渲染敌人血条
        RenderEnemyHealthBars(context, coordinator, camera);
        
        // 渲染Boss血条
        RenderBossHealthBars(context, coordinator, camera);
        
        // 渲染子视图
        for (auto& child : GetChildren()) {
            if (child->IsVisible()) {
                child->Render(context, coordinator);
            }
        }
    }
    
private:
    void RenderEnemyHealthBars(WinRTGraphicsContext* context, ECS::Coordinator& coordinator, std::shared_ptr<CameraComponent> camera) {
        // 获取所有有PropertyComponent和EnemyComponent的实体
        auto enemyEntities = coordinator.GetEntitiesWithComponents<PropertyComponent, EnemyComponent, TransformComponent>();
        
        for (auto entity : enemyEntities) {
            auto property = coordinator.GetComponent<PropertyComponent>(entity);
            auto transform = coordinator.GetComponent<TransformComponent>(entity);
            
            // 检查是否有Health属性
            if (!property->HasProperty(PropertyType::Health)) continue;
            
            // 获取健康值
            float currentHealth = property->GetCurrentValue(PropertyType::Health);
            float maxHealth = property->GetMaxValue(PropertyType::Health);
            
            // 计算血条百分比
            float healthPercent = currentHealth / maxHealth;
            if (healthPercent <= 0.0f) continue;
            
            // 计算血条位置（在敌人上方）
            PointF worldPos = transform->position;
            worldPos.y -= 20.0f; // 血条在敌人上方
            
            // 转换到屏幕坐标
            PointF screenPos = camera->WorldToScreen(worldPos);
            
            // 计算血条大小
            float healthBarWidth = 60.0f;
            float barLeft = screenPos.x - healthBarWidth / 2;
            float barTop = screenPos.y - healthBarHeight / 2;
            
            // 绘制血条背景
            context->FillRectangle(RectF(barLeft - healthBarPadding, barTop - healthBarPadding, 
                                         barLeft + healthBarWidth + healthBarPadding, barTop + healthBarHeight + healthBarPadding), 
                                  ColorF::FromRGB(0, 0, 0));
            
            // 绘制血条
            context->FillRectangle(RectF(barLeft, barTop, barLeft + healthBarWidth * healthPercent, barTop + healthBarHeight), 
                                  ColorF::FromRGB(255, 0, 0));
        }
    }
    
    void RenderBossHealthBars(WinRTGraphicsContext* context, ECS::Coordinator& coordinator, std::shared_ptr<CameraComponent> camera) {
        // 获取所有有PropertyComponent和BossComponent的实体
        auto bossEntities = coordinator.GetEntitiesWithComponents<PropertyComponent, BossComponent, TransformComponent>();
        
        for (auto entity : bossEntities) {
            auto property = coordinator.GetComponent<PropertyComponent>(entity);
            auto transform = coordinator.GetComponent<TransformComponent>(entity);
            
            // 检查是否有Health属性
            if (!property->HasProperty(PropertyType::Health)) continue;
            
            // 获取健康值
            float currentHealth = property->GetCurrentValue(PropertyType::Health);
            float maxHealth = property->GetMaxValue(PropertyType::Health);
            
            // 计算血条百分比
            float healthPercent = currentHealth / maxHealth;
            if (healthPercent <= 0.0f) continue;
            
            // 计算血条位置（在Boss上方）
            PointF worldPos = transform->position;
            worldPos.y -= 40.0f; // 血条在Boss上方
            
            // 转换到屏幕坐标
            PointF screenPos = camera->WorldToScreen(worldPos);
            
            // 计算血条大小（Boss血条更大）
            float healthBarWidth = 150.0f;
            float barLeft = screenPos.x - healthBarWidth / 2;
            float barTop = screenPos.y - bossHealthBarHeight / 2;
            
            // 绘制血条背景
            context->FillRectangle(RectF(barLeft - bossHealthBarPadding, barTop - bossHealthBarPadding, 
                                         barLeft + healthBarWidth + bossHealthBarPadding, barTop + bossHealthBarHeight + bossHealthBarPadding), 
                                  ColorF::FromRGB(0, 0, 0));
            
            // 绘制血条
            context->FillRectangle(RectF(barLeft, barTop, barLeft + healthBarWidth * healthPercent, barTop + bossHealthBarHeight), 
                                  ColorF::FromRGB(255, 165, 0)); // Boss血条使用橙色
        }
    }
    
private:
    float healthBarHeight;
    float healthBarPadding;
    float bossHealthBarHeight;
    float bossHealthBarPadding;
};

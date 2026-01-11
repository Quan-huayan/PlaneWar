// RenderSystem.h (修改版)
export module StarSurvivor.Systems.RenderSystem;

import <algorithm>;

import Framework;
import StarSurvivor.Components.TransformComponent;
import StarSurvivor.Components.SpriteComponent;
import StarSurvivor.Components.CameraComponent;

export class RenderSystem : public ECS::System {
public:
    void Initialize() override {
        RequireComponent<TransformComponent>();
        RequireComponent<SpriteComponent>();
    }
    
    void Update(float deltaTime) override {
        // 更新动画资源
        for (auto entity : GetEntities()) {
            if (auto sprite = ECS::GetCoordinator().GetComponent<SpriteComponent>(entity)) {
                if (auto asset = sprite->GetResource()) {
                    if (asset->GetType() == ResourceType::Animation) {
                        auto animAsset = std::dynamic_pointer_cast<AnimationResource>(asset);
                        if (animAsset) {
                            animAsset->Update(deltaTime);
                        }
                    }
                }
            }
        }
    }
    
    void Render(WinRTGraphicsContext* context, std::shared_ptr<CameraComponent> camera) {
        if (!context) return;
        
        // 获取所有需要渲染的实体
        auto entities = GetEntities();
        
        // 按渲染顺序排序
        std::vector<std::pair<ECS::EntityID, int>> sortedEntities;
        for (auto entityID : entities) {
            if (auto sprite = ECS::GetCoordinator().GetComponent<SpriteComponent>(entityID)) {
                if (sprite->IsVisible()) {
                    sortedEntities.emplace_back(entityID, sprite->GetRenderOrder());
                }
            }
        }
        
        std::sort(sortedEntities.begin(), sortedEntities.end(),
            [](const auto& a, const auto& b) {
                return a.second < b.second;
            });
        
        // 绘制每个实体
        for (auto [entityID, order] : sortedEntities) {
            auto sprite = ECS::GetCoordinator().GetComponent<SpriteComponent>(entityID);
            auto transform = ECS::GetCoordinator().GetComponent<TransformComponent>(entityID);
            
            if (!sprite || !transform) continue;
            
            // 计算屏幕位置
            PointF worldPos = transform->GetScreenPosition();
            PointF screenPos = camera ? camera->WorldToScreen(worldPos) : worldPos;
            
            // 创建绘制矩形
            RectF renderDestRect(
                - sprite->GetSize().width / 2,
                - sprite->GetSize().height / 2,
                + sprite->GetSize().width / 2,
                + sprite->GetSize().height / 2
            );
            RectF destRect(
                screenPos.x - sprite->GetSize().width / 2,
                screenPos.y - sprite->GetSize().height / 2,
                screenPos.x + sprite->GetSize().width / 2,
                screenPos.y + sprite->GetSize().height / 2
            );
            
            // 检查是否在视口内
            if (camera && !camera->IsInView(destRect)) continue;

            context->StartTransform(SimpleTransform(transform->scale.x,transform->scale.y,transform->rotation,screenPos));
            
            // 渲染精灵
            sprite->Render(context, 
                RectF(renderDestRect.left, renderDestRect.top, renderDestRect.right, renderDestRect.bottom));
            
            context->EndTransform();
        }
    }
};
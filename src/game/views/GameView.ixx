export module StarSurvivor.Game.Views.GameView;

import Framework;
import StarSurvivor.Components.CameraComponent;
import StarSurvivor.Systems.RenderSystem;
import StarSurvivor.Game.Views.BaseView;

export class GameView : public BaseView {
public:
    GameView(std::shared_ptr<CameraComponent>&& camera) : camera(camera) {}
    // 渲染视图
    void Render(WinRTGraphicsContext* context, ECS::Coordinator& coordinator) override {
        coordinator.GetSystemManager().GetSystem<RenderSystem>()->Render(context, camera);
    }
    
    // 更新视图
    virtual void Update(float deltaTime) {}
    
    // 隐藏视图
    virtual void Hide() {}
private:
    std::shared_ptr<CameraComponent> camera;
};
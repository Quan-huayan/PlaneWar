// StoryScene.ixx — 剧情场景（Story 系统接入主循环）
export module StarSurvivor.Game.Scenes:StoryScene;

import Framework.Platform;
import Logger;
import Framework;
import GameFramework.Scene;
import GameFramework;
import GameFramework.Input.Events;
import StarSurvivor.Events;
import StarSurvivor.Systems.StorySystem;
import StarSurvivor.Game.Views;

// 剧情场景类
export class StoryScene : public Scene {
public:
    StoryScene() : Scene("StoryScene") {}

    bool Initialize() override {
        LogInfo("初始化剧情场景...");

        // 注册剧情视图到视图管理器
        auto& viewManager = ViewManager::GetInstance();
        storyView = viewManager.RegisterView<StoryView>(ViewManager::ViewLayer::UI);
        if (storyView) {
            storyView->SetPosition({50.0f, 650.0f});
            storyView->SetSize({1100.0f, 220.0f});
        }

        // 获取剧情系统（单例）
        storySystem = &StorySystem::GetInstance();

        // 输入：空格/回车推进对话
        auto& systemManager = ECS::GetCoordinator().GetSystemManager();
        if (auto inputSystem = systemManager.GetSystem<InputSystem>()) {
            inputSystem->SubscribeToKeyInputEvent([this](int keyCode) -> bool {
                if (IsActive() && (keyCode == VK_SPACE || keyCode == VK_RETURN)) {
                    storySystem->HandleInput(0, 0, true);
                }
                return true;
            });
        }

        // 鼠标点击推进/选择（单次订阅常驻：不取消订阅，避免误删 UISystem 的鼠标订阅）
        if (!mouseSubscribed) {
            ECS::GetCoordinator().GetEventManager().Subscribe<MouseClickEvent>(
                [this](ECS::EntityID, std::shared_ptr<MouseClickEvent> event) {
                    if (IsActive()) {
                        storySystem->HandleInput(event->x, event->y, true);
                    }
                });
            mouseSubscribed = true;
        }

        return true;
    }

    void Update(float deltaTime) override {
        storySystem->Update(deltaTime);
        Scene::Update(deltaTime);
    }

    void RenderUI(WinRTGraphicsContext* context) override {
        storySystem->Render(context);
    }

    void OnActivated() override {
        LogInfo("剧情场景被激活");
        if (storyView) {
            storyView->SetVisible(true);
        }
        // 首次进入时开始默认剧情
        if (!storySystem->IsActive()) {
            storySystem->StartStory("intro_story");
        }
    }

    void OnUnactivated() override {
        LogInfo("剧情场景被取消激活");
        if (storyView) {
            storyView->SetVisible(false);
        }
    }

    void Destroy() override {
        LogInfo("清理剧情场景资源...");
        // 事件订阅保持常驻（单次订阅，见 Initialize），不在此取消
    }

private:
    std::shared_ptr<StoryView> storyView = nullptr;
    StorySystem* storySystem = nullptr;
    bool mouseSubscribed = false;
};

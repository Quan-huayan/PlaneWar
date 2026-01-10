module;

#include "../../pch.h"

module Framework.Scene;
import StarSurvivor.Systems.UISystem;
import StarSurvivor.Systems.RenderSystem;
import StarSurvivor.Components.TransformComponent;
import StarSurvivor.Components.CameraComponent;
import StarSurvivor.Components.CollisionComponent;
import StarSurvivor.Components.ScriptComponent;
import StarSurvivor.Components.SpriteComponent;
import StarSurvivor.Components.AnimationComponent;
import StarSurvivor.Components.PhysicsComponent;
import StarSurvivor.Components.NodeComponent;
import StarSurvivor.Events;


// 场景类
bool Scene::BaseInitialize()
{
    // 创建主摄像机
    mainCamera = CreateMainCamera();
    
    // 创建根节点
    root = GameObject::Create("Root");

    return this->Initialize();
}

void Scene::Update(float deltaTime) {
}

void Scene::Render(WinRTGraphicsContext* context)
{
    // UI 渲染
    ECS::GetCoordinator().GetSystemManager().GetSystem<UISystem>()->Show(context);
}

GameObject Scene::CreateGameObject(const std::string& name) {
    GameObject obj = GameObject::Create(name);
    
    // 设置父节点为场景根节点
    obj.SetParent(root);
    
    gameObjects.push_back(obj);
    return obj;
}

GameObject Scene::CreateSprite(const std::string& name, const ColorF& color, float width, float height) {
    GameObject obj = GameObject::CreateWithSprite(name, color, width, height);
    obj.SetParent(root);
    gameObjects.push_back(obj);
    return obj;
}

void Scene::DestroyGameObject(GameObject obj) {
    obj.Destroy();
    
    // 从列表中移除
    gameObjects.erase(
        std::remove_if(gameObjects.begin(), gameObjects.end(),
            [obj](const GameObject& item) {
                return item == obj;
            }),
        gameObjects.end()
    );
}

GameObject Scene::FindGameObject(const std::string& name) {
    for (auto& obj : gameObjects) {
        if (obj.GetName() == name) {
            return obj;
        }
    }
    return GameObject();
}

std::vector<GameObject> Scene::FindGameObjectsWithTag(const std::string& tag) {
    std::vector<GameObject> result;
    for (auto& obj : gameObjects) {
        if (obj.GetTag() == tag) {
            result.push_back(obj);
        }
    }
    return result;
}

GameObject Scene::GetMainCamera() { return mainCamera; }
GameObject Scene::GetRoot() { return root; }

void Scene::SetDebugMode(bool debug) { showDebug = debug; }
bool Scene::GetDebugMode() const { return showDebug; }

std::string Scene::GetName() const { return name; }

void Scene::Clear() {
    // 销毁所有游戏对象
    for (auto& obj : gameObjects) {
        obj.Destroy();
    }
    gameObjects.clear();
    
    // 重置根节点和主摄像机
    root = GameObject();
    mainCamera = GameObject();
}

GameObject Scene::CreateMainCamera() {
    GameObject camera = GameObject::Create("MainCamera");
    camera.AddComponent<CameraComponent>()->isMainCamera = true;
    camera.AddComponent<TransformComponent>()->SetPosition({400, 300});
    camera.GetComponent<CameraComponent>()->SetViewport(0, 0, WINDOW_WIDTH, WINDOW_HEIGHT);
    return camera;
}

void Scene::DrawDebugInfo(WinRTGraphicsContext* context, CameraComponent* camera) {
    if (!camera) return;
    
    // 绘制碰撞框
    auto entities = ECS::GetCoordinator().GetEntitiesWithComponents<CollisionComponent, TransformComponent>();
    
    for (auto entityID : entities) {
        auto collider = ECS::GetCoordinator().GetComponent<CollisionComponent>(entityID);
        auto transform = ECS::GetCoordinator().GetComponent<TransformComponent>(entityID);
        
        if (!collider || !transform) continue;
        
        RectF worldRect = collider->GetWorldRect();
        PointF screenPos1 = camera->WorldToScreen(PointF(worldRect.left, worldRect.top));
        PointF screenPos2 = camera->WorldToScreen(PointF(worldRect.right, worldRect.bottom));
        
        RectF screenRect(screenPos1.x, screenPos1.y, screenPos2.x, screenPos2.y);
        
        // 绘制碰撞框（红色表示触发器，绿色表示碰撞器）
        ColorF color = collider->isTrigger ? 
            ColorF::FromRGB(255, 0, 0, 0.5f) : 
            ColorF::FromRGB(0, 255, 0, 0.5f);
        
        context->DrawRectangle(screenRect, color, 2.0f);
    }
}

Scene* SceneManager::GetScene(const std::string& name) {
    auto it = scenes.find(name);
    if (it != scenes.end()) {
        return it->second.get();
    }
    return nullptr;
}

void SceneManager::RemoveScene(const std::string& name) {
    scenes.erase(name);
}

void SceneManager::SetActiveScene(const std::string& name) {
    if(activeScene)
    {
        activeScene->Unactivate();
    }
    activeScene = GetScene(name);
    activeScene -> Activate();
    // 触发场景切换事件
    if (activeScene) {
        ECS::GetCoordinator().GetEventManager().Emit<SceneChangeEvent>(0,name);
    }
}

Scene* SceneManager::GetActiveScene() {
    return activeScene;
}

void SceneManager::Update(float deltaTime) {
    if (activeScene) {
        activeScene->Update(deltaTime);
    }
}

void SceneManager::Render(WinRTGraphicsContext* context) {
    if (activeScene && context) {
        activeScene->Render(context);
    }
}

bool SceneManager::IsSceneLoaded(const std::string& name) const {
    return scenes.find(name) != scenes.end();
}

void SceneManager::UnloadUnusedScenes() {
    std::vector<std::string> scenesToRemove;
    
    for (const auto& [name, scene] : scenes) {
        if (scene.get() != activeScene) {
            scenesToRemove.push_back(name);
        }
    }
    
    for (const auto& name : scenesToRemove) {
        // 释放场景资源
        ReleaseSceneResources(name);
        scenes.erase(name);
    }
}

void SceneManager::PreloadSceneResources(const std::string& sceneName) {
    // 这里可以根据场景名称预加载相应的资源
    // 例如：纹理、音频、模型等
    // 实际实现需要根据项目的资源管理系统来调整
    auto scene = GetScene(sceneName);
    if (scene) {
        // 示例：预加载场景中可能使用的资源
        // ResourceManager::GetInstance().PreloadTexture("scene_" + sceneName + "_background");
        // ResourceManager::GetInstance().PreloadSound("scene_" + sceneName + "_music");
    }
}

void SceneManager::ReleaseSceneResources(const std::string& sceneName) {
    // 这里可以根据场景名称释放相应的资源
    // 实际实现需要根据项目的资源管理系统来调整
    // 示例：释放场景中使用的资源
    // ResourceManager::GetInstance().UnloadTexture("scene_" + sceneName + "_background");
    // ResourceManager::GetInstance().UnloadSound("scene_" + sceneName + "_music");
}
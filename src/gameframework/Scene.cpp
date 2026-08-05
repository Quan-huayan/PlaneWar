module;


module GameFramework.Scene;
import Utils;
import Framework.Platform;
import Logger;
import GameFramework.Components.TransformComponent;
import GameFramework.Components.CameraComponent;
import GameFramework.Components.CollisionComponent;
import GameFramework.Components.ScriptComponent;
import GameFramework.Components.SpriteComponent;
import GameFramework.Components.AnimationComponent;
import GameFramework.Components.PhysicsComponent;
import GameFramework.Components.NodeComponent;

// 场景类
bool Scene::BaseInitialize()
{
    // 屏幕尺寸监听：相机视口随窗口缩放更新（先移除旧监听，兼容 RestartGame 重入）
    Screen::RemoveScreenSizeListener(screenSizeListenerId);
    screenSizeListenerId = Screen::AddScreenSizeListener([this](const Screen::ScreenSize& size) {
        if (auto cam = mainCamera.GetComponent<CameraComponent>()) {
            cam->SetViewport(0, 0, size.width, size.height);
        }
    });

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
    // 渲染分阶段：游戏内容 → UI，由具体场景分别实现
    RenderGame(context);
    RenderUI(context);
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

std::string Scene::GetName() const { return name; }

void Scene::Clear() {
    // 移除屏幕尺寸监听
    Screen::RemoveScreenSizeListener(screenSizeListenerId);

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
    const auto size = Screen::GetScreenSize();
    GameObject camera = GameObject::Create("MainCamera");
    camera.AddComponent<CameraComponent>()->isMainCamera = true;
    camera.AddComponent<TransformComponent>()->SetPosition({size.width / 2.0f, size.height / 2.0f});
    camera.GetComponent<CameraComponent>()->SetViewport(0, 0, size.width, size.height);
    return camera;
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
        activeScene->Deactivate();
    }
    activeScene.reset(GetScene(name));
    activeScene -> Activate();
    if (activeScene) {
        LogInfo("场景切换到: " + name);
    }
}

Scene* SceneManager::GetActiveScene() {
    return activeScene.get();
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
        if (scene.get() != activeScene.get()) {
            scenesToRemove.push_back(name);
        }
    }

    for (const auto& name : scenesToRemove) {
        scenes.erase(name);
    }
}
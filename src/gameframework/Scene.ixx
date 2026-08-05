// SceneFramework.h
export module GameFramework.Scene;

import std;

import Utils;
import Framework;
import GameFramework.Screen;
import GameFramework.GameObject;
import GameFramework.Components.CameraComponent;

// 场景类
export class Scene {
public:
    virtual ~Scene() = default;
    Scene(const std::string& name) : name(name) {}
    
    bool BaseInitialize();
    virtual void Update(float deltaTime);
    void Render(WinRTGraphicsContext* context);
    // 渲染分阶段：游戏内容渲染与 UI 渲染由具体场景分别实现
    virtual void RenderGame(WinRTGraphicsContext* context) {}
    virtual void RenderUI(WinRTGraphicsContext* context) {}
    virtual void Destroy() = 0;
    virtual void OnActivated() = 0;
    virtual void OnUnactivated() = 0;
    bool IsActive() { return isActive; }
    void Activate()
    {
        isActive = true;
        OnActivated();
    }
    void Deactivate()
    {
        isActive = false;
        OnUnactivated();
    }

public:
    GameObject CreateGameObject(const std::string& name = "GameObject");
    
    GameObject CreateSprite(const std::string& name, const ColorF& color, float width, float height);
    
    void DestroyGameObject(GameObject obj);
    GameObject FindGameObject(const std::string& name);
    std::vector<GameObject> FindGameObjectsWithTag(const std::string& tag);
    template<typename T>
    std::vector<GameObject> FindGameObjectsWithComponent() {
        std::vector<GameObject> result;
        auto entities = ECS::GetCoordinator().GetEntitiesWithComponents<T>();
        for (auto entityID : entities) {
            result.push_back(GameObject(entityID));
        }
        return result;
    }

    GameObject GetMainCamera();
    GameObject GetRoot();
    std::string GetName() const;
    void Clear();

protected:
    virtual bool Initialize() = 0;
private:
    GameObject CreateMainCamera();

    // 屏幕尺寸监听（相机视口随窗口缩放更新；BaseInitialize 注册 / Clear 移除）
    Screen::ListenerID screenSizeListenerId = 0;

    std::string name;
    std::vector<GameObject> gameObjects;
    GameObject root;
    GameObject mainCamera;
    bool isActive = false;
};

// 场景管理器
export class SceneManager {
public:
    // 创建特定类型的场景（模板方法）
    template<typename T, typename... Args>
    T* CreateScene(const std::string& name, Args&&... args) {
        auto scene = std::make_unique<T>(std::forward<Args>(args)...);
        scene->BaseInitialize();
        auto scenePtr = scene.get();
        scenes[name] = std::move(scene);
        return scenePtr;
    }
    
    Scene* GetScene(const std::string& name);
    void RemoveScene(const std::string& name);
    void SetActiveScene(const std::string& name);
    Scene* GetActiveScene();
    void Update(float deltaTime);
    void Render(WinRTGraphicsContext* context);
    
    // 场景预加载功能
    template<typename T, typename... Args>
    void PreloadScene(const std::string& name, Args&&... args) {
        if (scenes.find(name) == scenes.end()) {
            auto scene = std::make_unique<T>(std::forward<Args>(args)...);
            scenes[name] = std::move(scene);
        }
    }

    // 检查场景是否已加载
    bool IsSceneLoaded(const std::string& name) const;

    // 卸载未使用的场景
    void UnloadUnusedScenes();

private:
    std::unordered_map<std::string, std::unique_ptr<Scene>> scenes;
    observer_ptr<Scene> activeScene = nullptr;
};
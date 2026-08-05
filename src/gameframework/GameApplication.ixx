// GameApplication.ixx
module;


export module GameFramework.GameApplication;
import Framework.Platform;

import std;

import Logger;
import Utils;
import Framework;
import GameFramework.Screen;
import GameFramework.Scene;
import GameFramework.GameObject;

// 游戏主类的抽象类（具体游戏继承，负责组件/系统注册与场景创建）
export class Game {
public:
    virtual ~Game() = default;
    virtual bool Initialize() = 0;
    // 输入转发钩子：由具体游戏转发给其输入系统
    virtual void OnKeyDown(int keyCode) {}
    virtual void OnKeyUp(int keyCode) {}
    virtual void OnMouseMove(int x, int y) {}
    virtual void OnMouseDown(int x, int y, int button) {}
    virtual void OnMouseUp(int x, int y, int button) {}
    // 窗口缩放钩子：由具体游戏通知视图层
    virtual void OnResize(int width, int height) {}
};

// 游戏框架主类：窗口/主循环/场景管理（系统注册由具体游戏完成）
export class GameApplication {
public:
    static GameApplication& GetInstance() {
        static GameApplication instance;
        return instance;
    }

    bool Initialize(GraphicsWindow& win, int width, int height, std::shared_ptr<Game> gameInstance) {
        window = &win;

        // 屏幕尺寸单一来源（游戏创建场景前设置；后续以 Resize 更新）
        Screen::SetScreenSize(static_cast<float>(width), static_cast<float>(height));

        // 初始化资源管理器
        ResourceManager::GetInstance().Initialize(window->GetGraphicsContext());
        ResourceLoader::GetInstance().Initialize(window->GetGraphicsContext());
        Resources::PreloadCommon();

        // 初始化ECS
        ECS::GetCoordinator().Initialize();

        // 初始化场景管理器
        sceneManager = std::make_unique<SceneManager>();

        // 初始化图形上下文在游戏框架之前完成
        //if (!graphicsContext.Initialize(hwnd)) { return false; }

        // 交换链取物理像素（配置为逻辑像素 × DPI 缩放系数）
        float scale = win.GetDpiScale();
        if (scale <= 0) scale = 1.0f;
        window->GetGraphicsContext()->Resize(
            static_cast<UINT>(std::lround(width * scale)),
            static_cast<UINT>(std::lround(height * scale)));

        // 初始化计时器
        lastTime = std::chrono::high_resolution_clock::now();
        window->SetTimer(10, &TimerProc); // 约60 FPS //这里必须是16ms，否则会出现果冻问题：V-SYNC.

        isInitialized = true;

        // 创建游戏实例
        game = gameInstance;

        return game->Initialize();
    }

    void Update() {
        if (!isInitialized) return;

        // 计算增量时间
        auto currentTime = std::chrono::high_resolution_clock::now();
        auto deltaTime = std::chrono::duration<float>(currentTime - lastTime).count();
        lastTime = currentTime;

        // 限制最大deltaTime
        if (deltaTime > 0.1f) {
            deltaTime = 0.1f;
        }

        // 更新场景
        sceneManager->Update(deltaTime);

        // 发送一个 PAINT 消息以触发渲染
        window->Invalidate();
    }

    void Render()
    {
        window->SetTimer(10, &TimerProc); //重新出发计时器确保不漏帧。
        sceneManager->Render(GetInstance().window->GetGraphicsContext());
    }

    // 窗口缩放（width/height 为逻辑像素；交换链已由 WM_SIZE 物理尺寸调整）
    void Resize(int width, int height) {
        // 屏幕尺寸单一来源（相机视口等经监听器跟随）
        Screen::SetScreenSize(static_cast<float>(width), static_cast<float>(height));
        // 通知游戏层视图窗口大小变化
        if (game) game->OnResize(width, height);
    }

    void Shutdown() {
        if (!isInitialized) return;

        // 清空场景
        if (auto currentScene = GetCurrentScene()) {
            currentScene->Clear();
        }

        isInitialized = false;
    }

    // 输入转发：交给游戏实例处理
    void OnKeyDown(int keyCode) {
        game->OnKeyDown(keyCode);
    }

    void OnKeyUp(int keyCode) {
        game->OnKeyUp(keyCode);
    }

    void OnMouseMove(int x, int y) {
        game->OnMouseMove(x, y);
    }

    void OnMouseDown(int x, int y, int button) {
        game->OnMouseDown(x, y, button);
    }

    void OnMouseUp(int x, int y, int button) {
        game->OnMouseUp(x, y, button);
    }

    void LoadScene(const std::string& name) {
        sceneManager->SetActiveScene(name);
    }

    Scene* GetCurrentScene() {
        return sceneManager->GetActiveScene();
    }

    // 游戏对象管理
    GameObject CreateGameObject(const std::string& name = "GameObject") {
        if (auto currentScene = GetCurrentScene()) {
            return currentScene->CreateGameObject(name);
        }
        return GameObject();
    }

    GameObject CreateSprite(const std::string& name, const ColorF& color, float width, float height) {
        if (auto currentScene = GetCurrentScene()) {
            return currentScene->CreateSprite(name, color, width, height);
        }
        return GameObject();
    }

    // 获取场景管理器
    SceneManager& GetSceneManager() { return *sceneManager; }

    // 窗口管理
    void SetWindowPosition(int x, int y) {
        if (window) {
            window->SetPosition(x, y);
        }
    }

public:
    // 游戏循环
    static void __stdcall TimerProc(HWND hwnd, UINT uMsg, UINT_PTR idEvent, DWORD dwTime) {
        GetInstance().Update();
    }

private:
    GameApplication() = default;

    GraphicsWindow* window = nullptr;

    // 场景管理器
    std::unique_ptr<SceneManager> sceneManager;

    std::chrono::high_resolution_clock::time_point lastTime;
    bool isInitialized = false;

    std::shared_ptr<Game> game = nullptr;// 游戏实例，它应该负责游戏流程和场景切换
};

// 全局访问器
export inline GameApplication& GetGameApplication() {
    return GameApplication::GetInstance();
}

module;


export module StarSurvivor.Window;
import Framework.Platform;

import std;

import StarSurvivor.Game;
import StarSurvivor.Game.Config;
import Framework;
import GameFramework;
import Logger;

export class StarSurvivorWindow : public GraphicsWindow {
public:
    void OnCreate() override {
        // 初始化游戏框架（尺寸来自配置，缺省与平台常量一致）
        const auto& gameConfig = ConfigManager::GetInstance().GetConfig();
        gameInstance = std::make_shared<StarSurvivorGame>();
        if (!GetGameApplication().Initialize(*this, gameConfig.windowWidth, gameConfig.windowHeight, gameInstance)) {
            MessageBox(GetHandle(), L"Failed to initialize game framework!", L"Error", MB_OK);
            Close();
            return;
        }

        // 无边框全屏（配置驱动；窗口尚隐藏，首个 WM_SIZE 在 Show 时到达）
        if (gameConfig.fullscreen) {
            SetFullscreen(true);
        }

        // 渲染配置：垂直同步 + 后处理效果
        GetGraphicsContext()->SetVSync(gameConfig.vsync);
        GetGraphicsContext()->SetPostProcessEffect(ParsePostProcessEffect(gameConfig.postProcess));

        // 设置随机种子
        std::srand(static_cast<unsigned int>(std::time(nullptr)));
        
        // 设置窗口标题
        SetWindowText(GetHandle(), gameConfig.windowTitle.c_str());
    }

    void OnPaint() override {
        GetGameApplication().Render();
    }

    void OnResize(int width, int height) override {
        GetGameApplication().Resize(width, height);
    }

    void OnDestroy() override {
        // 关闭游戏框架
        GetGameApplication().Shutdown();
    }

    //输入事件类映射到框架
    void OnKeyDown(int keyCode) override {
        GetGameApplication().OnKeyDown(keyCode);
    }

    void OnKeyUp(int keyCode) override {
        GetGameApplication().OnKeyUp(keyCode);
    }

    void OnMouseMove(int x, int y) override {
        GetGameApplication().OnMouseMove(x, y);
    }

    void OnMouseDown(int x, int y, int button) override {
        GetGameApplication().OnMouseDown(x, y, button);
    }

    void OnMouseUp(int x, int y, int button) override {
        GetGameApplication().OnMouseUp(x, y, button);
    }

private:
    // 后处理效果字符串 → 枚举（未知值回退 None）
    static PostProcessEffect ParsePostProcessEffect(const std::string& name) {
        if (name == "grayscale") return PostProcessEffect::Grayscale;
        if (name == "vignette") return PostProcessEffect::Vignette;
        return PostProcessEffect::None;
    }

    std::shared_ptr<StarSurvivorGame> gameInstance = nullptr;
};
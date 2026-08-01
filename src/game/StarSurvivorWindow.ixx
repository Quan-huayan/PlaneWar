module;

#include "depend.h"
#include "macros.h"

export module StarSurvivor.Window;

import std;

import StarSurvivor.Game;
import Framework;
import GameFramework;
import Framework.Scene;
import Logger;

export class StarSurvivorWindow : public GraphicsWindow {
public:
    void OnCreate() override {
        // 初始化游戏框架
        gameInstance = std::make_shared<StarSurvivorGame>();
        if (!GetGameFramework().Initialize(*this, WINDOW_WIDTH, WINDOW_HEIGHT, gameInstance)) {
            MessageBox(GetHandle(), L"Failed to initialize game framework!", L"Error", MB_OK);
            Close();
            return;
        }
        
        GetGameFramework().RenderPrepare();
        
        // 设置随机种子
        srand(static_cast<unsigned int>(time(nullptr)));
        
        // 设置窗口标题
        SetWindowText(GetHandle(), L"星际幸存者 - Starway Survivor");
    }

    void OnPaint() override {
        GetGameFramework().Render();
    }

    void OnResize(int width, int height) override {
        GetGameFramework().Resize(width, height);
    }

    void OnDestroy() override {
        // 关闭游戏框架
        GetGameFramework().Shutdown();
    }

    //输入事件类映射到框架
    void OnKeyDown(int keyCode) override {
        GetGameFramework().GetInputSystem()->OnKeyDown(keyCode);
    }

    void OnKeyUp(int keyCode) override {
        GetGameFramework().GetInputSystem()->OnKeyUp(keyCode);
    }

    void OnMouseMove(int x, int y) override {
        GetGameFramework().GetInputSystem()->OnMouseMove(x, y);
    }

    void OnMouseDown(int x, int y, int button) override {
        GetGameFramework().GetInputSystem()->OnMouseDown(x, y, button);
    }

    void OnMouseUp(int x, int y, int button) override {
        GetGameFramework().GetInputSystem()->OnMouseUp(x, y, button);
    }

private:
    std::shared_ptr<StarSurvivorGame> gameInstance = nullptr;
};
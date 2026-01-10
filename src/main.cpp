// Main.cpp - 示例使用
module;
#include "pch.h"

module StarSurvivor;

import <filesystem>;
import <iostream>;
import Framework;
import Logger;
import StarSurvivor.Window;

// 程序入口
int WINAPI WinMain(HINSTANCE hInstance, HINSTANCE, LPSTR, int nCmdShow) {
    // 设置控制台窗口（用于调试输出）
    FILE* fDummy;
    freopen_s(&fDummy, "CONOUT$", "w", stdout);
    freopen_s(&fDummy, "CONIN$", "r", stdin);
    
    std::cout << "星际幸存者 (Starway Survivor) 启动中..." << std::endl;
    std::cout << "基于Win32 + WinRT + ECS框架" << std::endl;
    std::cout << "==================================" << std::endl;

    Logger::GetInstance().Initialize("CONOUT$", LogLevel::Trace);// 日志初始化
    
    // 初始化应用程序
    auto& app = GraphicsApplication::GetInstance();
    app.Initialize(hInstance);
    
    // 创建游戏窗口
    StarSurvivorWindow window;
    if (window.Create(L"星际幸存者", WINDOW_WIDTH, WINDOW_HEIGHT)) {
        window.Show();
        
        // 注册到应用程序
        app.RegisterWindow(&window);
        
        std::cout << "游戏窗口创建成功!" << std::endl;
        std::cout << "控制说明:" << std::endl;
        std::cout << "  WASD/方向键: 移动战机" << std::endl;
        std::cout << "  鼠标左键/空格: 射击" << std::endl;
        std::cout << "  F键: 特殊技能" << std::endl;
        std::cout << "  ESC: 暂停游戏" << std::endl;
        std::cout << "  R键: 重新开始" << std::endl;
        std::cout << "==================================" << std::endl;
        
        // 运行消息循环
        return app.Run();
    }
    
    std::cerr << "游戏窗口创建失败!" << std::endl;
    return -1;
}
// Main.cpp
module;


module StarSurvivor;
import Framework.Platform;

import std;

import Framework;
import Logger;
import StarSurvivor.Game.Config;
import StarSurvivor.Window;

// 程序入口
int __stdcall WinMain(HINSTANCE hInstance, HINSTANCE, LPSTR, int nCmdShow) {
    try {
        // DPI 感知必须在任何窗口/图形上下文创建之前设置（高分屏下逻辑像素 = DIP）
        if (!SetProcessDpiAwarenessContext(
                reinterpret_cast<DPI_AWARENESS_CONTEXT>(DPI_AWARENESS_CONTEXT_PER_MONITOR_AWARE_V2))) {
            SetProcessDPIAware();  // 回退：系统级 DPI 感知
        }

        std::cout << "星际幸存者 (Starway Survivor) 启动中..." << std::endl;
        std::cout << "基于Win32 + WinRT + ECS框架" << std::endl;
        std::cout << "==================================" << std::endl;

        Logger::GetInstance().Initialize("CONOUT$", LogLevel::Trace);// 日志初始化

        // 初始化应用程序
        auto& app = GraphicsApplication::GetInstance();
        app.Initialize(hInstance);

        // 创建游戏窗口（尺寸/标题来自配置，缺省与平台常量一致）
        const auto& gameConfig = ConfigManager::GetInstance().GetConfig();
        StarSurvivorWindow window;
        if (window.Create(gameConfig.windowTitle.c_str(), gameConfig.windowWidth, gameConfig.windowHeight)) {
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
    } catch (const std::exception& e) {
        // 顶层兜底：捕获未处理异常（含退出清理时的 system_error），打印后正常退出而非 abort
        std::cerr << "致命错误: " << e.what() << std::endl;
        return -1;
    } catch (...) {
        std::cerr << "未知致命错误" << std::endl;
        return -1;
    }
}
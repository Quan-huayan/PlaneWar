#pragma once

// 防止Windows头文件定义max和min宏
#define NOMINMAX

//Windows
#include <wrl.h>
#include <windows.h>
#include <windowsx.h>
#include <windows.ui.composition.h>
#include <windows.ui.composition.interop.h>
#include <windows.ui.composition.desktop.h>
#include <DispatcherQueue.h>
#include <wincodec.h>
#include <activation.h>
#include <DispatcherQueue.h>
#include <winrt/Windows.Foundation.h>

// Standard library
#include <algorithm>

// Audio
#include <mmdeviceapi.h>
#include <audioclient.h>
#include <avrt.h>
#include <mfidl.h>
#include <mfapi.h>
#include <mfreadwrite.h>

#pragma comment(lib, "avrt.lib")
#pragma comment(lib, "mfplat.lib")
#pragma comment(lib, "mfreadwrite.lib")
#pragma comment(lib, "mfuuid.lib")
#pragma comment(lib, "winmm.lib")

//DirectX
#include <d3d11.h>
#include <d3d11_4.h>
#include <d2d1_1.h>
#include <d2d1_2.h>
#include <d2d1_3.h>
#include <dxgi1_2.h>
#include <dwrite.h>

#pragma comment(lib, "d2d1.lib")
#pragma comment(lib, "dwrite.lib")

#include <regex>

// DLL export macros
#ifdef STAR_SURVIVOR_EXPORTS
    #define STAR_SURVIVOR_API __declspec(dllexport)
#else
    #define STAR_SURVIVOR_API __declspec(dllimport)
#endif

// Platform detection
#if defined(_WIN32) || defined(_WIN64)
    #define STAR_SURVIVOR_PLATFORM_WINDOWS 1
#elif defined(__linux__)
    #define STAR_SURVIVOR_PLATFORM_LINUX 1
#elif defined(__APPLE__)
    #define STAR_SURVIVOR_PLATFORM_MACOS 1
#endif

// Debug macros
#ifdef _DEBUG
    #define STAR_SURVIVOR_DEBUG 1
#else
    #define STAR_SURVIVOR_DEBUG 0
#endif

// Assertion macro
#include <cassert>
#define STAR_SURVIVOR_ASSERT(condition, message) \
    do { \
        if (!(condition)) { \
            assert((condition) && (message)); \
        } \
    } while(false)

// Logger macro

// Exception macro
#define THROW_IF(condition, message) ThrowIf(condition, message, std::source_location::current())
#define THROW_IF_FAILED(hr, message) ThrowIfFailed(hr, message, std::source_location::current())

// 便捷宏定义
#ifdef STAR_SURVIVOR_DEBUG
    #define LOG_TRACE(msg) Logger::GetInstance().Trace(msg, __FILE__, __LINE__)
    #define LOG_DEBUG(msg) Logger::GetInstance().Debug(msg, __FILE__, __LINE__)
    #define LOG_TRACE_FMT(fmt, ...) Logger::GetInstance().TraceFormat(__FILE__, __LINE__, fmt, ##__VA_ARGS__)
    #define LOG_DEBUG_FMT(fmt, ...) Logger::GetInstance().DebugFormat(__FILE__, __LINE__, fmt, ##__VA_ARGS__)
#else
    #define LOG_TRACE(msg)
    #define LOG_DEBUG(msg)
    #define LOG_TRACE_FMT(fmt, ...)
    #define LOG_DEBUG_FMT(fmt, ...)
#endif

#define LOG_INFO(msg) Logger::GetInstance().Info(msg, __FILE__, __LINE__)
#define LOG_WARNING(msg) Logger::GetInstance().Warning(msg, __FILE__, __LINE__)
#define LOG_ERROR(msg) Logger::GetInstance().Error(msg, __FILE__, __LINE__)
#define LOG_FATAL(msg) Logger::GetInstance().Fatal(msg, __FILE__, __LINE__)

#define LOG_INFO_FMT(fmt, ...) Logger::GetInstance().InfoFormat(__FILE__, __LINE__, fmt, ##__VA_ARGS__)
#define LOG_WARNING_FMT(fmt, ...) Logger::GetInstance().WarningFormat(__FILE__, __LINE__, fmt, ##__VA_ARGS__)
#define LOG_ERROR_FMT(fmt, ...) Logger::GetInstance().ErrorFormat(__FILE__, __LINE__, fmt, ##__VA_ARGS__)
#define LOG_FATAL_FMT(fmt, ...) Logger::GetInstance().FatalFormat(__FILE__, __LINE__, fmt, ##__VA_ARGS__)

// 流式日志宏
#ifdef STAR_SURVIVOR_DEBUG
    #define LOG_TRACE_STREAM Logger::GetInstance().LogStream(Logger::GetInstance(), LogLevel::Trace, __FILE__, __LINE__)
    #define LOG_DEBUG_STREAM Logger::GetInstance().LogStream(Logger::GetInstance(), LogLevel::Debug, __FILE__, __LINE__)
#else
    #define LOG_TRACE_STREAM if(false) Logger::GetInstance().LogStream
    #define LOG_DEBUG_STREAM if(false) Logger::GetInstance().LogStream
#endif

#define LOG_INFO_STREAM Logger::GetInstance().LogStream(Logger::GetInstance(), LogLevel::Info, __FILE__, __LINE__)
#define LOG_WARNING_STREAM Logger::GetInstance().LogStream(Logger::GetInstance(), LogLevel::Warning, __FILE__, __LINE__)
#define LOG_ERROR_STREAM Logger::GetInstance().LogStream(Logger::GetInstance(), LogLevel::Error, __FILE__, __LINE__)
#define LOG_FATAL_STREAM Logger::GetInstance().LogStream(Logger::GetInstance(), LogLevel::Fatal, __FILE__, __LINE__)

// 计时日志宏
#define LOG_TIME_START(y) std::chrono::steady_clock::time_point __log_clock_start__##y = std::chrono::steady_clock::now()
#define LOG_TIME_END(y,x) std::chrono::steady_clock::time_point __log_clock_end__##y = std::chrono::steady_clock::now(); \
    std::chrono::duration __log_time_span__##y = std::chrono::duration_cast<std::chrono::steady_clock::duration> (__log_clock_end__##y-__log_clock_start__##y); \
    y##_LOG_TRACE ( #x " Duration time: " + std::to_string(__log_time_span__##y.count()))

// Config : 1200*900
const int WINDOW_WIDTH = 1200;
const int WINDOW_HEIGHT = 900;
const int WINDOW_AUTO_EXPIRE_SCALE = 1.5;

const int STORY_MARGIN = 200;
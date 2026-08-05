// Platform.ixx — 全项目唯一允许在全局模块片段 include Windows 头文件的模块
// 所有 Windows 头文件在此聚合，模块接口以 export using / constexpr 重导出实际使用的符号
// 宏不跨模块传播：SUCCEEDED/FAILED/VK_*/MessageBox 等宏在此改造为 constexpr 函数/常量
module;

#include <cstdio>
#include <wrl.h>
#include <windows.h>
#include <windowsx.h>
#include <windows.ui.composition.h>
#include <windows.ui.composition.interop.h>
#include <windows.ui.composition.desktop.h>
#include <DispatcherQueue.h>
#include <wincodec.h>
#include <activation.h>
#include <winrt/Windows.Foundation.h>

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

// winuser.h 的 ANSI/Unicode 映射宏会污染 D2D 接口成员名（DrawText→DrawTextW），先取消
#undef DrawText

//DirectX
#include <d3d11.h>
#include <d3d11_4.h>
#include <d2d1_1.h>
#include <d2d1_2.h>
#include <d2d1_3.h>
#include <dxgi1_2.h>
#include <dwrite.h>
#include <d3dcompiler.h>

#pragma comment(lib, "d2d1.lib")
#pragma comment(lib, "dwrite.lib")
#pragma comment(lib, "windowscodecs.lib")
#pragma comment(lib, "d3dcompiler.lib")

// 宏 → constexpr 函数/常量（先取消定义，避免与模块内同名导出冲突）
#undef SUCCEEDED
#undef FAILED
#undef MessageBox
#undef SetWindowText
#undef MB_OK
#undef VK_ESCAPE
#undef VK_SPACE
#undef VK_RETURN
#undef VK_UP
#undef VK_DOWN
#undef VK_LEFT
#undef VK_RIGHT
#undef VK_OEM_COMMA
#undef VK_OEM_PERIOD
#undef S_OK
#undef S_FALSE
#undef E_FAIL
#undef E_NOINTERFACE
#undef E_OUTOFMEMORY
#undef E_INVALIDARG
#undef TRUE
#undef FALSE
#undef STD_OUTPUT_HANDLE
#undef D3D11_CREATE_DEVICE_DEBUG
#undef D3D11_CREATE_DEVICE_BGRA_SUPPORT
#undef D3D11_SDK_VERSION
#undef D3DCOMPILE_ENABLE_STRICTNESS
#undef D3DCOMPILE_DEBUG
#undef D3DCOMPILE_SKIP_OPTIMIZATION
#undef DXGI_ERROR_DEVICE_REMOVED
#undef DXGI_ERROR_DEVICE_RESET
#undef DXGI_MWA_NO_ALT_ENTER
#undef DXGI_MWA_NO_WINDOW_CHANGES
#undef DXGI_USAGE_RENDER_TARGET_OUTPUT
#undef GENERIC_READ
#undef CP_UTF8
#undef CLSCTX_ALL
#undef MF_VERSION
#undef FOREGROUND_BLUE
#undef FOREGROUND_GREEN
#undef FOREGROUND_RED
#undef FOREGROUND_INTENSITY
#undef BACKGROUND_RED
#undef GetModuleHandle
#undef LoadCursor
#undef RegisterClassEx
#undef CS_HREDRAW
#undef CS_VREDRAW
#undef COLOR_WINDOW
#undef WS_OVERLAPPEDWINDOW
#undef CW_USEDEFAULT
#undef SW_SHOW
#undef SW_HIDE
#undef SWP_NOSIZE
#undef SWP_NOZORDER
#undef WM_NCCREATE
#undef WM_CREATE
#undef GWLP_USERDATA
#undef SetWindowLongPtr
#undef GetWindowLongPtr
#undef DefWindowProc
#undef WM_PAINT
#undef WM_SIZE
#undef WM_MOUSEMOVE
#undef WM_LBUTTONDOWN
#undef WM_LBUTTONUP
#undef WM_KEYDOWN
#undef WM_KEYUP
#undef WM_DESTROY
#undef LOWORD
#undef HIWORD
#undef GET_X_LPARAM
#undef GET_Y_LPARAM
#undef GetMessage
#undef DispatchMessage
#undef PostMessage
#undef SendMessage
#undef LoadIcon
#undef HWND_TOP
#undef DPI_AWARENESS_CONTEXT_PER_MONITOR_AWARE_V2
#undef WS_POPUP
#undef SWP_FRAMECHANGED
#undef SWP_NOACTIVATE
#undef GWL_STYLE
#undef MONITOR_DEFAULTTONEAREST
#undef WM_DPICHANGED

export module Framework.Platform;

import std;

// 安全 CRT（全局片段 include 的 <cstdio> 不跨模块传播，显式重导出）
export using ::fopen_s;

export using ::uintptr_t;

// ==================== 常用 Win32 类型 ====================
export using ::HANDLE;
export using ::HWND;
export using ::HINSTANCE;
export using ::HMODULE;
export using ::LPSTR;
export using ::LPCWSTR;
export using ::LPWSTR;
export using ::LPVOID;
export using ::HRESULT;
export using ::BOOL;
export using ::BYTE;
export using ::WORD;
export using ::DWORD;
export using ::LONG;
export using ::ULONG;
export using ::UINT;
export using ::UINT32;
export using ::UINT_PTR;
export using ::WCHAR;
export using ::POINT;
export using ::SIZE;
export using ::RECT;
export using ::HDC;
export using ::LRESULT;
export using ::WPARAM;
export using ::LPARAM;
export using ::TIMERPROC;
export using ::MSG;
export using ::LONG_PTR;
export using ::CREATESTRUCT;
export using ::PAINTSTRUCT;
export using ::CONSOLE_SCREEN_BUFFER_INFO;
export using ::WNDCLASS;
export using ::WNDCLASSEX;
// d2d1helper.h 全局命名空间的矩阵乘法运算符
export using ::operator*;

// WRL 智能指针
export using Microsoft::WRL::ComPtr;

// D2D 辅助类型（构造辅助多为函数；与 Utils 模块同名的函数用包装器避免歧义）
export using D2D1::Matrix3x2F;
export using D2D1::Point2F;
export using D2D1::SizeU;
export using D2D1::Ellipse;
export using D2D1::PixelFormat;
export using D2D1::BitmapProperties1;
export using ::D2D1_RECT_F;
export using ::D2D1_MATRIX_3X2_F;

// D2D 构造辅助函数包装（ColorF/RectF/SizeF 与 Utils 类型同名，不重导出原函数名）
export inline D2D1::ColorF D2DColorF(float r, float g, float b, float a = 1.0f) {
    return D2D1::ColorF(r, g, b, a);
}
export inline D2D1_RECT_F D2DRectF(float left, float top, float right, float bottom) {
    return D2D1::RectF(left, top, right, bottom);
}
export inline D2D1_SIZE_F D2DSizeF(float width, float height = 0.0f) {
    return D2D1::SizeF(width, height);
}
export inline WORD LOWORD(uintptr_t l) { return static_cast<WORD>(l & 0xffff); }
export inline WORD HIWORD(uintptr_t l) { return static_cast<WORD>((l >> 16) & 0xffff); }
export inline int GET_X_LPARAM(uintptr_t lp) { return static_cast<int>(static_cast<short>(LOWORD(lp))); }
export inline int GET_Y_LPARAM(uintptr_t lp) { return static_cast<int>(static_cast<short>(HIWORD(lp))); }

// ==================== 函数重导出 ====================
export using ::GetStdHandle;
export using ::GetConsoleScreenBufferInfo;
export using ::SetConsoleTextAttribute;
export using ::CoCreateInstance;
export using ::PostQuitMessage;
export using ::CreateDispatcherQueueController;
export using ::DispatcherQueueOptions;
export using ::PDISPATCHERQUEUECONTROLLER;
export using ::DQTYPE_THREAD_CURRENT;
export using ::DQTAT_COM_STA;
export using ::DWriteCreateFactory;
export using ::D2D1CreateFactory;
export using ::CreateDXGIFactory2;
export using ::GetClientRect;
export using ::GetWindowRect;
export using ::SetTimer;
export using ::KillTimer;
export using ::DefWindowProcW;
export using ::LoadCursorW;
export using ::LoadIconW;
export using ::GetStockObject;
export using ::GetMessageW;
export using ::PeekMessage;
export using ::TranslateMessage;
export using ::DispatchMessageW;
export using ::RegisterClassW;
export using ::RegisterClassExW;
export using ::CreateWindowExW;
export using ::ShowWindow;
export using ::DestroyWindow;
export using ::UpdateWindow;
export using ::SetWindowPos;
export using ::SetWindowLongPtrW;
export using ::GetWindowLongPtrW;
export using ::GetModuleHandleW;
export using ::PostMessageW;
export using ::InvalidateRect;
export using ::GetDC;
export using ::ReleaseDC;
export using ::BeginPaint;
export using ::EndPaint;
export using ::FillRect;
export using ::SendMessageW;
export using ::GetSystemMetrics;
export using ::GetLastError;
export using ::MultiByteToWideChar;
export using ::WideCharToMultiByte;
export using ::SetCursor;
export using ::GetMessagePos;
export using ::GetMessageTime;
export using ::GetKeyState;
export using ::GetAsyncKeyState;
export using ::IsWindowVisible;
export using ::EnableWindow;
export using ::SetFocus;
export using ::GetFocus;
export using ::CoInitializeEx;
export using ::CoUninitialize;
export using ::CoCreateFreeThreadedMarshaler;
export using ::MulDiv;
// DPI 感知（PER_MONITOR_AWARE_V2，windef.h 宏 → 常量；调用点 reinterpret_cast<DPI_AWARENESS_CONTEXT>）
export using ::DPI_AWARENESS_CONTEXT;
export using ::SetProcessDPIAware;
export using ::SetProcessDpiAwarenessContext;
export using ::GetDpiForWindow;
export using ::GetDpiForSystem;
export constexpr LONG_PTR DPI_AWARENESS_CONTEXT_PER_MONITOR_AWARE_V2 = -4;
// 监视器（无边框全屏）
export using ::MONITORINFO;
export using ::MonitorFromWindow;
export using ::GetMonitorInfoW;

// D2D / DWrite 接口
export using ::ID2D1Resource;
export using ::ID2D1RenderTarget;
export using ::ID2D1Brush;
export using ::ID2D1Factory;
export using ::ID2D1Factory2;
export using ::ID2D1Device;
export using ::ID2D1DeviceContext;
export using ::ID2D1Bitmap;
export using ::ID2D1Bitmap1;
export using ::ID2D1CommandList;
export using ::ID2D1HwndRenderTarget;
export using ::ID2D1SolidColorBrush;
export using ::ID2D1LinearGradientBrush;
export using ::ID2D1RadialGradientBrush;
export using ::ID2D1BitmapBrush;
export using ::ID2D1StrokeStyle;
export using ::ID2D1Geometry;
export using ::ID2D1RectangleGeometry;
export using ::ID2D1RoundedRectangleGeometry;
export using ::ID2D1EllipseGeometry;
export using ::ID2D1PathGeometry;
export using ::ID2D1GeometrySink;
export using ::ID2D1Layer;
export using ::ID2D1Mesh;
export using ::IDWriteFactory;
export using ::IDWriteTextFormat;
export using ::IDWriteTextLayout;
export using ::IDWriteTextRenderer;
export using ::IDWriteInlineObject;
export using ::IDWriteNumberSubstitution;
export using ::IDWriteTypography;

// D2D 结构与枚举
export using ::D2D1_SIZE_F;
export using ::D2D1_PIXEL_FORMAT;
export using ::D2D1_BITMAP_PROPERTIES1;
export using ::D2D1_FACTORY_OPTIONS;
export using ::D2D1_BITMAP_INTERPOLATION_MODE_LINEAR;
export using ::D2D1_BITMAP_OPTIONS_CANNOT_DRAW;
export using ::D2D1_BITMAP_OPTIONS_TARGET;
export using ::D2D1_DEBUG_LEVEL_INFORMATION;
export using ::D2D1_DEVICE_CONTEXT_OPTIONS_NONE;
export using ::D2D1_FACTORY_TYPE_SINGLE_THREADED;
export using ::D2D1_INTERPOLATION_MODE_LINEAR;
export using ::D2D1_ALPHA_MODE_IGNORE;

export using ::D2D1_ANTIALIAS_MODE;
export using ::D2D1_ARC_SIZE;
export using ::D2D1_BITMAP_INTERPOLATION_MODE;
export using ::D2D1_BITMAP_OPTIONS;
export using ::D2D1_BUFFER_PRECISION;
export using ::D2D1_CAP_STYLE;
export using ::D2D1_COLOR_BITMAP_GLYPH_SNAP_OPTION;
export using ::D2D1_COLOR_CONTEXT_TYPE;
export using ::D2D1_COLOR_INTERPOLATION_MODE;
export using ::D2D1_COLOR_SPACE;
export using ::D2D1_COMBINE_MODE;
export using ::D2D1_COMPATIBLE_RENDER_TARGET_OPTIONS;
export using ::D2D1_COMPOSITE_MODE;
export using ::D2D1_DASH_STYLE;
export using ::D2D1_DC_INITIALIZE_MODE;
export using ::D2D1_DEBUG_LEVEL;
export using ::D2D1_DEVICE_CONTEXT_OPTIONS;
export using ::D2D1_DRAW_TEXT_OPTIONS;
export using ::D2D1_EXTEND_MODE;
export using ::D2D1_FACTORY_TYPE;
export using ::D2D1_FEATURE_LEVEL;
export using ::D2D1_FIGURE_BEGIN;
export using ::D2D1_FIGURE_END;
export using ::D2D1_FILL_MODE;
export using ::D2D1_GAMMA;
export using ::D2D1_GAMMA1;
export using ::D2D1_GEOMETRY_RELATION;
export using ::D2D1_GEOMETRY_SIMPLIFICATION_OPTION;
export using ::D2D1_IMAGE_SOURCE_FROM_DXGI_OPTIONS;
export using ::D2D1_IMAGE_SOURCE_LOADING_OPTIONS;
export using ::D2D1_INK_NIB_SHAPE;
export using ::D2D1_INTERPOLATION_MODE;
export using ::D2D1_LAYER_OPTIONS;
export using ::D2D1_LAYER_OPTIONS1;
export using ::D2D1_LINE_JOIN;
export using ::D2D1_MAP_OPTIONS;
export using ::D2D1_OPACITY_MASK_CONTENT;
export using ::D2D1_ORIENTATION;
export using ::D2D1_PATCH_EDGE_MODE;
export using ::D2D1_PATH_SEGMENT;
export using ::D2D1_PRESENT_OPTIONS;
export using ::D2D1_PRIMITIVE_BLEND;
export using ::D2D1_PRINT_FONT_SUBSET_MODE;
export using ::D2D1_PROPERTY;
export using ::D2D1_PROPERTY_TYPE;
export using ::D2D1_RENDERING_PRIORITY;
export using ::D2D1_RENDER_TARGET_TYPE;
export using ::D2D1_RENDER_TARGET_USAGE;
export using ::D2D1_SPRITE_OPTIONS;
export using ::D2D1_STROKE_TRANSFORM_TYPE;
export using ::D2D1_SUBPROPERTY;
export using ::D2D1_SWEEP_DIRECTION;
export using ::D2D1_TEXT_ANTIALIAS_MODE;
export using ::D2D1_THREADING_MODE;
export using ::D2D1_TRANSFORMED_IMAGE_SOURCE_OPTIONS;
export using ::D2D1_UNIT_MODE;
export using ::D2D1_WINDOW_STATE;

export using ::DWRITE_MEASURING_MODE;
export using ::D2D1_DRAW_TEXT_OPTIONS_NONE;
export using ::DWRITE_MEASURING_MODE_NATURAL;

// DWrite 枚举
export using ::DWRITE_FACTORY_TYPE_SHARED;
export using ::DWRITE_FONT_STRETCH_NORMAL;
export using ::DWRITE_FONT_STYLE_NORMAL;
export using ::DWRITE_FONT_WEIGHT_NORMAL;
export using ::DWRITE_TEXT_METRICS;

// D3D11 / DXGI 枚举与结构
export using ::COINIT_MULTITHREADED;
export using ::COINIT_APARTMENTTHREADED;
export using ::COINIT_DISABLE_OLE1DDE;

export using ::D3D_FEATURE_LEVEL;
export using ::D3D_DRIVER_TYPE_HARDWARE;
export using ::D3D_FEATURE_LEVEL_9_1;
export using ::D3D_FEATURE_LEVEL_9_2;
export using ::D3D_FEATURE_LEVEL_9_3;
export using ::D3D_FEATURE_LEVEL_10_0;
export using ::D3D_FEATURE_LEVEL_10_1;
export using ::D3D_FEATURE_LEVEL_11_0;
export using ::D3D_FEATURE_LEVEL_11_1;
export using ::DXGI_SWAP_CHAIN_DESC1;
export using ::DXGI_FORMAT_B8G8R8A8_UNORM;
export using ::DXGI_ALPHA_MODE_UNSPECIFIED;
export using ::DXGI_SCALING_STRETCH;
export using ::DXGI_SWAP_EFFECT_FLIP_DISCARD;
export using ::DXGI_SWAP_CHAIN_FLAG_ALLOW_MODE_SWITCH;
export using ::D3D11CreateDevice;
// 着色器编译与 D3D11 资源（后处理管线）
export using ::D3DCompile;
export using ::ID3DBlob;
export using ::D3D_SHADER_MACRO;
export using ::ID3DInclude;
export constexpr UINT D3DCOMPILE_ENABLE_STRICTNESS = 0x00000800;  // (1 << 11)
export constexpr UINT D3DCOMPILE_DEBUG = 0x00000001;              // (1 << 0)
export constexpr UINT D3DCOMPILE_SKIP_OPTIMIZATION = 0x00000004;  // (1 << 2)
export using ::ID3D11VertexShader;
export using ::ID3D11PixelShader;
export using ::ID3D11InputLayout;
export using ::ID3D11Buffer;
export using ::ID3D11Texture2D;
export using ::ID3D11RenderTargetView;
export using ::ID3D11ShaderResourceView;
export using ::ID3D11SamplerState;
export using ::ID3D11DepthStencilView;
export using ::D3D11_VIEWPORT;
export using ::D3D11_TEXTURE2D_DESC;
export using ::D3D11_RENDER_TARGET_VIEW_DESC;
export using ::D3D11_SHADER_RESOURCE_VIEW_DESC;
export using ::D3D11_BUFFER_DESC;
export using ::D3D11_SAMPLER_DESC;
export using ::D3D11_SUBRESOURCE_DATA;
export using ::D3D11_USAGE_DEFAULT;
export using ::D3D11_BIND_RENDER_TARGET;
export using ::D3D11_BIND_SHADER_RESOURCE;
export using ::D3D11_BIND_CONSTANT_BUFFER;
export using ::D3D11_PRIMITIVE_TOPOLOGY_TRIANGLELIST;
export using ::D3D11_RTV_DIMENSION_TEXTURE2D;
export using ::D3D11_SRV_DIMENSION_TEXTURE2D;
export using ::D3D11_FILTER_MIN_MAG_MIP_LINEAR;
export using ::D3D11_TEXTURE_ADDRESS_CLAMP;
export using ::IActivationFactory;
export using ::MMDeviceEnumerator;
export using ::MFStartup;
export using ::MFShutdown;
export using ::D3D11_CREATE_DEVICE_DEBUG;
export using ::D3D11_CREATE_DEVICE_BGRA_SUPPORT;
export using ::CLSCTX_INPROC_SERVER;

// WinRT 投影函数（vccorlib.h 经 wrl.h 引入）
export using Windows::Foundation::GetActivationFactory;

// WIC 接口
export using ::IWICImagingFactory;
export using ::IWICStream;
export using ::IWICBitmapDecoder;
export using ::IWICBitmapFrameDecode;
export using ::IWICFormatConverter;
export using ::IWICBitmap;
export using ::GUID;
export using ::CLSID;
export using ::CLSID_WICImagingFactory2;
export using ::GUID_WICPixelFormat32bppPBGRA;

// 音频接口
export using ::IMMDeviceEnumerator;
export using ::IMMDevice;
export using ::IMMDeviceCollection;
export using ::IAudioClient;
export using ::IAudioRenderClient;
export using ::IAudioCaptureClient;
export using ::IAudioClock;
export using ::ISimpleAudioVolume;
export using ::IMFMediaType;
export using ::IMFMediaSource;
export using ::IMFSourceReader;
export using ::IMFSourceResolver;
export using ::IMFSinkWriter;
export using ::IMFByteStream;
export using ::IMFAttributes;

// D3D11 / DXGI
export using ::ID3D11Device;
export using ::ID3D11DeviceContext;
export using ::IDXGIDevice;
export using ::IDXGIFactory;
export using ::IDXGIFactory2;
export using ::IDXGIAdapter;
export using ::IDXGISwapChain;
export using ::IDXGISwapChain1;
export using ::IDXGISurface;

// WinRT Composition ABI 接口
export using ABI::Windows::UI::Composition::ICompositor;
export using ABI::Windows::UI::Composition::ICompositionTarget;
export using ABI::Windows::UI::Composition::ICompositorInterop;
export using ABI::Windows::UI::Composition::ISpriteVisual;
export using ABI::Windows::UI::Composition::IVisual;
export using ABI::Windows::UI::Composition::Desktop::IDesktopWindowTarget;
export using ABI::Windows::UI::Composition::Desktop::ICompositorDesktopInterop;
export using ABIVector2 = ABI::Windows::Foundation::Numerics::Vector2;

// WRL Wrappers
export using Microsoft::WRL::Wrappers::HStringReference;

// ==================== 宏 → constexpr 函数/常量 ====================
export constexpr bool Succeeded(HRESULT hr) { return hr >= 0; }
export constexpr bool Failed(HRESULT hr) { return hr < 0; }

export constexpr HRESULT S_OK = 0;
export constexpr HRESULT S_FALSE = 1;
export constexpr HRESULT E_FAIL = 0x80004005L;
export constexpr HRESULT E_NOINTERFACE = 0x80004002L;
export constexpr HRESULT E_OUTOFMEMORY = 0x8007000EL;
export constexpr HRESULT E_INVALIDARG = 0x80070057L;
export constexpr int TRUE = 1;
export constexpr int FALSE = 0;
export constexpr DWORD STD_OUTPUT_HANDLE = static_cast<DWORD>(-11);
export constexpr UINT D3D11_SDK_VERSION = 7;
export constexpr HRESULT DXGI_ERROR_DEVICE_REMOVED = 0x887A0005L;
export constexpr HRESULT DXGI_ERROR_DEVICE_RESET = 0x887A0007L;
export constexpr UINT DXGI_MWA_NO_ALT_ENTER = 0x2;
export constexpr UINT DXGI_MWA_NO_WINDOW_CHANGES = 0x1;
export constexpr UINT DXGI_USAGE_RENDER_TARGET_OUTPUT = 0x20;
export constexpr UINT CS_HREDRAW = 0x2;
export constexpr UINT CS_VREDRAW = 0x1;
export constexpr UINT COLOR_WINDOW = 0x5;
export constexpr DWORD WS_OVERLAPPEDWINDOW = 0x00CF0000L;
export constexpr DWORD WS_POPUP = 0x80000000L;
export constexpr int CW_USEDEFAULT = 0x80000000;
export constexpr int SW_SHOW = 1;
export constexpr int SW_HIDE = 0;
export constexpr UINT SWP_NOSIZE = 0x0001;
export constexpr UINT SWP_NOZORDER = 0x0004;
export constexpr UINT SWP_FRAMECHANGED = 0x0020;
export constexpr UINT SWP_NOACTIVATE = 0x0010;
export constexpr HWND HWND_TOP = 0;
export constexpr LONG_PTR GWLP_USERDATA = -21;
export constexpr LONG_PTR GWL_STYLE = -16;
export constexpr UINT MONITOR_DEFAULTTONEAREST = 2;
export constexpr UINT WM_NCCREATE = 0x0081;
export constexpr UINT WM_CREATE = 0x0001;
export constexpr UINT WM_PAINT = 0x000F;
export constexpr UINT WM_SIZE = 0x0005;
export constexpr UINT WM_DPICHANGED = 0x02E0;
export constexpr UINT WM_MOUSEMOVE = 0x0200;
export constexpr UINT WM_LBUTTONDOWN = 0x0201;
export constexpr UINT WM_LBUTTONUP = 0x0202;
export constexpr UINT WM_KEYDOWN = 0x0100;
export constexpr UINT WM_KEYUP = 0x0101;
export constexpr UINT WM_DESTROY = 0x0002;
export constexpr DWORD CLSCTX_ALL = 0x1F;
export constexpr UINT MF_VERSION = 0x00020070;
export constexpr UINT FOREGROUND_BLUE = 0x1;
export constexpr UINT FOREGROUND_GREEN = 0x2;
export constexpr UINT FOREGROUND_RED = 0x4;
export constexpr UINT FOREGROUND_INTENSITY = 0x8;
export constexpr UINT BACKGROUND_RED = 0x40;

export constexpr DWORD GENERIC_READ = 0x80000000L;
export constexpr UINT CP_UTF8 = 65001;

// MessageBox/SetWindowText 宏（ANSI/Unicode 映射）→ 包装函数，调用点无需改动
export inline int MessageBox(HWND hwnd, const wchar_t* text, const wchar_t* caption, UINT type) {
    return ::MessageBoxW(hwnd, text, caption, type);
}
export inline BOOL SetWindowText(HWND hwnd, const wchar_t* text) {
    return ::SetWindowTextW(hwnd, text);
}

// ==================== 消息框常量（winuser.h 宏 → constexpr） ====================
export constexpr UINT MB_OK = 0x00000000;

// ==================== VK 键码常量（winuser.h 宏 → constexpr） ====================
export constexpr int VK_ESCAPE = 0x1B;
export constexpr int VK_SPACE = 0x20;
export constexpr int VK_RETURN = 0x0D;
export constexpr int VK_UP = 0x26;
export constexpr int VK_DOWN = 0x28;
export constexpr int VK_LEFT = 0x25;
export constexpr int VK_RIGHT = 0x27;
export constexpr int VK_OEM_COMMA = 0xBC;
export constexpr int VK_OEM_PERIOD = 0xBE;

// 窗口客户区尺寸换算（CreateWindowExW 参数为外层窗口矩形，需经此换算）
export using ::AdjustWindowRectEx;

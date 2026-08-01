module;

#include "depend.h"
#include "macros.h"

#ifdef CONTEXT_DRAW_LOG
#define CONTEXT_DRAW_LOG_TRACE(msg) LOG_TRACE(msg)
#else
#define CONTEXT_DRAW_LOG_TRACE(msg)
#endif

module Framework.Graphics;

using namespace Microsoft::WRL;
using namespace Microsoft::WRL::Wrappers;

import Framework.Tools.As;
import Framework.DrawCommands;
import Utils;
import Logger;

// 初始化消息分发器队列
bool InitializeDispatcherQueue() {
    LOG_INFO("初始化窗口消息分发器队列");
    
    DispatcherQueueOptions options = {
        sizeof(DispatcherQueueOptions),
        DQTYPE_THREAD_CURRENT,
        DQTAT_COM_STA
    };
    PDISPATCHERQUEUECONTROLLER dispatcherQueueController = nullptr;
    
    HRESULT hr = CreateDispatcherQueueController(
        options,
        &dispatcherQueueController);
    
    if (SUCCEEDED(hr)) {
        LOG_INFO("窗口消息分发器队列初始化成功");
        return true;
    } else {
        LOG_ERROR_FMT("窗口消息分发器队列初始化失败: HRESULT 0x%08X", hr);
        return false;
    }
}

// WinRTGraphicsContext 实现
WinRTGraphicsContext::WinRTGraphicsContext() 
    : hwnd(nullptr), width(0), height(0), vsyncEnabled(true) {}

WinRTGraphicsContext::~WinRTGraphicsContext() {
    dxgiSwapChain = nullptr;
    d3d11DeviceContext = nullptr;
    d3d11Device = nullptr;
    backBufferBitmap = nullptr;
    d2dContext = nullptr;
    d2dDevice = nullptr;
    d2dFactory = nullptr;
    dwriteFactory = nullptr;
    defaultTextFormat = nullptr;
    rootVisual = nullptr;
    compositorInterop = nullptr;
    target = nullptr;
    compositor = nullptr;
}

bool WinRTGraphicsContext::Initialize(HWND hwnd) {
    LOG_INFO("初始化窗口绘制上下文");
    if (!hwnd) {
        LOG_ERROR("空的窗口句柄");
        return false;
    }
    this->hwnd = hwnd;
    
    // 初始化Dispatcher队列
    if (!InitializeDispatcherQueue()) {
        LOG_ERROR("窗口详细分发器初始化失败");
        return false;
    }

    // 初始化COM
    if (!InitializeCOM())
    {
        LOG_ERROR("COM初始化失败");
        return false;
    }
    
    // 初始化Composition
    if (!InitializeComposition(hwnd)) {
        LOG_ERROR("绘图作业初始化失败");
        return false;
    }
    
    // 初始化D3D11
    if (!InitializeD3D11()) {
        LOG_ERROR("D3D11初始化失败");
        return false;
    }
    
    // 创建交换链
    if (!CreateSwapChain()) {
        LOG_ERROR("交换链创建失败");
        return false;
    }
    
    // 初始化D2D
    if (!InitializeD2D()) {
        LOG_ERROR("D2D初始化失败");
        return false;
    }
    
    // 初始化DWrite
    if (!InitializeDWrite()) {
        LOG_ERROR("DWrite初始化失败");
        return false;
    }
    
    LOG_INFO("窗口绘制上下文初始化成功");
    return true;
}

bool WinRTGraphicsContext::InitializeCOM()
{
    LOG_INFO("正在初始化COM");

    HRESULT hr = CoInitializeEx(nullptr, COINIT_MULTITHREADED);
    if (FAILED(hr)) {
        LOG_ERROR_FMT("COM初始化失败: HRESULT 0x%08X", hr);
        return false;
    }

    LOG_INFO("COM初始化成功");
    return true;
}

bool WinRTGraphicsContext::InitializeComposition(HWND hwnd) {
    LOG_INFO("正在初始化Composition");
    if (!hwnd) {
        LOG_ERROR("空窗口句柄");
        return false;
    }
    HRESULT hr = S_OK;
    
    // 创建Compositor
    ComPtr<IActivationFactory> activationFactory;
    hr = Windows::Foundation::GetActivationFactory(
        HStringReference(RuntimeClass_Windows_UI_Composition_Compositor).Get(),
        &activationFactory);
    if (FAILED(hr)) {
        LOG_ERROR_FMT("获取Activation Factory失败: HRESULT 0x%08X", hr);
        return false;
    }

    hr = activationFactory->ActivateInstance(&compositor);
    if (FAILED(hr))
    {
        LOG_ERROR_FMT("激活Compositor失败: HRESULT 0x%08X", hr);
        return false;
    }

    ComPtr<ABI::Windows::UI::Composition::Desktop::IDesktopWindowTarget> desktopTarget;
    ComPtr<ABI::Windows::UI::Composition::Desktop::ICompositorDesktopInterop> desktopInterop;
    hr = compositor.As(&desktopInterop);
    if (FAILED(hr)) {
        LOG_ERROR_FMT("获取Compositor Desktop Interop失败: HRESULT 0x%08X", hr);
        return false;
    }
    
    hr = desktopInterop->CreateDesktopWindowTarget(hwnd, TRUE, &desktopTarget);
    if (FAILED(hr)) {
        LOG_ERROR_FMT("创建Desktop Window Target失败: HRESULT 0x%08X", hr);
        return false;
    }
    
    // 创建根视觉对象
    hr = compositor->CreateSpriteVisual(&rootVisual);
    if (FAILED(hr)) {
        LOG_ERROR_FMT("创建Root Visual失败: HRESULT 0x%08X", hr);
        return false;
    }

    // 将桌面目标存储到成员 target（如果成员可转换）
    hr = desktopTarget.As(&target);
    if (FAILED(hr)) {
        LOG_ERROR_FMT("转换Desktop Window Target失败: HRESULT 0x%08X", hr);
        return false;
    }

    // 将根视觉设置到桌面目标，这会把我们的视觉链连接到窗口
    hr = target->put_Root(As<ABI::Windows::UI::Composition::IVisual>(rootVisual).Get());
    if (FAILED(hr)) {
        LOG_ERROR_FMT("设置Root Visual失败: HRESULT 0x%08X", hr);
        return false;
    }

    // 转化成ICompositorInterop存储
    hr = desktopInterop.As(&compositorInterop);
    if (FAILED(hr)) {
        LOG_ERROR_FMT("获取Compositor Interop失败: HRESULT 0x%08X", hr);
        return false;
    }
    
    LOG_INFO("Composition初始化成功");
    return true;
}

bool WinRTGraphicsContext::InitializeD3D11() {
    LOG_INFO("正在初始化D3D11");
    HRESULT hr = S_OK;
    
    // 创建D3D11设备
    uint32_t createDeviceFlags = D3D11_CREATE_DEVICE_BGRA_SUPPORT;
#ifdef _DEBUG
    createDeviceFlags |= D3D11_CREATE_DEVICE_DEBUG;
#endif

    // Array with DirectX hardware feature levels in order of preference.
    D3D_FEATURE_LEVEL featureLevels[] = {
        D3D_FEATURE_LEVEL_11_1,
        D3D_FEATURE_LEVEL_11_0,
        D3D_FEATURE_LEVEL_10_1,
        D3D_FEATURE_LEVEL_10_0,
        D3D_FEATURE_LEVEL_9_3,
        D3D_FEATURE_LEVEL_9_2,
        D3D_FEATURE_LEVEL_9_1
    };

    // Create the Direct3D 11 API device object and a corresponding context.
    D3D_FEATURE_LEVEL d3dFeatureLevel{ D3D_FEATURE_LEVEL_9_1 };

    hr = D3D11CreateDevice(
            nullptr, // Default adapter.
            D3D_DRIVER_TYPE_HARDWARE,
            0, // Not asking for a software driver, so not passing a module to one.
            createDeviceFlags, // Set debug and Direct2D compatibility flags.
            featureLevels,
            ARRAYSIZE(featureLevels),
            D3D11_SDK_VERSION,
            &d3d11Device,
            &d3dFeatureLevel,
            &d3d11DeviceContext
        );
    if (FAILED(hr)) {
        LOG_ERROR_FMT("创建D3D11设备失败: HRESULT 0x%08X", hr);
        return false;
    }
    LOG_INFO_FMT("D3D11设备创建成功，特性级别: %d.%d", 
                 d3dFeatureLevel >> 8, d3dFeatureLevel & 0xFF);
    
    LOG_INFO("D3D11初始化成功");
    return true;
}

bool WinRTGraphicsContext::CreateSwapChain() {
    LOG_INFO("正在创建交换链");
    if (!d3d11Device || !hwnd) {
        LOG_ERROR("缺少创建交换链所需的组件");
        return false;
    }
    
    // 获取DXGI设备
    ComPtr<IDXGIDevice> dxgiDevice;
    HRESULT hr = d3d11Device.As(&dxgiDevice);
    if (FAILED(hr)) {
        LOG_ERROR_FMT("获取DXGI设备失败: HRESULT 0x%08X", hr);
        return false;
    }
    
    // 获取DXGI适配器
    ComPtr<IDXGIAdapter> dxgiAdapter;
    hr = dxgiDevice->GetAdapter(&dxgiAdapter);
    if (FAILED(hr)) {
        LOG_ERROR_FMT("获取DXGI适配器失败: HRESULT 0x%08X", hr);
        return false;
    }
    
    // 获取DXGI工厂
    ComPtr<IDXGIFactory2> dxgiFactory;
    hr = dxgiAdapter->GetParent(__uuidof(IDXGIFactory2), &dxgiFactory);
    if (FAILED(hr)) {
        LOG_ERROR_FMT("获取DXGI工厂失败: HRESULT 0x%08X", hr);
        return false;
    }
    
    // 获取窗口大小
    RECT rc;
    GetClientRect(hwnd, &rc);
    width = rc.right - rc.left;
    height = rc.bottom - rc.top;
    
    if (width == 0 || height == 0) {
        width = 800;
        height = 600;
    }
    
    // 创建交换链描述
    DXGI_SWAP_CHAIN_DESC1 swapChainDesc = {};
    swapChainDesc.Width = width;
    swapChainDesc.Height = height;
    swapChainDesc.Format = DXGI_FORMAT_B8G8R8A8_UNORM;
    swapChainDesc.Stereo = FALSE;
    swapChainDesc.SampleDesc.Count = 1;
    swapChainDesc.SampleDesc.Quality = 0;
    swapChainDesc.BufferUsage = DXGI_USAGE_RENDER_TARGET_OUTPUT;
    swapChainDesc.BufferCount = 2; // 双缓冲
    swapChainDesc.Scaling = DXGI_SCALING_STRETCH;
    swapChainDesc.SwapEffect = DXGI_SWAP_EFFECT_FLIP_DISCARD;
    swapChainDesc.AlphaMode = DXGI_ALPHA_MODE_UNSPECIFIED;
    swapChainDesc.Flags = vsyncEnabled ? DXGI_SWAP_CHAIN_FLAG_ALLOW_MODE_SWITCH : 0;
    
    // 创建交换链
    hr = dxgiFactory->CreateSwapChainForHwnd(
        d3d11Device.Get(),
        hwnd,
        &swapChainDesc,
        nullptr,
        nullptr,
        &dxgiSwapChain1
    );
    if (FAILED(hr)) {
        LOG_ERROR_FMT("创建交换链失败: HRESULT 0x%08X", hr);
        return false;
    }

    hr = dxgiSwapChain1.As(&dxgiSwapChain);
    if (FAILED(hr)) {
        LOG_ERROR_FMT("交换链版本兼容失败: HRESULT 0x%08X", hr);
        return false;
    }
    
    // 禁用DXGI调试消息
    dxgiFactory->MakeWindowAssociation(hwnd, DXGI_MWA_NO_ALT_ENTER | DXGI_MWA_NO_WINDOW_CHANGES);
    
    LOG_INFO_FMT("交换链创建成功: %dx%d", width, height);
    return true;
}

bool WinRTGraphicsContext::InitializeD2D() {
    LOG_INFO("正在初始化D2D");
    HRESULT hr = S_OK;
    
    // 创建D2D工厂
    D2D1_FACTORY_OPTIONS options = {};
#ifdef _DEBUG
    options.debugLevel = D2D1_DEBUG_LEVEL_INFORMATION;
#endif
    
    hr = D2D1CreateFactory(D2D1_FACTORY_TYPE_SINGLE_THREADED,
                          __uuidof(ID2D1Factory2),
                          &options,
                          &d2dFactory);
    if (FAILED(hr)) {
        LOG_ERROR_FMT("创建D2D工厂失败: HRESULT 0x%08X", hr);
        return false;
    }

    // 获取DXGI设备
    ComPtr<IDXGIDevice> dxgiDevice;
    hr = d3d11Device.As(&dxgiDevice);
    if (FAILED(hr)) {
        LOG_ERROR_FMT("获取DXGI设备失败: HRESULT 0x%08X", hr);
        return false;
    }
    
    // 创建D2D设备
    hr = d2dFactory->CreateDevice(dxgiDevice.Get(), &d2dDevice);
    if (FAILED(hr)) {
        LOG_ERROR_FMT("创建D2D设备失败: HRESULT 0x%08X", hr);
        return false;
    }
    
    // 创建D2D设备上下文
    hr = d2dDevice->CreateDeviceContext(D2D1_DEVICE_CONTEXT_OPTIONS_NONE, &d2dContext);
    if (FAILED(hr)) {
        LOG_ERROR_FMT("创建D2D设备上下文失败: HRESULT 0x%08X", hr);
        return false;
    }
    
    // 创建后备缓冲区位图
    ComPtr<IDXGISurface> dxgiSurface;
    hr = dxgiSwapChain->GetBuffer(0, __uuidof(IDXGISurface), &dxgiSurface);
    if (FAILED(hr)) {
        LOG_ERROR_FMT("获取交换链缓冲区失败: HRESULT 0x%08X", hr);
        return false;
    }
    
    D2D1_BITMAP_PROPERTIES1 bitmapProperties = D2D1::BitmapProperties1(
        D2D1_BITMAP_OPTIONS_TARGET | D2D1_BITMAP_OPTIONS_CANNOT_DRAW,
        D2D1::PixelFormat(DXGI_FORMAT_B8G8R8A8_UNORM, D2D1_ALPHA_MODE_IGNORE),
        96.0f, 96.0f // DPI
    );
    
    hr = d2dContext->CreateBitmapFromDxgiSurface(dxgiSurface.Get(), bitmapProperties, &backBufferBitmap);
    if (FAILED(hr)) {
        LOG_ERROR_FMT("创建后备缓冲区位图失败: HRESULT 0x%08X", hr);
        return false;
    }
    
    // 设置D2D目标
    d2dContext->SetTarget(backBufferBitmap.Get());
    
    LOG_INFO("D2D初始化成功");
    return true;
}

bool WinRTGraphicsContext::InitializeDWrite() {
    LOG_INFO("正在初始化DWrite");
    HRESULT hr = DWriteCreateFactory(DWRITE_FACTORY_TYPE_SHARED,
                                     __uuidof(IDWriteFactory),
                                     reinterpret_cast<IUnknown**>(dwriteFactory.GetAddressOf()));
    if (FAILED(hr)) {
        LOG_ERROR_FMT("创建DWrite工厂失败: HRESULT 0x%08X", hr);
        return false;
    }
    
    // 创建默认文本格式
    hr = dwriteFactory->CreateTextFormat(
        L"Segoe UI",
        nullptr,
        DWRITE_FONT_WEIGHT_NORMAL,
        DWRITE_FONT_STYLE_NORMAL,
        DWRITE_FONT_STRETCH_NORMAL,
        16.0f,
        L"en-us",
        &defaultTextFormat);
    
    if (FAILED(hr)) {
        LOG_ERROR_FMT("创建默认文本格式失败: HRESULT 0x%08X", hr);
        return false;
    }
    
    LOG_INFO("DWrite初始化成功");
    return true;
}

void WinRTGraphicsContext::SetVSync(bool enabled) {
    vsyncEnabled = enabled;
    LOG_INFO_FMT("垂直同步已%s", enabled ? "启用" : "禁用");
}

bool WinRTGraphicsContext::BeginDraw() {
    CONTEXT_DRAW_LOG_TRACE("开始绘制操作");
    if (!d2dContext) {
        LOG_ERROR("D2D上下文未初始化");
        return false;
    }
    
    d2dContext->SetTarget(backBufferBitmap.Get());
    
    d2dContext->BeginDraw();
    CONTEXT_DRAW_LOG_TRACE("绘制操作启动成功");
    return true;
}

bool WinRTGraphicsContext::EndDraw() {
    CONTEXT_DRAW_LOG_TRACE("结束绘制操作");
    if (!d2dContext) {
        LOG_ERROR("D2D上下文未初始化");
        return false;
    }
    
    HRESULT hr = d2dContext->EndDraw();
    if (FAILED(hr)) {
        LOG_ERROR_FMT("结束绘制失败: HRESULT 0x%08X", hr);
        return false;
    }
    
    // 呈现交换链
    if (dxgiSwapChain) {
        hr = dxgiSwapChain->Present(vsyncEnabled ? 1 : 0, 0);
        if (FAILED(hr) && hr != DXGI_ERROR_DEVICE_REMOVED && hr != DXGI_ERROR_DEVICE_RESET) {
            LOG_ERROR_FMT("呈现交换链失败: HRESULT 0x%08X", hr);
            return false;
        }
    }

    CONTEXT_DRAW_LOG_TRACE("绘制操作成功结束");
    return true;
}

bool WinRTGraphicsContext::Resize(UINT newWidth, UINT newHeight) {
    LOG_INFO_FMT("Resizing graphics context to %u x %u", newWidth, newHeight);
    if (width != newWidth || height != newHeight) {
        if (newWidth == 0 || newHeight == 0) {
            return false;
        }
        
        width = newWidth;
        height = newHeight;
        
        // 调整交换链大小
        if (dxgiSwapChain) {
            // 释放资源
            backBufferBitmap = nullptr;
            
            // 调整交换链大小
            HRESULT hr = dxgiSwapChain->ResizeBuffers(
                2, // 保持与创建时相同的缓冲区数量
                width,
                height,
                DXGI_FORMAT_B8G8R8A8_UNORM,
                vsyncEnabled ? DXGI_SWAP_CHAIN_FLAG_ALLOW_MODE_SWITCH : 0
            );
            if (FAILED(hr)) {
                LOG_ERROR_FMT("调整交换链大小失败: HRESULT 0x%08X", hr);
                return false;
            }
            
            // 重新创建后备缓冲区位图
            ComPtr<IDXGISurface> dxgiSurface;
            hr = dxgiSwapChain->GetBuffer(0, __uuidof(IDXGISurface), &dxgiSurface);
            if (FAILED(hr)) {
                LOG_ERROR_FMT("获取交换链缓冲区失败: HRESULT 0x%08X", hr);
                return false;
            }
            
            D2D1_BITMAP_PROPERTIES1 bitmapProperties = D2D1::BitmapProperties1(
                D2D1_BITMAP_OPTIONS_TARGET | D2D1_BITMAP_OPTIONS_CANNOT_DRAW,
                D2D1::PixelFormat(DXGI_FORMAT_B8G8R8A8_UNORM, D2D1_ALPHA_MODE_IGNORE),
                96.0f, 96.0f // DPI
            );
            
            hr = d2dContext->CreateBitmapFromDxgiSurface(dxgiSurface.Get(), bitmapProperties, &backBufferBitmap);
            if (FAILED(hr)) {
                LOG_ERROR_FMT("创建后备缓冲区位图失败: HRESULT 0x%08X", hr);
                return false;
            }
            
            // 设置D2D目标
            d2dContext->SetTarget(backBufferBitmap.Get());
        }
        
        if (rootVisual) {
            ABI::Windows::Foundation::Numerics::Vector2 size = {static_cast<float>(width), static_cast<float>(height)};
            //转化成IVisual再put_Size
            ComPtr<ABI::Windows::UI::Composition::IVisual> visual;
            HRESULT hr = rootVisual.As(&visual);
            if (FAILED(hr)) {
                LOG_ERROR_FMT("Failed to get IVisual interface: HRESULT 0x%08X", hr);
                return false;
            }
            
            hr = visual->put_Size(size);
            if (FAILED(hr)) {
                LOG_ERROR_FMT("Failed to set visual size: HRESULT 0x%08X", hr);
                return false;
            }
        }
        LOG_INFO("Resize completed successfully");
        return true;
    }
    return false;
}

void WinRTGraphicsContext::DrawRectangle(const RectF& rect, const ColorF& color, float strokeWidth) {
    AddCommand(std::make_unique<DrawRectangleCommand>(rect, color, strokeWidth));
}

void WinRTGraphicsContext::FillRectangle(const RectF& rect, const ColorF& color) {
    AddCommand(std::make_unique<FillRectangleCommand>(rect, color));
}

void WinRTGraphicsContext::DrawCircle(const PointF& center, float radius, const ColorF& color, float strokeWidth) {
    AddCommand(std::make_unique<DrawCircleCommand>(center, radius, color, strokeWidth));
}

void WinRTGraphicsContext::FillCircle(const PointF& center, float radius, const ColorF& color) {
    AddCommand(std::make_unique<FillCircleCommand>(center, radius, color));
}

void WinRTGraphicsContext::DrawLine(const PointF& start, const PointF& end, const ColorF& color, float strokeWidth) {
    AddCommand(std::make_unique<DrawLineCommand>(start, end, color, strokeWidth));
}

#undef DrawText
void WinRTGraphicsContext::DrawText(const std::wstring& text, const PointF& position, const ColorF& color, float fontSize) {
    AddCommand(std::make_unique<DrawTextCommand>(text, position, color, fontSize));
}

void WinRTGraphicsContext::DrawBitmap(ID2D1Bitmap* bitmap, const RectF& destRect, float opacity) {
    AddCommand(std::make_unique<DrawBitmapCommand>(bitmap, destRect, opacity));
}

void WinRTGraphicsContext::DrawBitmap(ID2D1Bitmap* bitmap, const RectF& destRect, const RectF& sourceRect, float opacity) {
    AddCommand(std::make_unique<DrawBitmapCommand>(bitmap, destRect, sourceRect, opacity));
}

void WinRTGraphicsContext::DrawList(ListID id)
{
    if (auto search = commandListMap.find(id); search != commandListMap.end())
    {
        AddCommand(std::make_unique<DrawListCommand>(search->second.Get()));
    }
}

void WinRTGraphicsContext::StartTransform(SimpleTransform sf) {
    AddCommand(std::make_unique<StartTransformCommand>(sf));
}

void WinRTGraphicsContext::EndTransform() {
    AddCommand(std::make_unique<EndTransformCommand>());
}

void WinRTGraphicsContext::AddCommand(std::unique_ptr<DrawCommand> command) {
    drawCommands.push_back(std::move(command));
}

bool WinRTGraphicsContext::ExecuteCommands() {
    CONTEXT_DRAW_LOG_TRACE("开始执行绘图命令");
    bool allCommandsExecuted = true;
    for (auto& command : drawCommands) {
        if (command) {
            command->Execute(d2dContext.Get());
        }
    }
    CONTEXT_DRAW_LOG_TRACE("绘图命令成功执行");
    return allCommandsExecuted;
}

void WinRTGraphicsContext::ClearCommands() {
    drawCommands.clear();
}

bool WinRTGraphicsContext::BeginDrawList() {
    LOG_DEBUG("Beginning draw list");
    if (!d2dContext) {
        LOG_ERROR("D2D context not initialized");
        return false;
    }
    // 创建 CommandList
    HRESULT hr = d2dContext->CreateCommandList(&commandList);
    if (FAILED(hr)) {
        LOG_ERROR_FMT("Failed to create command list: HRESULT 0x%08X", hr);
        return false;
    }

    if (!commandList) {
        LOG_ERROR("Command list creation failed");
        return false;
    }

    d2dContext->SetTarget(commandList.Get());
    d2dContext->BeginDraw();
    LOG_DEBUG("Draw list started successfully");
    return true;
}

int WinRTGraphicsContext::EndDrawList() {
    LOG_INFO("Ending draw list");
    static ListID listID = 0;
    if (!d2dContext) {
        LOG_ERROR("D2D context not initialized");
        return -1;
    }
    
    HRESULT hr = d2dContext->EndDraw();
    if (FAILED(hr)) {
        LOG_ERROR_FMT("Failed to end draw: HRESULT 0x%08X", hr);
        return -1;
    }

    if (!commandList) {
        LOG_ERROR("Command list not initialized");
        return -1;
    }
    
    hr = commandList->Close();
    if (FAILED(hr)) {
        LOG_ERROR_FMT("Failed to close command list: HRESULT 0x%08X", hr);
        return -1;
    }
    /*
    D2D1_PIXEL_FORMAT pixelFormat = D2D1::PixelFormat(
        DXGI_FORMAT_B8G8R8A8_UNORM,
        D2D1_ALPHA_MODE_IGNORE
        );
    ComPtr<ID2D1BitmapRenderTarget> bitmapTarget;
    d2dContext->CreateCompatibleRenderTarget(
        D2D1::SizeF(width,height),
        D2D1::SizeU(1,1),
        pixelFormat,
        &bitmapTarget
    );
    bitmapTarget->BeginDraw();
    bitmapTarget->Clear(D2D1::ColorF(D2D1::ColorF::White));
    ComPtr<ID2D1DeviceContext> bitmapContext;
    HRESULT hr = bitmapTarget.As(&bitmapContext);
    bitmapContext->DrawImage(commandList.Get(), D2D1_INTERPOLATION_MODE_LINEAR);
    bitmapTarget->EndDraw();

    ComPtr<ID2D1Bitmap> cachedBitmap;
    bitmapTarget->GetBitmap(&cachedBitmap);

    d2dContext->CreateCommandList(&commandList);

    d2dContext->SetTarget(commandList.Get());
    d2dContext->BeginDraw();
    d2dContext->DrawBitmap(cachedBitmap.Get(), D2D1::RectF(0,0,width,height));
    d2dContext->EndDraw();

    commandList->Close();*/
    commandListMap[listID] = commandList;

    LOG_INFO_FMT("Draw list ended successfully with ID: %d", listID);
    return listID++;
}

void WinRTGraphicsContext::PushTransform() {
    if (!d2dContext) return;
    D2D1_MATRIX_3X2_F transform;
    d2dContext->GetTransform(&transform);
    D2D1::Matrix3x2F trans(transform.m[0][0],transform.m[0][1],transform.m[1][0],transform.m[1][1],transform.m[2][0],transform.m[2][1]);
    transformStack.push_back(trans);
}

void WinRTGraphicsContext::PopTransform() {
    if (!d2dContext) return;
    if (!transformStack.empty()) {
        d2dContext->SetTransform(transformStack.back());
        transformStack.pop_back();
    }
}

void WinRTGraphicsContext::Translate(float dx, float dy) {
    if (!d2dContext) return;
    D2D1_MATRIX_3X2_F transform;
    d2dContext->GetTransform(&transform);
    transform = transform * D2D1::Matrix3x2F::Translation(dx, dy);
    d2dContext->SetTransform(transform);
}

void WinRTGraphicsContext::Rotate(float angle) {
    if (!d2dContext) return;
    D2D1_MATRIX_3X2_F transform;
    d2dContext->GetTransform(&transform);
    transform = transform * D2D1::Matrix3x2F::Rotation(angle);
    d2dContext->SetTransform(transform);
}

void WinRTGraphicsContext::Scale(float sx, float sy) {
    if (!d2dContext) return;
    D2D1_MATRIX_3X2_F transform;
    d2dContext->GetTransform(&transform);
    transform = transform * D2D1::Matrix3x2F::Scale(sx, sy);
    d2dContext->SetTransform(transform);
}

Microsoft::WRL::ComPtr<ID2D1SolidColorBrush> WinRTGraphicsContext::CreateBrush(const ColorF& color) {
    try {
        Microsoft::WRL::ComPtr<ID2D1SolidColorBrush> brush;
        if (!d2dContext) {
            LOG_ERROR("D2D context not initialized");
            return nullptr;
        }
        HRESULT hr = d2dContext->CreateSolidColorBrush(
            D2D1::ColorF(color.r, color.g, color.b, color.a),
            &brush);
        if (FAILED(hr)) {
            LOG_ERROR_FMT("Failed to create solid color brush: HRESULT 0x%08X", hr);
            return nullptr;
        }
        return brush;
    }
    catch (const std::exception& e) {
        LOG_ERROR_FMT("Error in CreateBrush: %s", e.what());
        return nullptr;
    }
}

// DrawCommand implementations live in module DrawCommands (imported by
// Framework.ixx). Keep this file focused on the graphics/window logic.

// GraphicsWindow 实现
GraphicsWindow::GraphicsWindow() 
    : hwnd(nullptr), hInstance(nullptr), isInitialized(false) {}

GraphicsWindow::~GraphicsWindow() {
    Close();
}

bool GraphicsWindow::Create(const wchar_t* title, int width, int height) {
    try {
        LOG_INFO_FMT("Creating graphics window: %ls (%d x %d)", title, width, height);
        
        // 注册窗口类
        WNDCLASSEX wc = {};
        wc.cbSize = sizeof(WNDCLASSEX);
        wc.style = CS_HREDRAW | CS_VREDRAW;
        wc.cbClsExtra = 0;
        wc.cbWndExtra = sizeof(GraphicsWindow*);
        wc.lpfnWndProc = GraphicsWindow::WindowProc;
        wc.hInstance = GetModuleHandle(nullptr);
        wc.hIcon = NULL;
        wc.hCursor = LoadCursor(nullptr, IDC_ARROW);
        wc.hbrBackground = (HBRUSH)(COLOR_WINDOW + 1);
        wc.lpszClassName = L"WinRTGraphicsWindow";
        wc.hIconSm = NULL;
        
        if (!RegisterClassEx(&wc)) {
            DWORD error = GetLastError();
            LOG_ERROR_FMT("Failed to register window class: Error %d", error);
            return false;
        }
        
        // 创建窗口
        hwnd = CreateWindowEx(
            0,
            L"WinRTGraphicsWindow",
            title,
            WS_OVERLAPPEDWINDOW,
            CW_USEDEFAULT, CW_USEDEFAULT,
            width, height,
            nullptr,
            nullptr,
            wc.hInstance,
            this);
        
        if (!hwnd) {
            DWORD error = GetLastError();
            LOG_ERROR_FMT("Failed to create window: Error %d", error);
            return false;
        }
        
        hInstance = wc.hInstance;
        LOG_INFO("Window created successfully");
        
        // 初始化图形上下文
        if (graphicsContext.Initialize(hwnd)) {
            isInitialized = true;
            LOG_INFO("Graphics context initialized successfully");
            OnCreate();
            LOG_INFO("Window creation completed successfully");
            return true;
        } else {
            LOG_ERROR("Failed to initialize graphics context");
            return false;
        }
    } catch (const std::exception& e) {
        LOG_ERROR_FMT("Error in Create: %s", e.what());
        // 清理窗口
        if (hwnd) {
            DestroyWindow(hwnd);
            hwnd = nullptr;
        }
        return false;
    }
}

void GraphicsWindow::Show() {
    if (hwnd) {
        ShowWindow(hwnd, SW_SHOW);
        UpdateWindow(hwnd);
    }
}

void GraphicsWindow::Hide() {
    if (hwnd) {
        ShowWindow(hwnd, SW_HIDE);
    }
}

void GraphicsWindow::Close() {
    if (hwnd) {
        DestroyWindow(hwnd);
        hwnd = nullptr;
    }
}

void GraphicsWindow::Invalidate() {
    if (hwnd) {
        InvalidateRect(hwnd, nullptr, FALSE);
    }
}

void GraphicsWindow::SetPosition(int x, int y) {
    if (hwnd) {
        SetWindowPos(hwnd, nullptr, x, y, 0, 0, SWP_NOSIZE | SWP_NOZORDER);
    }
}

LRESULT CALLBACK GraphicsWindow::WindowProc(HWND hwnd, UINT msg, WPARAM wParam, LPARAM lParam) {
    GraphicsWindow* window = nullptr;
    
    if (msg == WM_NCCREATE) {
        CREATESTRUCT* create = reinterpret_cast<CREATESTRUCT*>(lParam);
        window = reinterpret_cast<GraphicsWindow*>(create->lpCreateParams);
        SetWindowLongPtr(hwnd, GWLP_USERDATA, reinterpret_cast<LONG_PTR>(window));
    } else {
        window = reinterpret_cast<GraphicsWindow*>(GetWindowLongPtr(hwnd, GWLP_USERDATA));
        if (window && !(msg==WM_CREATE)) {
            return window->HandleMessage(msg, wParam, lParam);
        }//不处理WM_NCCREATE和WM_CREATE
    }
    
    return DefWindowProc(hwnd, msg, wParam, lParam);
}

LRESULT GraphicsWindow::HandleMessage(UINT msg, WPARAM wParam, LPARAM lParam) {
    try {
        switch (msg) {
        case WM_PAINT: {
            PAINTSTRUCT ps;
            BeginPaint(hwnd, &ps);
            
            if (isInitialized) {
                try {
                    graphicsContext.BeginDraw();
                    OnPaint();
                    graphicsContext.ExecuteCommands();
                    graphicsContext.EndDraw();
                    graphicsContext.ClearCommands();
                } catch (const std::exception& e) {
                    LOG_ERROR_FMT("Error during paint operation: %s", e.what());
                    // 即使发生错误，也要继续执行，确保窗口能够正常刷新
                }
            }
            
            EndPaint(hwnd, &ps);
            return 0;
        }
        
        case WM_SIZE: {
            int width = LOWORD(lParam);
            int height = HIWORD(lParam);
            
            if (isInitialized) {
                try {
                    graphicsContext.Resize(width, height);
                } catch (const std::exception& e) {
                    LOG_ERROR_FMT("Error during resize operation: %s", e.what());
                    // 即使发生错误，也要继续执行，确保窗口能够正常调整大小
                }
            }
            
            OnResize(width, height);
            InvalidateRect(hwnd, nullptr, FALSE);
            return 0;
        }
        
        case WM_MOUSEMOVE: {
            int x = GET_X_LPARAM(lParam);
            int y = GET_Y_LPARAM(lParam);
            OnMouseMove(x, y);
            return 0;
        }
        
        case WM_LBUTTONDOWN: {
            int x = GET_X_LPARAM(lParam);
            int y = GET_Y_LPARAM(lParam);
            OnMouseDown(x, y, 1);
            return 0;
        }
        
        case WM_LBUTTONUP: {
            int x = GET_X_LPARAM(lParam);
            int y = GET_Y_LPARAM(lParam);
            OnMouseUp(x, y, 1);
            return 0;
        }
        
        case WM_KEYDOWN:
            OnKeyDown(static_cast<int>(wParam));
            return 0;
            
        case WM_KEYUP:
            OnKeyUp(static_cast<int>(wParam));
            return 0;
            
        case WM_DESTROY:
            OnDestroy();
            PostQuitMessage(0);
            return 0;
        }
        
        return DefWindowProc(hwnd, msg, wParam, lParam);
    } catch (const std::exception& e) {
        LOG_ERROR_FMT("Error in HandleMessage: %s", e.what());
        // 即使发生未捕获的异常，也要确保消息处理能够继续
        return DefWindowProc(hwnd, msg, wParam, lParam);
    }
}

// GraphicsApplication 实现
GraphicsApplication& GraphicsApplication::GetInstance() {
    static GraphicsApplication instance;
    return instance;
}

bool GraphicsApplication::Initialize(HINSTANCE hInstance) {
    this->hInstance = hInstance;
    return true;
}

int GraphicsApplication::Run() {
    MSG msg = {};
    isRunning = true;
    
    while (isRunning && GetMessage(&msg, nullptr, 0, 0)) {
        TranslateMessage(&msg);
        DispatchMessage(&msg);
    }
    
    return static_cast<int>(msg.wParam);
}

void GraphicsApplication::Exit() {
    isRunning = false;
    PostQuitMessage(0);
}

void GraphicsApplication::RegisterWindow(GraphicsWindow* window) {
    windows.push_back(window);
}

void GraphicsApplication::UnregisterWindow(GraphicsWindow* window) {
    auto it = std::find(windows.begin(), windows.end(), window);
    if (it != windows.end()) {
        windows.erase(it);
    }
}
module;

#ifdef CONTEXT_DRAW_LOG
#define CONTEXT_DRAW_LogTrace(msg) LogTrace(msg)
#else
#define CONTEXT_DRAW_LogTrace(msg)
#endif

module Framework.Graphics;

import Framework.Platform;

using namespace Microsoft::WRL;
using namespace Microsoft::WRL::Wrappers;

import Framework.Tools.As;
import Framework.DrawCommands;
import Utils;
import Logger;

// 初始化消息分发器队列
bool InitializeDispatcherQueue() {
    LogInfo("初始化窗口消息分发器队列");
    
    DispatcherQueueOptions options = {
        sizeof(DispatcherQueueOptions),
        DQTYPE_THREAD_CURRENT,
        DQTAT_COM_STA
    };
    PDISPATCHERQUEUECONTROLLER dispatcherQueueController = nullptr;
    
    HRESULT hr = CreateDispatcherQueueController(
        options,
        &dispatcherQueueController);
    
    if (Succeeded(hr)) {
        LogInfo("窗口消息分发器队列初始化成功");
        return true;
    } else {
        LogErrorFormat("窗口消息分发器队列初始化失败: HRESULT 0x%08X", hr);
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
    LogInfo("初始化窗口绘制上下文");
    if (!hwnd) {
        LogError("空的窗口句柄");
        return false;
    }
    this->hwnd = hwnd;
    
    // 初始化Dispatcher队列
    if (!InitializeDispatcherQueue()) {
        LogError("窗口详细分发器初始化失败");
        return false;
    }

    // 初始化COM
    if (!InitializeCOM())
    {
        LogError("COM初始化失败");
        return false;
    }
    
    // 初始化Composition
    if (!InitializeComposition(hwnd)) {
        LogError("绘图作业初始化失败");
        return false;
    }
    
    // 初始化D3D11
    if (!InitializeD3D11()) {
        LogError("D3D11初始化失败");
        return false;
    }
    
    // 创建交换链
    if (!CreateSwapChain()) {
        LogError("交换链创建失败");
        return false;
    }
    
    // 初始化D2D
    if (!InitializeD2D()) {
        LogError("D2D初始化失败");
        return false;
    }
    
    // 初始化DWrite
    if (!InitializeDWrite()) {
        LogError("DWrite初始化失败");
        return false;
    }
    
    LogInfo("窗口绘制上下文初始化成功");
    return true;
}

bool WinRTGraphicsContext::InitializeCOM()
{
    LogInfo("正在初始化COM");

    HRESULT hr = CoInitializeEx(nullptr, COINIT_MULTITHREADED);
    if (Failed(hr)) {
        LogErrorFormat("COM初始化失败: HRESULT 0x%08X", hr);
        return false;
    }

    LogInfo("COM初始化成功");
    return true;
}

bool WinRTGraphicsContext::InitializeComposition(HWND hwnd) {
    LogInfo("正在初始化Composition");
    if (!hwnd) {
        LogError("空窗口句柄");
        return false;
    }
    HRESULT hr = S_OK;
    
    // 创建Compositor
    ComPtr<IActivationFactory> activationFactory;
    hr = GetActivationFactory(
        HStringReference(L"Windows.UI.Composition.Compositor").Get(),
        &activationFactory);
    if (Failed(hr)) {
        LogErrorFormat("获取Activation Factory失败: HRESULT 0x%08X", hr);
        return false;
    }

    hr = activationFactory->ActivateInstance(&compositor);
    if (Failed(hr))
    {
        LogErrorFormat("激活Compositor失败: HRESULT 0x%08X", hr);
        return false;
    }

    ComPtr<IDesktopWindowTarget> desktopTarget;
    ComPtr<ICompositorDesktopInterop> desktopInterop;
    hr = compositor.As(&desktopInterop);
    if (Failed(hr)) {
        LogErrorFormat("获取Compositor Desktop Interop失败: HRESULT 0x%08X", hr);
        return false;
    }
    
    hr = desktopInterop->CreateDesktopWindowTarget(hwnd, TRUE, &desktopTarget);
    if (Failed(hr)) {
        LogErrorFormat("创建Desktop Window Target失败: HRESULT 0x%08X", hr);
        return false;
    }
    
    // 创建根视觉对象
    hr = compositor->CreateSpriteVisual(&rootVisual);
    if (Failed(hr)) {
        LogErrorFormat("创建Root Visual失败: HRESULT 0x%08X", hr);
        return false;
    }

    // 将桌面目标存储到成员 target（如果成员可转换）
    hr = desktopTarget.As(&target);
    if (Failed(hr)) {
        LogErrorFormat("转换Desktop Window Target失败: HRESULT 0x%08X", hr);
        return false;
    }

    // 将根视觉设置到桌面目标，这会把我们的视觉链连接到窗口
    hr = target->put_Root(As<IVisual>(rootVisual).Get());
    if (Failed(hr)) {
        LogErrorFormat("设置Root Visual失败: HRESULT 0x%08X", hr);
        return false;
    }

    // 转化成ICompositorInterop存储
    hr = desktopInterop.As(&compositorInterop);
    if (Failed(hr)) {
        LogErrorFormat("获取Compositor Interop失败: HRESULT 0x%08X", hr);
        return false;
    }
    
    LogInfo("Composition初始化成功");
    return true;
}

bool WinRTGraphicsContext::InitializeD3D11() {
    LogInfo("正在初始化D3D11");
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
            std::size(featureLevels),
            D3D11_SDK_VERSION,
            &d3d11Device,
            &d3dFeatureLevel,
            &d3d11DeviceContext
        );
    if (Failed(hr)) {
        LogErrorFormat("创建D3D11设备失败: HRESULT 0x%08X", hr);
        return false;
    }
    LogInfoFormat("D3D11设备创建成功，特性级别: %d.%d", 
                 d3dFeatureLevel >> 8, d3dFeatureLevel & 0xFF);
    
    LogInfo("D3D11初始化成功");
    return true;
}

bool WinRTGraphicsContext::CreateSwapChain() {
    LogInfo("正在创建交换链");
    if (!d3d11Device || !hwnd) {
        LogError("缺少创建交换链所需的组件");
        return false;
    }
    
    // 获取DXGI设备
    ComPtr<IDXGIDevice> dxgiDevice;
    HRESULT hr = d3d11Device.As(&dxgiDevice);
    if (Failed(hr)) {
        LogErrorFormat("获取DXGI设备失败: HRESULT 0x%08X", hr);
        return false;
    }
    
    // 获取DXGI适配器
    ComPtr<IDXGIAdapter> dxgiAdapter;
    hr = dxgiDevice->GetAdapter(&dxgiAdapter);
    if (Failed(hr)) {
        LogErrorFormat("获取DXGI适配器失败: HRESULT 0x%08X", hr);
        return false;
    }
    
    // 获取DXGI工厂
    ComPtr<IDXGIFactory2> dxgiFactory;
    hr = dxgiAdapter->GetParent(__uuidof(IDXGIFactory2), &dxgiFactory);
    if (Failed(hr)) {
        LogErrorFormat("获取DXGI工厂失败: HRESULT 0x%08X", hr);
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
    // 无 ALLOW_MODE_SWITCH：该标志仅配合 ResizeTarget/SetFullscreenState 的显示模式切换，
    // 本项目无边框全屏永不使用；此前绑在 vsyncEnabled 上是错误耦合（FLIP_DISCARD 下无作用）
    swapChainDesc.Flags = 0;

    // 创建交换链
    hr = dxgiFactory->CreateSwapChainForHwnd(
        d3d11Device.Get(),
        hwnd,
        &swapChainDesc,
        nullptr,
        nullptr,
        &dxgiSwapChain1
    );
    if (Failed(hr)) {
        LogErrorFormat("创建交换链失败: HRESULT 0x%08X", hr);
        return false;
    }

    hr = dxgiSwapChain1.As(&dxgiSwapChain);
    if (Failed(hr)) {
        LogErrorFormat("交换链版本兼容失败: HRESULT 0x%08X", hr);
        return false;
    }

    // 后备缓冲 RTV（后处理最终合成目标）
    ComPtr<ID3D11Texture2D> backBuffer;
    hr = dxgiSwapChain->GetBuffer(0, __uuidof(ID3D11Texture2D), &backBuffer);
    if (Failed(hr)) {
        LogErrorFormat("获取交换链缓冲区失败: HRESULT 0x%08X", hr);
        return false;
    }
    hr = d3d11Device->CreateRenderTargetView(backBuffer.Get(), nullptr, &m_backBufferRTV);
    if (Failed(hr)) {
        LogErrorFormat("创建后备缓冲 RTV 失败: HRESULT 0x%08X", hr);
        return false;
    }

    // 禁用DXGI调试消息
    dxgiFactory->MakeWindowAssociation(hwnd, DXGI_MWA_NO_ALT_ENTER | DXGI_MWA_NO_WINDOW_CHANGES);

    LogInfoFormat("交换链创建成功: %dx%d", width, height);
    return true;
}

bool WinRTGraphicsContext::InitializeD2D() {
    LogInfo("正在初始化D2D");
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
    if (Failed(hr)) {
        LogErrorFormat("创建D2D工厂失败: HRESULT 0x%08X", hr);
        return false;
    }

    // 获取DXGI设备
    ComPtr<IDXGIDevice> dxgiDevice;
    hr = d3d11Device.As(&dxgiDevice);
    if (Failed(hr)) {
        LogErrorFormat("获取DXGI设备失败: HRESULT 0x%08X", hr);
        return false;
    }
    
    // 创建D2D设备
    hr = d2dFactory->CreateDevice(dxgiDevice.Get(), &d2dDevice);
    if (Failed(hr)) {
        LogErrorFormat("创建D2D设备失败: HRESULT 0x%08X", hr);
        return false;
    }
    
    // 创建D2D设备上下文
    hr = d2dDevice->CreateDeviceContext(D2D1_DEVICE_CONTEXT_OPTIONS_NONE, &d2dContext);
    if (Failed(hr)) {
        LogErrorFormat("创建D2D设备上下文失败: HRESULT 0x%08X", hr);
        return false;
    }

    // D2D DIP→像素映射与窗口 DPI 对齐（逻辑像素坐标系；GetDpiForWindow 为唯一 DPI 源）
    float windowDpi = GetDpiForWindow(hwnd);
    if (windowDpi <= 0) windowDpi = 96.0f;
    d2dContext->SetDpi(windowDpi, windowDpi);
    dpiScale = windowDpi / 96.0f;

    // 创建后备缓冲区位图
    ComPtr<IDXGISurface> dxgiSurface;
    hr = dxgiSwapChain->GetBuffer(0, __uuidof(IDXGISurface), &dxgiSurface);
    if (Failed(hr)) {
        LogErrorFormat("获取交换链缓冲区失败: HRESULT 0x%08X", hr);
        return false;
    }
    
    D2D1_BITMAP_PROPERTIES1 bitmapProperties = BitmapProperties1(
        static_cast<D2D1_BITMAP_OPTIONS>(D2D1_BITMAP_OPTIONS_TARGET | D2D1_BITMAP_OPTIONS_CANNOT_DRAW),
        PixelFormat(DXGI_FORMAT_B8G8R8A8_UNORM, D2D1_ALPHA_MODE_IGNORE),
        96.0f, 96.0f // DPI
    );
    
    hr = d2dContext->CreateBitmapFromDxgiSurface(dxgiSurface.Get(), bitmapProperties, &backBufferBitmap);
    if (Failed(hr)) {
        LogErrorFormat("创建后备缓冲区位图失败: HRESULT 0x%08X", hr);
        return false;
    }

    // 后处理通道（着色器编译失败时优雅降级：SetEffect 保持 None）
    if (!m_postProcess.Initialize(d3d11Device.Get(), d3d11DeviceContext.Get(), d2dContext.Get())) {
        LogWarning("后处理通道初始化失败（可能功能级别 < 11），保持无后处理");
    }
    m_postProcess.Resize(width, height);

    // 设置D2D目标
    d2dContext->SetTarget(backBufferBitmap.Get());

    LogInfo("D2D初始化成功");
    return true;
}

bool WinRTGraphicsContext::InitializeDWrite() {
    LogInfo("正在初始化DWrite");
    HRESULT hr = DWriteCreateFactory(DWRITE_FACTORY_TYPE_SHARED,
                                     __uuidof(IDWriteFactory),
                                     reinterpret_cast<IUnknown**>(dwriteFactory.GetAddressOf()));
    if (Failed(hr)) {
        LogErrorFormat("创建DWrite工厂失败: HRESULT 0x%08X", hr);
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
    
    if (Failed(hr)) {
        LogErrorFormat("创建默认文本格式失败: HRESULT 0x%08X", hr);
        return false;
    }
    
    LogInfo("DWrite初始化成功");
    return true;
}

void WinRTGraphicsContext::SetVSync(bool enabled) {
    vsyncEnabled = enabled;
    LogInfoFormat("垂直同步已%s", enabled ? "启用" : "禁用");
}

void WinRTGraphicsContext::SetPostProcessEffect(PostProcessEffect effect) {
    m_postProcess.SetEffect(effect);
}

void WinRTGraphicsContext::UpdateDpiScale(float scale) {
    dpiScale = scale;
    if (d2dContext) {
        float windowDpi = GetDpiForWindow(hwnd);
        if (windowDpi > 0) {
            d2dContext->SetDpi(windowDpi, windowDpi);
        }
    }
}

bool WinRTGraphicsContext::BeginDraw() {
    CONTEXT_DRAW_LogTrace("开始绘制操作");
    if (!d2dContext) {
        LogError("D2D上下文未初始化");
        return false;
    }

    // 后处理启用时 D2D 绘制到离屏目标，否则直接绘制到交换链后备缓冲（默认零开销路径）
    d2dContext->SetTarget(m_postProcess.IsEnabled() ? m_postProcess.GetTargetBitmap() : backBufferBitmap.Get());

    d2dContext->BeginDraw();
    CONTEXT_DRAW_LogTrace("绘制操作启动成功");
    return true;
}

bool WinRTGraphicsContext::EndDraw() {
    CONTEXT_DRAW_LogTrace("结束绘制操作");
    if (!d2dContext) {
        LogError("D2D上下文未初始化");
        return false;
    }
    
    HRESULT hr = d2dContext->EndDraw();
    if (Failed(hr)) {
        LogErrorFormat("结束绘制失败: HRESULT 0x%08X", hr);
        return false;
    }

    // 后处理合成（离屏目标 → 全屏三角形着色器 → 后备缓冲）
    if (m_postProcess.IsEnabled() && m_backBufferRTV) {
        m_frameTime = std::chrono::duration<float>(
            std::chrono::steady_clock::now() - m_frameStart).count();
        m_postProcess.Render(m_backBufferRTV.Get(), m_frameTime);
    }

    // 呈现交换链
    if (dxgiSwapChain) {
        hr = dxgiSwapChain->Present(vsyncEnabled ? 1 : 0, 0);
        if (Failed(hr) && hr != DXGI_ERROR_DEVICE_REMOVED && hr != DXGI_ERROR_DEVICE_RESET) {
            LogErrorFormat("呈现交换链失败: HRESULT 0x%08X", hr);
            return false;
        }
    }

    CONTEXT_DRAW_LogTrace("绘制操作成功结束");
    return true;
}

bool WinRTGraphicsContext::Resize(UINT newWidth, UINT newHeight) {
    LogInfoFormat("Resizing graphics context to %u x %u", newWidth, newHeight);
    if (width != newWidth || height != newHeight) {
        if (newWidth == 0 || newHeight == 0) {
            return false;
        }

        // 调整交换链大小
        if (dxgiSwapChain) {
            // 释放资源（先解除 D2D 目标引用，否则后备缓冲被占用，ResizeBuffers 报 DXGI_ERROR_INVALID_CALL）
            d2dContext->SetTarget(nullptr);
            backBufferBitmap = nullptr;
            m_backBufferRTV = nullptr;

            // 调整交换链大小（无 ALLOW_MODE_SWITCH：与创建时一致，见 CreateSwapChain 注释）
            HRESULT hr = dxgiSwapChain->ResizeBuffers(
                2, // 保持与创建时相同的缓冲区数量
                newWidth,
                newHeight,
                DXGI_FORMAT_B8G8R8A8_UNORM,
                0
            );
            if (Failed(hr)) {
                // 失败不提交新尺寸：成员保持旧值，下次 WM_SIZE（尺寸变化）可重试，
                // 避免成员已更新但交换链未跟上导致的永久黑屏/按钮失效
                LogErrorFormat("调整交换链大小失败: HRESULT 0x%08X", hr);
                return false;
            }

            // 重新创建后备缓冲区位图与 RTV（后处理合成目标）
            ComPtr<IDXGISurface> dxgiSurface;
            hr = dxgiSwapChain->GetBuffer(0, __uuidof(IDXGISurface), &dxgiSurface);
            if (Failed(hr)) {
                LogErrorFormat("获取交换链缓冲区失败: HRESULT 0x%08X", hr);
                return false;
            }

            D2D1_BITMAP_PROPERTIES1 bitmapProperties = BitmapProperties1(
                static_cast<D2D1_BITMAP_OPTIONS>(D2D1_BITMAP_OPTIONS_TARGET | D2D1_BITMAP_OPTIONS_CANNOT_DRAW),
                PixelFormat(DXGI_FORMAT_B8G8R8A8_UNORM, D2D1_ALPHA_MODE_IGNORE),
                96.0f, 96.0f // DPI
            );

            hr = d2dContext->CreateBitmapFromDxgiSurface(dxgiSurface.Get(), bitmapProperties, &backBufferBitmap);
            if (Failed(hr)) {
                LogErrorFormat("创建后备缓冲区位图失败: HRESULT 0x%08X", hr);
                return false;
            }

            ComPtr<ID3D11Texture2D> backBuffer;
            hr = dxgiSwapChain->GetBuffer(0, __uuidof(ID3D11Texture2D), &backBuffer);
            if (Failed(hr)) {
                LogErrorFormat("获取交换链缓冲区失败: HRESULT 0x%08X", hr);
                return false;
            }
            hr = d3d11Device->CreateRenderTargetView(backBuffer.Get(), nullptr, &m_backBufferRTV);
            if (Failed(hr)) {
                LogErrorFormat("创建后备缓冲 RTV 失败: HRESULT 0x%08X", hr);
                return false;
            }

            // 交换链/后备缓冲重建成功后提交新尺寸（后续渲染与后处理按新尺寸工作）
            width = newWidth;
            height = newHeight;

            // 后处理离屏目标随窗口尺寸重建（effect == None 时 no-op）
            m_postProcess.Resize(width, height);

            // 设置D2D目标
            d2dContext->SetTarget(backBufferBitmap.Get());
        }
        
        if (rootVisual) {
            ABIVector2 size = {static_cast<float>(width), static_cast<float>(height)};
            //转化成IVisual再put_Size
            ComPtr<IVisual> visual;
            HRESULT hr = rootVisual.As(&visual);
            if (Failed(hr)) {
                LogErrorFormat("Failed to get IVisual interface: HRESULT 0x%08X", hr);
                return false;
            }
            
            hr = visual->put_Size(size);
            if (Failed(hr)) {
                LogErrorFormat("Failed to set visual size: HRESULT 0x%08X", hr);
                return false;
            }
        }
        LogInfo("Resize completed successfully");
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

float WinRTGraphicsContext::MeasureText(const std::wstring& text, float fontSize) const {
    if (text.empty() || !dwriteFactory) return 0.0f;

    auto textFormat = GetTextFormat(fontSize);
    if (!textFormat) return 0.0f;

    ComPtr<IDWriteTextLayout> layout;
    HRESULT hr = dwriteFactory->CreateTextLayout(
        text.c_str(),
        static_cast<UINT32>(text.length()),
        textFormat.Get(),
        1000.0f,   // 最大宽度（MeasureText 只关心自然宽度）
        100.0f,
        &layout);
    if (Failed(hr) || !layout) return 0.0f;

    DWRITE_TEXT_METRICS metrics{};
    layout->GetMetrics(&metrics);
    return metrics.width;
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
    CONTEXT_DRAW_LogTrace("开始执行绘图命令");
    bool allCommandsExecuted = true;
    for (auto& command : drawCommands) {
        if (command) {
            command->Execute(d2dContext.Get());
        }
    }
    CONTEXT_DRAW_LogTrace("绘图命令成功执行");
    return allCommandsExecuted;
}

void WinRTGraphicsContext::ClearCommands() {
    drawCommands.clear();
}

bool WinRTGraphicsContext::BeginDrawList() {
    LogDebug("Beginning draw list");
    if (!d2dContext) {
        LogError("D2D context not initialized");
        return false;
    }
    // 创建 CommandList
    HRESULT hr = d2dContext->CreateCommandList(&commandList);
    if (Failed(hr)) {
        LogErrorFormat("Failed to create command list: HRESULT 0x%08X", hr);
        return false;
    }

    if (!commandList) {
        LogError("Command list creation failed");
        return false;
    }

    d2dContext->SetTarget(commandList.Get());
    d2dContext->BeginDraw();
    LogDebug("Draw list started successfully");
    return true;
}

int WinRTGraphicsContext::EndDrawList() {
    LogInfo("Ending draw list");
    static ListID listID = 0;
    if (!d2dContext) {
        LogError("D2D context not initialized");
        return -1;
    }
    
    HRESULT hr = d2dContext->EndDraw();
    if (Failed(hr)) {
        LogErrorFormat("Failed to end draw: HRESULT 0x%08X", hr);
        return -1;
    }

    if (!commandList) {
        LogError("Command list not initialized");
        return -1;
    }
    
    hr = commandList->Close();
    if (Failed(hr)) {
        LogErrorFormat("Failed to close command list: HRESULT 0x%08X", hr);
        return -1;
    }
    /*
    D2D1_PIXEL_FORMAT pixelFormat = PixelFormat(
        DXGI_FORMAT_B8G8R8A8_UNORM,
        D2D1_ALPHA_MODE_IGNORE
        );
    ComPtr<ID2D1BitmapRenderTarget> bitmapTarget;
    d2dContext->CreateCompatibleRenderTarget(
        D2DSizeF(width,height),
        D2D1::SizeU(1,1),
        pixelFormat,
        &bitmapTarget
    );
    bitmapTarget->BeginDraw();
    bitmapTarget->Clear(D2DColorF(1.0f, 1.0f, 1.0f, 1.0f));
    ComPtr<ID2D1DeviceContext> bitmapContext;
    HRESULT hr = bitmapTarget.As(&bitmapContext);
    bitmapContext->DrawImage(commandList.Get(), D2D1_INTERPOLATION_MODE_LINEAR);
    bitmapTarget->EndDraw();

    ComPtr<ID2D1Bitmap> cachedBitmap;
    bitmapTarget->GetBitmap(&cachedBitmap);

    d2dContext->CreateCommandList(&commandList);

    d2dContext->SetTarget(commandList.Get());
    d2dContext->BeginDraw();
    d2dContext->DrawBitmap(cachedBitmap.Get(), D2DRectF(0,0,width,height));
    d2dContext->EndDraw();

    commandList->Close();*/
    commandListMap[listID] = commandList;

    LogInfoFormat("Draw list ended successfully with ID: %d", listID);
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
    transform = transform * Matrix3x2F::Translation(dx, dy);
    d2dContext->SetTransform(transform);
}

void WinRTGraphicsContext::Rotate(float angle) {
    if (!d2dContext) return;
    D2D1_MATRIX_3X2_F transform;
    d2dContext->GetTransform(&transform);
    transform = transform * Matrix3x2F::Rotation(angle);
    d2dContext->SetTransform(transform);
}

void WinRTGraphicsContext::Scale(float sx, float sy) {
    if (!d2dContext) return;
    D2D1_MATRIX_3X2_F transform;
    d2dContext->GetTransform(&transform);
    transform = transform * Matrix3x2F::Scale(sx, sy);
    d2dContext->SetTransform(transform);
}

Microsoft::WRL::ComPtr<ID2D1SolidColorBrush> WinRTGraphicsContext::CreateBrush(const ColorF& color) {
    try {
        Microsoft::WRL::ComPtr<ID2D1SolidColorBrush> brush;
        if (!d2dContext) {
            LogError("D2D context not initialized");
            return nullptr;
        }
        HRESULT hr = d2dContext->CreateSolidColorBrush(
            D2DColorF(color.r, color.g, color.b, color.a),
            &brush);
        if (Failed(hr)) {
            LogErrorFormat("Failed to create solid color brush: HRESULT 0x%08X", hr);
            return nullptr;
        }
        return brush;
    }
    catch (const std::exception& e) {
        LogErrorFormat("Error in CreateBrush: %s", e.what());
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
        LogInfoFormat("Creating graphics window: %ls (%d x %d)", title, width, height);
        
        // 注册窗口类
        WNDCLASSEX wc = {};
        wc.cbSize = sizeof(WNDCLASSEX);
        wc.style = CS_HREDRAW | CS_VREDRAW;
        wc.cbClsExtra = 0;
        wc.cbWndExtra = sizeof(GraphicsWindow*);
        wc.lpfnWndProc = GraphicsWindow::WindowProc;
        wc.hInstance = GetModuleHandleW(nullptr);
        wc.hIcon = nullptr;
        wc.hCursor = LoadCursorW(nullptr, reinterpret_cast<LPCWSTR>(static_cast<uintptr_t>(32512)));
        wc.hbrBackground = (HBRUSH)(COLOR_WINDOW + 1);
        wc.lpszClassName = L"WinRTGraphicsWindow";
        wc.hIconSm = nullptr;
        
        if (!RegisterClassExW(&wc)) {
            DWORD error = GetLastError();
            LogErrorFormat("Failed to register window class: Error %d", error);
            return false;
        }
        
        // 创建窗口（width/height 为逻辑客户区尺寸 → 物理像素 → 外层窗口矩形）
        float dpi = GetDpiForSystem();
        if (dpi <= 0) dpi = 96.0f;
        RECT rc{0, 0,
                static_cast<LONG>(std::lround(width * dpi / 96.0f)),
                static_cast<LONG>(std::lround(height * dpi / 96.0f))};
        AdjustWindowRectEx(&rc, WS_OVERLAPPEDWINDOW, FALSE, 0);
        hwnd = CreateWindowExW(
            0,
            L"WinRTGraphicsWindow",
            title,
            WS_OVERLAPPEDWINDOW,
            CW_USEDEFAULT, CW_USEDEFAULT,
            rc.right - rc.left, rc.bottom - rc.top,
            nullptr,
            nullptr,
            wc.hInstance,
            this);

        if (!hwnd) {
            DWORD error = GetLastError();
            LogErrorFormat("Failed to create window: Error %d", error);
            return false;
        }

        // DPI 缩放系数（此后窗口尺寸/鼠标坐标经此换算为逻辑像素）
        dpi = GetDpiForWindow(hwnd);
        if (dpi <= 0) dpi = 96.0f;
        dpiScale = dpi / 96.0f;
        graphicsContext.UpdateDpiScale(dpiScale);

        hInstance = wc.hInstance;
        LogInfo("Window created successfully");

        // 初始化图形上下文
        if (graphicsContext.Initialize(hwnd)) {
            isInitialized = true;
            LogInfo("Graphics context initialized successfully");
            OnCreate();
            LogInfo("Window creation completed successfully");
            return true;
        } else {
            LogError("Failed to initialize graphics context");
            return false;
        }
    } catch (const std::exception& e) {
        LogErrorFormat("Error in Create: %s", e.what());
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

bool GraphicsWindow::SetFullscreen(bool fullscreen) {
    if (!hwnd) return false;
    if (fullscreen == isFullscreen) return true;

    if (fullscreen) {
        // 保存窗口模式矩形，供退出全屏时恢复
        GetWindowRect(hwnd, &windowedRect);

        // 目标监视器矩形（无边框全屏铺满整个显示器）
        MONITORINFO mi{};
        mi.cbSize = sizeof(mi);
        HMONITOR monitor = MonitorFromWindow(hwnd, MONITOR_DEFAULTTONEAREST);
        if (!GetMonitorInfoW(monitor, &mi)) {
            LogError("Failed to get monitor info for fullscreen");
            return false;
        }

        // 先改样式再 SetWindowPos(SWP_FRAMECHANGED)：
        // WM_SIZE 自然驱动交换链 Resize / 屏幕尺寸源 / 相机视口跟随
        LONG_PTR style = GetWindowLongPtrW(hwnd, GWL_STYLE);
        SetWindowLongPtrW(hwnd, GWL_STYLE, (style & ~WS_OVERLAPPEDWINDOW) | WS_POPUP);
        SetWindowPos(hwnd, HWND_TOP,
            mi.rcMonitor.left, mi.rcMonitor.top,
            mi.rcMonitor.right - mi.rcMonitor.left, mi.rcMonitor.bottom - mi.rcMonitor.top,
            SWP_FRAMECHANGED | SWP_NOACTIVATE);
    } else {
        // 恢复窗口模式（样式 + 原矩形）
        LONG_PTR style = GetWindowLongPtrW(hwnd, GWL_STYLE);
        SetWindowLongPtrW(hwnd, GWL_STYLE, (style & ~WS_POPUP) | WS_OVERLAPPEDWINDOW);
        SetWindowPos(hwnd, nullptr,
            windowedRect.left, windowedRect.top,
            windowedRect.right - windowedRect.left, windowedRect.bottom - windowedRect.top,
            SWP_FRAMECHANGED | SWP_NOACTIVATE);
    }

    isFullscreen = fullscreen;
    LogInfoFormat("无边框全屏已%s", fullscreen ? "启用" : "禁用");
    return true;
}

LRESULT __stdcall GraphicsWindow::WindowProc(HWND hwnd, UINT msg, WPARAM wParam, LPARAM lParam) {
    GraphicsWindow* window = nullptr;
    
    if (msg == WM_NCCREATE) {
        CREATESTRUCT* create = reinterpret_cast<CREATESTRUCT*>(lParam);
        window = reinterpret_cast<GraphicsWindow*>(create->lpCreateParams);
        SetWindowLongPtrW(hwnd, GWLP_USERDATA, reinterpret_cast<LONG_PTR>(window));
    } else {
        window = reinterpret_cast<GraphicsWindow*>(GetWindowLongPtrW(hwnd, GWLP_USERDATA));
        if (window && !(msg==WM_CREATE)) {
            return window->HandleMessage(msg, wParam, lParam);
        }//不处理WM_NCCREATE和WM_CREATE
    }
    
    return DefWindowProcW(hwnd, msg, wParam, lParam);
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
                    LogErrorFormat("Error during paint operation: %s", e.what());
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
                    // 交换链取物理像素；下游（OnResize/游戏层）取逻辑像素
                    graphicsContext.Resize(width, height);
                } catch (const std::exception& e) {
                    LogErrorFormat("Error during resize operation: %s", e.what());
                    // 即使发生错误，也要继续执行，确保窗口能够正常调整大小
                }
            }

            OnResize(static_cast<int>(width / dpiScale), static_cast<int>(height / dpiScale));
            InvalidateRect(hwnd, nullptr, FALSE);
            return 0;
        }

        case WM_DPICHANGED: {
            // 窗口跨 DPI 监视器迁移：更新缩放系数并按系统建议矩形重排（经 WM_SIZE 自然传导）
            UINT newDpi = HIWORD(wParam);
            if (newDpi > 0) {
                dpiScale = newDpi / 96.0f;
                graphicsContext.UpdateDpiScale(dpiScale);
                RECT* suggestedRect = reinterpret_cast<RECT*>(lParam);
                if (suggestedRect) {
                    SetWindowPos(hwnd, nullptr,
                        suggestedRect->left, suggestedRect->top,
                        suggestedRect->right - suggestedRect->left, suggestedRect->bottom - suggestedRect->top,
                        SWP_NOZORDER | SWP_NOACTIVATE);
                }
            }
            return 0;
        }

        case WM_MOUSEMOVE: {
            // 物理像素 → 逻辑像素（唯一切换点；下游 InputSystem/UI/相机全用逻辑像素）
            int x = GET_X_LPARAM(lParam);
            int y = GET_Y_LPARAM(lParam);
            OnMouseMove(static_cast<int>(x / dpiScale), static_cast<int>(y / dpiScale));
            return 0;
        }

        case WM_LBUTTONDOWN: {
            int x = GET_X_LPARAM(lParam);
            int y = GET_Y_LPARAM(lParam);
            OnMouseDown(static_cast<int>(x / dpiScale), static_cast<int>(y / dpiScale), 1);
            return 0;
        }

        case WM_LBUTTONUP: {
            int x = GET_X_LPARAM(lParam);
            int y = GET_Y_LPARAM(lParam);
            OnMouseUp(static_cast<int>(x / dpiScale), static_cast<int>(y / dpiScale), 1);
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
        
        return DefWindowProcW(hwnd, msg, wParam, lParam);
    } catch (const std::exception& e) {
        LogErrorFormat("Error in HandleMessage: %s", e.what());
        // 即使发生未捕获的异常，也要确保消息处理能够继续
        return DefWindowProcW(hwnd, msg, wParam, lParam);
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
    
    while (isRunning && GetMessageW(&msg, nullptr, 0, 0)) {
        TranslateMessage(&msg);
        DispatchMessageW(&msg);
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
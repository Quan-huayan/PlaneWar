module;

#include "../../pch.h"

#ifdef CONTEXT_DRAW_LOG
#define CONTEXT_DRAW_LOG_TRACE(msg) LOG_TRACE(msg)
#else
#define CONTEXT_DRAW_LOG_TRACE(msg)
#endif

module Framework.Graphics;

using namespace Microsoft::WRL;
using namespace Microsoft::WRL::Wrappers;

import Framework.As;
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
    : hwnd(nullptr), width(0), height(0) {}

WinRTGraphicsContext::~WinRTGraphicsContext() {
    d2dContext = nullptr;
    d2dDevice = nullptr;
    d2dFactory = nullptr;
    dwriteFactory = nullptr;
    defaultTextFormat = nullptr;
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
    
    // 创建绘制表面
    CreateDrawingSurface();
    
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

bool WinRTGraphicsContext::InitializeD2D() {
    LOG_INFO("正在初始化D2D");
    HRESULT hr = S_OK;
    
    // 创建D3D11设备
    uint32_t createDeviceFlags = D3D11_CREATE_DEVICE_BGRA_SUPPORT;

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
    ComPtr<ID3D11DeviceContext> d3DImmediateContext;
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
            &d3DImmediateContext
        );
    if (FAILED(hr)) {
        LOG_ERROR_FMT("创建D3D11设备失败: HRESULT 0x%08X", hr);
        return false;
    }
    LOG_INFO_FMT("D3D11设备创建成功，特性级别: %d.%d", 
                 d3dFeatureLevel >> 8, d3dFeatureLevel & 0xFF);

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

bool WinRTGraphicsContext::CreateDrawingSurface() {
    LOG_INFO("正在创建设绘表面");
    if (!graphicsDevice) {
        if (!compositorInterop || !d2dDevice) {
            LOG_ERROR("缺少创建设绘设备所需的组件");
            return false;
        }

        //此处因接口支持原因屏蔽掉HR检查
        compositorInterop->CreateGraphicsDevice(d2dDevice.Get(), &graphicsDevice);
        /*HRESULT hr = compositorInterop->CreateGraphicsDevice(d2dDevice.Get(), &graphicsDevice);
        if (FAILED(hr)) {
            LOG_ERROR_FMT("Failed to create graphics device: HRESULT 0x%08X", hr);
            return false;
        }*/
    }
    
    if (graphicsDevice && width > 0 && height > 0) {
        ABI::Windows::Foundation::Size size= {static_cast<float>(width),static_cast<float>(height)};
        HRESULT hr = graphicsDevice->CreateDrawingSurface(
            size,
            ABI::Windows::Graphics::DirectX::DirectXPixelFormat_B8G8R8A8UIntNormalized,
            ABI::Windows::Graphics::DirectX::DirectXAlphaMode_Premultiplied,
            &drawingSurface);

        if (FAILED(hr)) {
            LOG_ERROR_FMT("创建设绘表面失败: HRESULT 0x%08X", hr);
            return false;
        }

        // If we successfully created the drawing surface, create a surface brush and attach it
        // to the root visual so composition can present our drawing surface.
        if (drawingSurface && compositor && rootVisual) {
            ComPtr<ABI::Windows::UI::Composition::ICompositionSurfaceBrush> surfaceBrush;
            HRESULT hr2 = compositor->CreateSurfaceBrush(&surfaceBrush);
            if (FAILED(hr2)) {
                LOG_ERROR_FMT("Failed to create surface brush: HRESULT 0x%08X", hr2);
                return false;
            }
            if (surfaceBrush) {
                // bind the drawingSurface to the brush
                surfaceBrush->put_Surface(As<ABI::Windows::UI::Composition::ICompositionSurface>(drawingSurface).Get());
                ComPtr<ABI::Windows::UI::Composition::ICompositionBrush> genericBrush;
                surfaceBrush.As(&genericBrush);
                if (genericBrush) {
                    rootVisual->put_Brush(genericBrush.Get());
                }
            }
        }
        LOG_INFO_FMT("绘表面创建成功: %dx%d", width, height);
        return true;
    }
    else {
        LOG_INFO("跳过绘表面创建（无效大小或绘设备）");
        return false;
    }
}

bool WinRTGraphicsContext::BeginDraw() {
    CONTEXT_DRAW_LOG_TRACE("开始绘制操作");
    if (!d2dContext) {
        LOG_ERROR("D2D上下文未初始化");
        return false;
    }
    // 创建 CommandList
    HRESULT hr = d2dContext->CreateCommandList(&commandList);
    if (FAILED(hr)) {
        LOG_ERROR_FMT("创建命令列表失败: HRESULT 0x%08X", hr);
        return false;
    }

    if (!commandList) {
        LOG_ERROR("命令列表创建失败");
        return false;
    }

    d2dContext->SetTarget(commandList.Get());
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

    if (!commandList) {
        LOG_ERROR("命令列表未初始化");
        return false;
    }
    
    hr = commandList->Close();
    if (FAILED(hr)) {
        LOG_ERROR_FMT("关闭命令列表失败: HRESULT 0x%08X", hr);
        return false;
    }

    ComPtr<ABI::Windows::UI::Composition::ICompositionDrawingSurfaceInterop> surfaceInterop;
    hr = drawingSurface.As(&surfaceInterop);
    if (FAILED(hr)) {
        LOG_ERROR_FMT("获取表面interop失败: HRESULT 0x%08X", hr);
        return false;
    }
    
    if (!surfaceInterop) {
        LOG_INFO("表面interop不可用，跳过绘制");
        return false;
    }

    POINT offset = { 0, 0 };
    ComPtr<IDXGISurface> dxgiSurface;
    hr = surfaceInterop->BeginDraw(nullptr, IID_PPV_ARGS(&dxgiSurface), &offset);
    if (FAILED(hr)) {
        LOG_ERROR_FMT("开始表面绘制失败: HRESULT 0x%08X", hr);
        return false;
    }
    
    if (!dxgiSurface) {
        LOG_INFO("DXGI表面不可用，无法绘制此帧");
        return false;
    }

    // 创建位图
    hr = d2dContext->CreateBitmapFromDxgiSurface(dxgiSurface.Get(), nullptr, &surfaceBitmap);
    if (FAILED(hr) || !surfaceBitmap) {
        LOG_ERROR_FMT("从DXGI表面创建位图失败: HRESULT 0x%08X", hr);
        return false;
    }

    // 设置目标
    d2dContext->SetTarget(surfaceBitmap.Get());

    // 开始绘制
    d2dContext->BeginDraw();

    // 清除背景
    d2dContext->Clear(D2D1::ColorF(D2D1::ColorF::LightGray, 1.0f));

    d2dContext->DrawImage(commandList.Get(), D2D1_INTERPOLATION_MODE_LINEAR);

    hr = d2dContext->EndDraw();
    if (FAILED(hr)) {
        LOG_ERROR_FMT("结束绘制失败: HRESULT 0x%08X", hr);
        return false;
    }

    hr = surfaceInterop->EndDraw();
    if (FAILED(hr)) {
        LOG_ERROR_FMT("结束表面interop绘制失败: HRESULT 0x%08X", hr);
        return false;
    }

    // 更新视觉对象
    // Ensure the root visual uses the updated drawing surface. Create or update a surface brush
    // that is bound to our drawingSurface and set it on the visual.
    if (rootVisual && compositor && drawingSurface) {
        ComPtr<ABI::Windows::UI::Composition::ICompositionSurfaceBrush> brush;
        HRESULT hr = compositor->CreateSurfaceBrush(&brush);
        if (SUCCEEDED(hr) && brush) {
            // Attach the updated drawing surface to the brush so composition shows our rendered content
            ComPtr<ABI::Windows::UI::Composition::ICompositionSurface> surface;
            HRESULT hrSurface = drawingSurface.As(&surface);
            if (SUCCEEDED(hrSurface)) {
                brush->put_Surface(surface.Get());
            }
            ComPtr<ABI::Windows::UI::Composition::ICompositionBrush> brushGeneric;
            hr = brush.As(&brushGeneric);
            if (SUCCEEDED(hr) && brushGeneric) {
                rootVisual->put_Brush(brushGeneric.Get());
            }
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
        
        if (!CreateDrawingSurface()) {
            LOG_ERROR("Failed to create drawing surface during resize");
            return false;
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
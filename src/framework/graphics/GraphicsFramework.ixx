module;


export module Framework.Graphics;
import Framework.Platform;

import std;

import Utils;
import Logger;
import Framework.DrawCommands;
import Framework.PostProcessPass;

export using ListID = std::uint32_t;

// WinRT绘图上下文
export class WinRTGraphicsContext {
public:
    WinRTGraphicsContext();
    ~WinRTGraphicsContext();
    
    bool Initialize(HWND hwnd);
    bool BeginDraw();
    bool EndDraw();
    bool Resize(UINT width, UINT height);
    
    // 绘制方法
    void DrawRectangle(const RectF& rect, const ColorF& color, float strokeWidth = 1.0f);
    void FillRectangle(const RectF& rect, const ColorF& color);
    void DrawCircle(const PointF& center, float radius, const ColorF& color, float strokeWidth = 1.0f);
    void FillCircle(const PointF& center, float radius, const ColorF& color);
    void DrawLine(const PointF& start, const PointF& end, const ColorF& color, float strokeWidth = 1.0f);

    #undef DrawText //DrawText has defined in windows.h
    void DrawText(const std::wstring& text, const PointF& position, const ColorF& color, float fontSize = 16.0f);
    // 文本宽度度量（用与绘制相同的缓存格式，供居中/布局使用）
    float MeasureText(const std::wstring& text, float fontSize = 16.0f) const;

    void DrawBitmap(ID2D1Bitmap* bitmap, const RectF& destRect, float opacity = 1.0f);
    void DrawBitmap(ID2D1Bitmap* bitmap, const RectF& destRect, const RectF& sourceRect, float opacity = 1.0f);
    void DrawList(ListID id);
    void StartTransform(SimpleTransform sf);
    void EndTransform();
    
    // 批量绘制
    void AddCommand(std::unique_ptr<DrawCommand> command);
    bool ExecuteCommands();
    void ClearCommands();

    // 预制方法 : 必须在context准备好后使用，但一定不能在绘图时使用
    bool BeginDrawList();
    int EndDrawList();
    
    // 变换操作
    void PushTransform();
    void PopTransform();
    void Translate(float dx, float dy);
    void Rotate(float angle);
    void Scale(float sx, float sy);
    
    // 获取上下文
    ID2D1DeviceContext* GetD2DContext() { return d2dContext.Get(); }
    // 逻辑尺寸（DIP = 物理像素 / dpiScale）；内部 width/height 为物理像素（交换链）
    UINT GetWidth() const { return static_cast<UINT>(width / dpiScale); }
    UINT GetHeight() const { return static_cast<UINT>(height / dpiScale); }

    // 垂直同步设置
    void SetVSync(bool enabled);
    bool GetVSync() const { return vsyncEnabled; }

    // 后处理效果（默认 None：D2D 直接绘制到后备缓冲，零开销）
    void SetPostProcessEffect(PostProcessEffect effect);
    PostProcessEffect GetPostProcessEffect() const { return m_postProcess.GetEffect(); }

    // DPI 缩放系数（物理像素 / 逻辑像素；由 GraphicsWindow 在窗口创建后设置）
    void UpdateDpiScale(float scale);

private:
    HWND hwnd;
    UINT width;
    UINT height;
    float dpiScale = 1.0f;
    bool vsyncEnabled;

    // 后处理通道（离屏目标 + 全屏三角形着色器；默认关闭）
    PostProcessPass m_postProcess;
    ComPtr<ID3D11RenderTargetView> m_backBufferRTV;
    std::chrono::steady_clock::time_point m_frameStart = std::chrono::steady_clock::now();
    float m_frameTime = 0.0f;

    // WinRT Composition 对象
    ComPtr<ICompositor> compositor;
    ComPtr<ICompositionTarget> target;
    ComPtr<ICompositorInterop> compositorInterop;
    ComPtr<ISpriteVisual> rootVisual;

    // D3D11 设备和交换链
    ComPtr<ID3D11Device> d3d11Device;
    ComPtr<ID3D11DeviceContext> d3d11DeviceContext;
    ComPtr<IDXGISwapChain> dxgiSwapChain;
    ComPtr<IDXGISwapChain1> dxgiSwapChain1;

    // D2D 对象
    ComPtr<ID2D1Factory2> d2dFactory;
    ComPtr<ID2D1Device> d2dDevice;
    ComPtr<ID2D1DeviceContext> d2dContext;
    ComPtr<ID2D1Bitmap1> backBufferBitmap;
    
    // DWrite 对象
    ComPtr<IDWriteFactory> dwriteFactory;
    ComPtr<IDWriteTextFormat> defaultTextFormat;
    
    // 绘制命令列表
    std::vector<std::unique_ptr<DrawCommand>> drawCommands;
    ComPtr<ID2D1CommandList> commandList;

    std::unordered_map<ListID, ComPtr<ID2D1CommandList>> commandListMap;
    
    // 变换栈
    std::vector<Matrix3x2F> transformStack;
    
    bool InitializeCOM();
    bool InitializeComposition(HWND hwnd);
    bool InitializeD3D11();
    bool InitializeD2D();
    bool InitializeDWrite();
    bool CreateSwapChain();
    
    ComPtr<ID2D1SolidColorBrush> CreateBrush(const ColorF& color);
};

// 几何形状基类
export class Geometry {
public:
    virtual ~Geometry() = default;
    virtual void Draw(WinRTGraphicsContext* context, const ColorF& color, float strokeWidth = 1.0f) = 0;
    virtual void Fill(WinRTGraphicsContext* context, const ColorF& color) = 0;
};

// 矩形几何
export class RectangleGeometry : public Geometry {
public:
    RectangleGeometry(const RectF& rect) : rect(rect) {}
    
    void Draw(WinRTGraphicsContext* context, const ColorF& color, float strokeWidth = 1.0f) override {
        if (!context) {
            LogError("空图形上下文");
            return;
        }
        context->DrawRectangle(rect, color, strokeWidth);
    }
    
    void Fill(WinRTGraphicsContext* context, const ColorF& color) override {
        if (!context) {
            LogError("空图形上下文");
            return;
        }
        context->FillRectangle(rect, color);
    }
    
    RectF GetRect() const { return rect; }
    void SetRect(const RectF& newRect) { rect = newRect; }
    
private:
    RectF rect;
};

// 圆形几何
export class CircleGeometry : public Geometry {
public:
    CircleGeometry(const PointF& center, float radius) : center(center), radius(radius) {}
    
    void Draw(WinRTGraphicsContext* context, const ColorF& color, float strokeWidth = 1.0f) override {
        if (!context) {
            LogError("空图形上下文");
            return;
        }
        context->DrawCircle(center, radius, color, strokeWidth);
    }
    
    void Fill(WinRTGraphicsContext* context, const ColorF& color) override {
        if (!context) {
            LogError("空图形上下文");
            return;
        }
        context->FillCircle(center, radius, color);
    }
    
    PointF GetCenter() const { return center; }
    float GetRadius() const { return radius; }
    void SetCenter(const PointF& newCenter) { center = newCenter; }
    void SetRadius(float newRadius) { radius = newRadius; }
    
private:
    PointF center;
    float radius;
};

// 线条几何
export class LineGeometry : public Geometry {
public:
    LineGeometry(const PointF& start, const PointF& end) : start(start), end(end) {}
    
    void Draw(WinRTGraphicsContext* context, const ColorF& color, float strokeWidth = 1.0f) override {
        if (!context) {
            LogError("空图形上下文");
            return;
        }
        context->DrawLine(start, end, color, strokeWidth);
    }
    
    void Fill(WinRTGraphicsContext* context, const ColorF& color) override {
        // 线条不需要填充
    }
    
    PointF GetStart() const { return start; }
    PointF GetEnd() const { return end; }
    void SetStart(const PointF& newStart) { start = newStart; }
    void SetEnd(const PointF& newEnd) { end = newEnd; }
    
private:
    PointF start;
    PointF end;
};

// 窗口基类
export class GraphicsWindow {
public:
    GraphicsWindow();
    virtual ~GraphicsWindow();
    
    bool Create(const wchar_t* title, int width, int height);
    void Show();
    void Hide();
    void Close();
    void Invalidate();
    void SetPosition(int x, int y);
    
    HWND GetHandle() const { return hwnd; }
    HINSTANCE GetInstance() const { return hInstance; }
    
    // 事件处理（子类可以重写）
    virtual void OnCreate() {}
    virtual void OnDestroy() {}
    virtual void OnPaint() {}
    virtual void OnResize(int width, int height) {}
    virtual void OnMouseMove(int x, int y) {}
    virtual void OnMouseDown(int x, int y, int button) {}
    virtual void OnMouseUp(int x, int y, int button) {}
    virtual void OnKeyDown(int keyCode) {}
    virtual void OnKeyUp(int keyCode) {}
    
    // 获取图形上下文
    WinRTGraphicsContext* GetGraphicsContext() { return &graphicsContext; }

    // DPI 缩放系数（GetDpiForWindow(hwnd)/96；窗口创建后有效）
    float GetDpiScale() const { return dpiScale; }

    // 无边框全屏切换（WS_POPUP + 目标监视器矩形；退出恢复窗口模式）
    bool SetFullscreen(bool fullscreen);
    bool IsFullscreen() const { return isFullscreen; }

    // 注册计时器
    void SetTimer(UINT interval, TIMERPROC callback) {
        ::SetTimer(hwnd, 1, interval, callback);
    }

protected:
    HWND hwnd;
    HINSTANCE hInstance;
    WinRTGraphicsContext graphicsContext;
    float dpiScale = 1.0f;
    bool isFullscreen = false;
    RECT windowedRect{};
    
private:
    static LRESULT __stdcall WindowProc(HWND hwnd, UINT msg, WPARAM wParam, LPARAM lParam);
    LRESULT HandleMessage(UINT msg, WPARAM wParam, LPARAM lParam);
    
    bool isInitialized;
};

// 应用框架
export class GraphicsApplication {
public:
    static GraphicsApplication& GetInstance();
    
    bool Initialize(HINSTANCE hInstance);
    int Run();
    void Exit();
    
    void RegisterWindow(GraphicsWindow* window);
    void UnregisterWindow(GraphicsWindow* window);
    
private:
    GraphicsApplication() = default;
    ~GraphicsApplication() = default;
    
    HINSTANCE hInstance;
    std::vector<GraphicsWindow*> windows;
    bool isRunning;
};

namespace __transform_temp
{
    D2D1_MATRIX_3X2_F originalTransform = Matrix3x2F::Identity();
}

class DrawListCommand : public DrawCommand {
public:
    DrawListCommand(ID2D1CommandList* commandList) :pList(commandList) {}
    void Execute(ID2D1DeviceContext* d2dContext) override { 
        d2dContext->DrawImage(pList, D2D1_INTERPOLATION_MODE_LINEAR);
    }
private:
    ID2D1CommandList *pList;
};

class StartTransformCommand : public DrawCommand {
public:
    StartTransformCommand(SimpleTransform sf) :transform(sf) {}
    void Execute(ID2D1DeviceContext* d2dContext) override { 
        d2dContext->GetTransform(&__transform_temp::originalTransform);
        d2dContext->SetTransform(transform.ToD2DTransform());
    }
private:
    SimpleTransform transform;
};

class EndTransformCommand : public DrawCommand {
public:
    EndTransformCommand() {}
    void Execute(ID2D1DeviceContext* d2dContext) override {
        d2dContext->SetTransform(__transform_temp::originalTransform);
    }
};

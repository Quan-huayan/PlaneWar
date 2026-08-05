module;


export module Framework.DrawCommands;
import Framework.Platform;

import std;

import Utils;

using namespace Microsoft::WRL;

// 获取缓存的中文文本格式（Microsoft YaHei / zh-cn，按字号缓存，避免每帧创建）
export ComPtr<IDWriteTextFormat> GetTextFormat(float fontSize);

// 设置默认文本字体（全局生效；变更会清空字号缓存，缺省 Microsoft YaHei / zh-cn）
export void SetDefaultTextFont(const std::wstring& familyName, const std::wstring& localeName);

// Draw command module: exported declarations and implementations.
export
class DrawCommand {
public:
    virtual ~DrawCommand() = default;
    virtual void Execute(ID2D1DeviceContext* d2dContext) = 0;
};

export
class DrawRectangleCommand : public DrawCommand {
public:
    DrawRectangleCommand(const RectF& rect, const ColorF& color, float strokeWidth = 1.0f)
        : rect(rect), color(color), strokeWidth(strokeWidth) {}
    
    void Execute(ID2D1DeviceContext* d2dContext) override;

private:
    RectF rect;
    ColorF color;
    float strokeWidth;
};

export
class FillRectangleCommand : public DrawCommand {
public:
    FillRectangleCommand(const RectF& rect, const ColorF& color)
        : rect(rect), color(color) {}
    
    void Execute(ID2D1DeviceContext* d2dContext) override;

private:
    RectF rect;
    ColorF color;
};

export
class DrawCircleCommand : public DrawCommand {
public:
    DrawCircleCommand(const PointF& center, float radius, const ColorF& color, float strokeWidth = 1.0f)
        : center(center), radius(radius), color(color), strokeWidth(strokeWidth) {}
    
    void Execute(ID2D1DeviceContext* d2dContext) override;

private:
    PointF center;
    float radius;
    ColorF color;
    float strokeWidth;
};

export
class FillCircleCommand : public DrawCommand {
public:
    FillCircleCommand(const PointF& center, float radius, const ColorF& color)
        : center(center), radius(radius), color(color) {}

    void Execute(ID2D1DeviceContext* d2dContext) override;

private:
    PointF center;
    float radius;
    ColorF color;
};

export
class DrawLineCommand : public DrawCommand {
public:
    DrawLineCommand(const PointF& start, const PointF& end, const ColorF& color, float strokeWidth = 1.0f)
        : start(start), end(end), color(color), strokeWidth(strokeWidth) {}

    void Execute(ID2D1DeviceContext* d2dContext) override;

private:
    PointF start;
    PointF end;
    ColorF color;
    float strokeWidth;
};

export
class DrawTextCommand : public DrawCommand {
public:
    DrawTextCommand(const std::wstring& text, const PointF& position, const ColorF& color, float fontSize = 16.0f)
        : text(text), position(position), color(color), fontSize(fontSize) {}
    
    void Execute(ID2D1DeviceContext* d2dContext) override;

private:
    std::wstring text;
    PointF position;
    ColorF color;
    float fontSize;
};

export
class DrawBitmapCommand : public DrawCommand {
public:
    DrawBitmapCommand(ID2D1Bitmap* bitmap, const RectF& destRect, float opacity = 1.0f)
        : bitmap(bitmap), destRect(std::unique_ptr<RectF>(new RectF(destRect))), sourceRect(nullptr), opacity(opacity) {}
    DrawBitmapCommand(ID2D1Bitmap* bitmap, const RectF& destRect, const RectF& sourceRect, float opacity = 1.0f)
        : bitmap(bitmap), destRect(std::unique_ptr<RectF>(new RectF(destRect))), sourceRect(std::unique_ptr<RectF>(new RectF(sourceRect))), opacity(opacity) {}
    
    void Execute(ID2D1DeviceContext* d2dContext) override;

private:
    ComPtr<ID2D1Bitmap> bitmap;
    std::unique_ptr<RectF> destRect;
    std::unique_ptr<RectF> sourceRect;
    float opacity;
};

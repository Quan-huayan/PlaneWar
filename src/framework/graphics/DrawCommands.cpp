// DrawCommands.cpp
module;

//#define STARSURVIVOR_DRAWCOMMANDS_LOG

#ifdef STARSURVIVOR_DRAWCOMMANDS_LOG
#define DRAWCOMMAND_LogTrace(msg) LogTrace(msg)
#else
#define DRAWCOMMAND_LogTrace(msg)
#endif

module Framework.DrawCommands;

import Framework.Platform;

import std;

import Utils;

using namespace Microsoft::WRL;

// ===== 文本格式缓存（模块级静态，避免每帧创建 DWrite 工厂与格式） =====
namespace {
    ComPtr<IDWriteFactory> s_dwriteFactory;
    std::unordered_map<float, ComPtr<IDWriteTextFormat>> s_textFormatCache;
    std::wstring s_fontFamily = L"Microsoft YaHei";  // 中文友好字体（原 Segoe UI 中文错位）
    std::wstring s_fontLocale = L"zh-cn";            // 中文本地化（原 en-us）

    IDWriteFactory* EnsureDWriteFactory() {
        if (!s_dwriteFactory) {
            DWriteCreateFactory(DWRITE_FACTORY_TYPE_SHARED,
                                __uuidof(IDWriteFactory),
                                reinterpret_cast<IUnknown**>(s_dwriteFactory.GetAddressOf()));
        }
        return s_dwriteFactory.Get();
    }
}

ComPtr<IDWriteTextFormat> GetTextFormat(float fontSize) {
    auto it = s_textFormatCache.find(fontSize);
    if (it != s_textFormatCache.end() && it->second) return it->second;

    ComPtr<IDWriteTextFormat> textFormat;
    auto createWith = [&](const wchar_t* family, const wchar_t* locale) {
        if (auto* factory = EnsureDWriteFactory()) {
            HRESULT hr = factory->CreateTextFormat(
                family, nullptr,
                DWRITE_FONT_WEIGHT_NORMAL, DWRITE_FONT_STYLE_NORMAL, DWRITE_FONT_STRETCH_NORMAL,
                fontSize, locale, &textFormat);
            if (Failed(hr)) textFormat = nullptr;
        }
    };

    // 优先配置字体；失败回退默认字体（环境异常时兜底，如 DWrite marshaling 失败）
    createWith(s_fontFamily.c_str(), s_fontLocale.c_str());
    if (!textFormat) createWith(L"Segoe UI", L"en-us");

    // 仍失败：复用缓存中任意可用格式（跨字号近似，保证绘制不崩）；失败不缓存空
    if (!textFormat) {
        for (auto& [cachedSize, cached] : s_textFormatCache) {
            if (cached) { textFormat = cached; break; }
        }
    }

    if (textFormat) s_textFormatCache[fontSize] = textFormat;
    return textFormat;
}

void SetDefaultTextFont(const std::wstring& familyName, const std::wstring& localeName) {
    if (s_fontFamily != familyName || s_fontLocale != localeName) {
        s_fontFamily = familyName;
        s_fontLocale = localeName;
        s_textFormatCache.clear();  // 旧字体格式全部失效
    }
}

import Framework.Platform;

using namespace Microsoft::WRL;

import Logger;

void DrawRectangleCommand::Execute(ID2D1DeviceContext* d2dContext) {
    ComPtr<ID2D1SolidColorBrush> brush;
    d2dContext->CreateSolidColorBrush(
        D2DColorF(color.r, color.g, color.b, color.a),
        &brush);

    d2dContext->DrawRectangle(
        D2DRectF(rect.left, rect.top, rect.right, rect.bottom),
        brush.Get(),
        strokeWidth);

    DRAWCOMMAND_LogTrace("Draw a rectangle Left: " + std::to_string(rect.left) +
        " Top: " +  std::to_string(rect.top) +
        " Right: " + std::to_string(rect.right) +
        " Bottom: " + std::to_string(rect.bottom));
}

void FillRectangleCommand::Execute(ID2D1DeviceContext* d2dContext) {
    ComPtr<ID2D1SolidColorBrush> brush;
    d2dContext->CreateSolidColorBrush(
        D2DColorF(color.r, color.g, color.b, color.a),
        &brush);

    d2dContext->FillRectangle(
        D2DRectF(rect.left, rect.top, rect.right, rect.bottom),
        brush.Get());

    DRAWCOMMAND_LogTrace("Fill a rectangle Left: " + std::to_string(rect.left) +
        " Top: " +  std::to_string(rect.top) +
        " Right: " + std::to_string(rect.right) +
        " Bottom: " + std::to_string(rect.bottom));
}

void DrawCircleCommand::Execute(ID2D1DeviceContext* d2dContext) {
    ComPtr<ID2D1SolidColorBrush> brush;
    d2dContext->CreateSolidColorBrush(
        D2DColorF(color.r, color.g, color.b, color.a),
        &brush);

    d2dContext->DrawEllipse(
        Ellipse(Point2F(center.x, center.y), radius, radius),
        brush.Get(),
        strokeWidth);

    DRAWCOMMAND_LogTrace("Draw a circle CenterX: " + std::to_string(center.x) +
        " CenterY: " +  std::to_string(center.y) +
        " Radius: " + std::to_string(radius));
}

void DrawTextCommand::Execute(ID2D1DeviceContext* d2dContext) {
    ComPtr<ID2D1SolidColorBrush> brush;
    d2dContext->CreateSolidColorBrush(
        D2DColorF(color.r, color.g, color.b, color.a),
        &brush);

    ComPtr<IDWriteTextFormat> textFormat = GetTextFormat(fontSize);
    if (!textFormat) return; // 字体格式创建失败时跳过绘制（避免 D2D 对 NULL textFormat 断言崩溃）

    d2dContext->DrawText(
        text.c_str(),
        static_cast<UINT32>(text.length()),
        textFormat.Get(),
        D2DRectF(position.x, position.y, position.x + 1000, position.y + 100),
        brush.Get());

    DRAWCOMMAND_LogTrace(std::string("Draw text:") +
        " PositionX: " + std::to_string(position.x) +
        " PositionY: " +  std::to_string(position.y));
}

void FillCircleCommand::Execute(ID2D1DeviceContext* d2dContext) {
    ComPtr<ID2D1SolidColorBrush> brush;
    d2dContext->CreateSolidColorBrush(
        D2DColorF(color.r, color.g, color.b, color.a),
        &brush);

    d2dContext->FillEllipse(
        Ellipse(Point2F(center.x, center.y), radius, radius),
        brush.Get());

    DRAWCOMMAND_LogTrace("Fill a circle CenterX: " + std::to_string(center.x) +
        " CenterY: " +  std::to_string(center.y) +
        " Radius: " + std::to_string(radius));
}

void DrawLineCommand::Execute(ID2D1DeviceContext* d2dContext) {
    ComPtr<ID2D1SolidColorBrush> brush;
    d2dContext->CreateSolidColorBrush(
        D2DColorF(color.r, color.g, color.b, color.a),
        &brush);

    d2dContext->DrawLine(
        Point2F(start.x, start.y),
        Point2F(end.x, end.y),
        brush.Get(),
        strokeWidth);

    DRAWCOMMAND_LogTrace("Draw a line StartX: " + std::to_string(start.x) +
        " StartY: " + std::to_string(start.y) +
        " EndX: " + std::to_string(end.x) +
        " EndY: " + std::to_string(end.y));
}

void DrawBitmapCommand::Execute(ID2D1DeviceContext* d2dContext) {
    if (!d2dContext || !bitmap || !destRect) return;

    D2D1_RECT_F destD2DRect = D2DRectF(destRect->left, destRect->top, destRect->right, destRect->bottom);

    if (sourceRect == nullptr) {
        d2dContext->DrawBitmap(
            bitmap.Get(),
            destD2DRect,
            opacity,
            D2D1_BITMAP_INTERPOLATION_MODE_LINEAR);
        return;
    }
    
    D2D1_RECT_F sourceD2DRect = D2DRectF(sourceRect->left, sourceRect->top, sourceRect->right, sourceRect->bottom);

    d2dContext->DrawBitmap(
        bitmap.Get(),
        destD2DRect,
        opacity,
        D2D1_BITMAP_INTERPOLATION_MODE_LINEAR,
        sourceD2DRect);

    DRAWCOMMAND_LogTrace("Draw a bitmap DestLeft: " + std::to_string(destRect->left) +
        " DestTop: " + std::to_string(destRect->top) +
        " DestRight: " + std::to_string(destRect->right) +
        " DestBottom: " + std::to_string(destRect->bottom));
}

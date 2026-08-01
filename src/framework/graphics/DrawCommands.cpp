// DrawCommands.cpp
module;
#include "depend.h"
#include "macros.h"

//#define STARSURVIVOR_DRAWCOMMANDS_LOG

#ifdef STARSURVIVOR_DRAWCOMMANDS_LOG
#define DRAWCOMMAND_LOG_TRACE(msg) LOG_TRACE(msg)
#else
#define DRAWCOMMAND_LOG_TRACE(msg)
#endif

module Framework.DrawCommands;

using namespace Microsoft::WRL;

import Logger;

void DrawRectangleCommand::Execute(ID2D1DeviceContext* d2dContext) {
    ComPtr<ID2D1SolidColorBrush> brush;
    d2dContext->CreateSolidColorBrush(
        D2D1::ColorF(color.r, color.g, color.b, color.a),
        &brush);

    d2dContext->DrawRectangle(
        D2D1::RectF(rect.left, rect.top, rect.right, rect.bottom),
        brush.Get(),
        strokeWidth);

    DRAWCOMMAND_LOG_TRACE("Draw a rectangle Left: " + std::to_string(rect.left) +
        " Top: " +  std::to_string(rect.top) +
        " Right: " + std::to_string(rect.right) +
        " Bottom: " + std::to_string(rect.bottom));
}

void FillRectangleCommand::Execute(ID2D1DeviceContext* d2dContext) {
    ComPtr<ID2D1SolidColorBrush> brush;
    d2dContext->CreateSolidColorBrush(
        D2D1::ColorF(color.r, color.g, color.b, color.a),
        &brush);

    d2dContext->FillRectangle(
        D2D1::RectF(rect.left, rect.top, rect.right, rect.bottom),
        brush.Get());

    DRAWCOMMAND_LOG_TRACE("Fill a rectangle Left: " + std::to_string(rect.left) +
        " Top: " +  std::to_string(rect.top) +
        " Right: " + std::to_string(rect.right) +
        " Bottom: " + std::to_string(rect.bottom));
}

void DrawCircleCommand::Execute(ID2D1DeviceContext* d2dContext) {
    ComPtr<ID2D1SolidColorBrush> brush;
    d2dContext->CreateSolidColorBrush(
        D2D1::ColorF(color.r, color.g, color.b, color.a),
        &brush);

    d2dContext->DrawEllipse(
        D2D1::Ellipse(D2D1::Point2F(center.x, center.y), radius, radius),
        brush.Get(),
        strokeWidth);

    DRAWCOMMAND_LOG_TRACE("Draw a circle CenterX: " + std::to_string(center.x) +
        " CenterY: " +  std::to_string(center.y) +
        " Radius: " + std::to_string(radius));
}

void DrawTextCommand::Execute(ID2D1DeviceContext* d2dContext) {
    ComPtr<ID2D1SolidColorBrush> brush;
    d2dContext->CreateSolidColorBrush(
        D2D1::ColorF(color.r, color.g, color.b, color.a),
        &brush);

    ComPtr<IDWriteFactory> dwriteFactory;
    DWriteCreateFactory(DWRITE_FACTORY_TYPE_SHARED,
                       __uuidof(IDWriteFactory),
                       reinterpret_cast<IUnknown**>(dwriteFactory.GetAddressOf()));

    ComPtr<IDWriteTextFormat> textFormat;
    dwriteFactory->CreateTextFormat(
        L"Segoe UI",
        nullptr,
        DWRITE_FONT_WEIGHT_NORMAL,
        DWRITE_FONT_STYLE_NORMAL,
        DWRITE_FONT_STRETCH_NORMAL,
        fontSize,
        L"en-us",
        &textFormat);

    d2dContext->DrawText(
        text.c_str(),
        static_cast<UINT32>(text.length()),
        textFormat.Get(),
        D2D1::RectF(position.x, position.y, position.x + 1000, position.y + 100),
        brush.Get());

    DRAWCOMMAND_LOG_TRACE(std::string("Draw text:") +
        " PositionX: " + std::to_string(position.x) +
        " PositionY: " +  std::to_string(position.y));
}

void FillCircleCommand::Execute(ID2D1DeviceContext* d2dContext) {
    ComPtr<ID2D1SolidColorBrush> brush;
    d2dContext->CreateSolidColorBrush(
        D2D1::ColorF(color.r, color.g, color.b, color.a),
        &brush);

    d2dContext->FillEllipse(
        D2D1::Ellipse(D2D1::Point2F(center.x, center.y), radius, radius),
        brush.Get());

    DRAWCOMMAND_LOG_TRACE("Fill a circle CenterX: " + std::to_string(center.x) +
        " CenterY: " +  std::to_string(center.y) +
        " Radius: " + std::to_string(radius));
}

void DrawLineCommand::Execute(ID2D1DeviceContext* d2dContext) {
    ComPtr<ID2D1SolidColorBrush> brush;
    d2dContext->CreateSolidColorBrush(
        D2D1::ColorF(color.r, color.g, color.b, color.a),
        &brush);

    d2dContext->DrawLine(
        D2D1::Point2F(start.x, start.y),
        D2D1::Point2F(end.x, end.y),
        brush.Get(),
        strokeWidth);

    DRAWCOMMAND_LOG_TRACE("Draw a line StartX: " + std::to_string(start.x) +
        " StartY: " + std::to_string(start.y) +
        " EndX: " + std::to_string(end.x) +
        " EndY: " + std::to_string(end.y));
}

void DrawBitmapCommand::Execute(ID2D1DeviceContext* d2dContext) {
    if (!d2dContext || !bitmap || !destRect) return;

    D2D1_RECT_F destD2DRect = D2D1::RectF(destRect->left, destRect->top, destRect->right, destRect->bottom);

    if (sourceRect == nullptr) {
        d2dContext->DrawBitmap(
            bitmap.Get(),
            destD2DRect,
            opacity,
            D2D1_BITMAP_INTERPOLATION_MODE_LINEAR);
        return;
    }
    
    D2D1_RECT_F sourceD2DRect = D2D1::RectF(sourceRect->left, sourceRect->top, sourceRect->right, sourceRect->bottom);

    d2dContext->DrawBitmap(
        bitmap.Get(),
        destD2DRect,
        opacity,
        D2D1_BITMAP_INTERPOLATION_MODE_LINEAR,
        sourceD2DRect);

    DRAWCOMMAND_LOG_TRACE("Draw a bitmap DestLeft: " + std::to_string(destRect->left) +
        " DestTop: " + std::to_string(destRect->top) +
        " DestRight: " + std::to_string(destRect->right) +
        " DestBottom: " + std::to_string(destRect->bottom));
}

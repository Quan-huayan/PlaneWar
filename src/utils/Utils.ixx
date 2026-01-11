// utils/Utils.ixx

module;

#include "pch.h"

export module Utils;

import <string>;
import <sstream>;
import <cmath>;
import <memory>;
import <typeindex>;

// Basic types
using int8 = int8_t;
using int16 = int16_t;
using int32 = int32_t;
using int64 = int64_t;
using uint8 = uint8_t;
using uint16 = uint16_t;
using uint32 = uint32_t;
using uint64 = uint64_t;
using float32 = float;
using float64 = double;

// Smart pointers
template<typename T>
using Ref = std::shared_ptr<T>;

template<typename T>
using WeakRef = std::weak_ptr<T>;

template<typename T, typename... Args>
Ref<T> CreateRef(Args&&... args) {
    return std::make_shared<T>(std::forward<Args>(args)...);
}

// Math types
export struct Vector2 {
    float x, y;
    
    Vector2() : x(0), y(0) {}
    Vector2(float x, float y) : x(x), y(y) {}
    
    Vector2 operator+(const Vector2& other) const {
        return Vector2(x + other.x, y + other.y);
    }
    
    Vector2 operator-(const Vector2& other) const {
        return Vector2(x - other.x, y - other.y);
    }
    
    Vector2 operator*(float scalar) const {
        return Vector2(x * scalar, y * scalar);
    }
    
    float Length() const {
        return std::sqrt(x * x + y * y);
    }
    
    Vector2 Normalize() const {
        float len = Length();
        if (len > 0) {
            return Vector2(x / len, y / len);
        }
        return *this;
    }
};

export struct ColorF {
    float r = 1.0f;
    float g = 1.0f;
    float b = 1.0f;
    float a = 1.0f;
    
    ColorF() = default;
    ColorF(float red, float green, float blue, float alpha = 1.0f)
        : r(red), g(green), b(blue), a(alpha) {}
    
    D2D1::ColorF ToD2DColor() const {
        return D2D1::ColorF(r, g, b, a);
    }
    
    static ColorF FromRGB(uint8_t red, uint8_t green, uint8_t blue, float alpha = 1.0f) {
        return ColorF(red / 255.0f, green / 255.0f, blue / 255.0f, alpha);
    }
    
    static ColorF FromHex(const std::string& hex) {
        if (hex.empty() || hex[0] != '#') return ColorF();
        
        unsigned int hexValue = std::stoul(hex.substr(1), nullptr, 16);
        
        if (hex.length() == 7) { // #RRGGBB
            return ColorF(
                ((hexValue >> 16) & 0xFF) / 255.0f,
                ((hexValue >> 8) & 0xFF) / 255.0f,
                (hexValue & 0xFF) / 255.0f
            );
        } else if (hex.length() == 9) { // #RRGGBBAA
            return ColorF(
                ((hexValue >> 24) & 0xFF) / 255.0f,
                ((hexValue >> 16) & 0xFF) / 255.0f,
                ((hexValue >> 8) & 0xFF) / 255.0f,
                (hexValue & 0xFF) / 255.0f
            );
        }
        
        return ColorF();
    }
    
    std::string ToHex(bool includeAlpha = false) const {
        char buffer[10];
        if (includeAlpha) {
            snprintf(buffer, sizeof(buffer), "#%02X%02X%02X%02X",
                static_cast<int>(r * 255),
                static_cast<int>(g * 255),
                static_cast<int>(b * 255),
                static_cast<int>(a * 255)
            );
        } else {
            snprintf(buffer, sizeof(buffer), "#%02X%02X%02X",
                static_cast<int>(r * 255),
                static_cast<int>(g * 255),
                static_cast<int>(b * 255)
            );
        }
        return std::string(buffer);
    }

    ColorF Opacity(float opacity) const {
        return ColorF(r, g, b, a * opacity);
    }
};

// 点结构
export struct PointF {
    float x, y;
    
    PointF(float x = 0, float y = 0) : x(x), y(y) {}
    
    // 加法运算符重载
    PointF operator+(const PointF& other) const {
        return PointF(x + other.x, y + other.y);
    }
    
    // 复合赋值运算符重载
    PointF& operator+=(const PointF& other) {
        x += other.x;
        y += other.y;
        return *this;
    }
    
    // 减法运算符重载
    PointF operator-(const PointF& other) const {
        return PointF(x - other.x, y - other.y);
    }
    
    // 复合减法赋值运算符重载
    PointF& operator-=(const PointF& other) {
        x -= other.x;
        y -= other.y;
        return *this;
    }
    
    // 点积方法
    float Dot(const PointF& other) const {
        return x * other.x + y * other.y;
    }
};

// 矩形结构
export struct RectF {
    float left, top, right, bottom;
    
    RectF(float l = 0, float t = 0, float r = 0, float b = 0)
        : left(l), top(t), right(r), bottom(b) {}
    
    float Width() const { return right - left; }
    float Height() const { return bottom - top; }
    bool Contains(float x, float y) const {return x > left && x < right && y > top && y < bottom;}
    operator D2D1_RECT_F() const { return D2D1::RectF(left,top,right,bottom);}
};

// 大小结构
export struct SizeF{
    float width, height;
    
    SizeF(float w = 0, float h = 0)
        : width(w), height(h) {}
};

// 变换结构
export struct SimpleTransform {
    PointF position;
    float scaleX, scaleY, rotation;
    SimpleTransform(float sx,float sy,float r,PointF pos) :scaleX(sx),scaleY(sy),rotation(r),position(pos) {}
    D2D1_MATRIX_3X2_F ToD2DTransform()
    {
        return D2D1::Matrix3x2F::Scale(scaleX,scaleY) * D2D1::Matrix3x2F::Rotation(rotation) * D2D1::Matrix3x2F::Translation(position.x,position.y);
    }
};
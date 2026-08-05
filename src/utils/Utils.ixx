// utils/Utils.ixx

module;


export module Utils;
import Framework.Platform;

import std;

// Basic types
using int8 = std::int8_t;
using int16 = std::int16_t;
using int32 = std::int32_t;
using int64 = std::int64_t;
using uint8 = std::uint8_t;
using uint16 = std::uint16_t;
using uint32 = std::uint32_t;
using uint64 = std::uint64_t;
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

// 编译期字符串 hash（FNV-1a）：资产 ID / 字符串键的数值化
export constexpr uint64_t HashFnv1a(const char* str, uint64_t seed = 14695981039346656037ULL) {
    uint64_t hash = seed;
    while (*str) {
        hash ^= static_cast<unsigned char>(*str++);
        hash *= 1099511628211ULL;
    }
    return hash;
}

// 资产 ID（hash 化字符串，编译期常量；路径经清单文件运行时解析）
export using AssetId = std::uint64_t;

// 非拥有观察指针（仿 std::observer_ptr P0310；标准库尚未提供，项目自实现最小版）
// 语义：只观察、不拥有、可为空；替代裸 T* 的观察成员/返回
export template<typename T>
class observer_ptr {
public:
    using element_type = T;
    using pointer = T*;

    constexpr observer_ptr() noexcept = default;
    constexpr observer_ptr(std::nullptr_t) noexcept {}
    constexpr explicit observer_ptr(pointer p) noexcept : ptr_(p) {}
    template<typename U>
    constexpr observer_ptr(observer_ptr<U> other) noexcept : ptr_(other.get()) {}
    template<typename U>
    constexpr observer_ptr(const std::shared_ptr<U>& p) noexcept : ptr_(p.get()) {}
    template<typename U>
    constexpr observer_ptr(const std::unique_ptr<U>& p) noexcept : ptr_(p.get()) {}

    constexpr pointer get() const noexcept { return ptr_; }
    constexpr element_type& operator*() const { return *ptr_; }
    constexpr pointer operator->() const noexcept { return ptr_; }
    constexpr explicit operator bool() const noexcept { return ptr_ != nullptr; }
    constexpr void reset(pointer p = nullptr) noexcept { ptr_ = p; }
    constexpr void swap(observer_ptr& other) noexcept { std::swap(ptr_, other.ptr_); }

    // 从 shared_ptr/unique_ptr 隐式获得观察
    template<typename U>
    constexpr observer_ptr& operator=(const std::shared_ptr<U>& p) noexcept { ptr_ = p.get(); return *this; }

private:
    pointer ptr_ = nullptr;
};

export template<typename T, typename U>
constexpr bool operator==(observer_ptr<T> a, observer_ptr<U> b) noexcept { return a.get() == b.get(); }
export template<typename T>
constexpr bool operator==(observer_ptr<T> a, std::nullptr_t) noexcept { return a.get() == nullptr; }
export template<typename T>
constexpr bool operator!=(observer_ptr<T> a, std::nullptr_t) noexcept { return a.get() != nullptr; }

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
    
    auto ToD2DColor() const {
        return D2DColorF(r, g, b, a);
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
            std::snprintf(buffer, sizeof(buffer), "#%02X%02X%02X%02X",
                static_cast<int>(r * 255),
                static_cast<int>(g * 255),
                static_cast<int>(b * 255),
                static_cast<int>(a * 255)
            );
        } else {
            std::snprintf(buffer, sizeof(buffer), "#%02X%02X%02X",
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
    operator D2D1_RECT_F() const { return D2DRectF(left,top,right,bottom);}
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
        return Matrix3x2F::Scale(scaleX,scaleY) * Matrix3x2F::Rotation(rotation) * Matrix3x2F::Translation(position.x,position.y);
    }
};
module;
#include "pch.h"

#pragma comment(lib, "windowscodecs.lib")

export module Framework.As;

using namespace Microsoft::WRL;

// As函数模板，用于类型转换
export template<typename T, typename U>
ComPtr<T> As(U* ptr) {
    ComPtr<T> result;
    if (ptr) {
        result.Attach(static_cast<T*>(ptr));
    }
    return result;
}

export template<typename T, typename U>
ComPtr<T> As(const ComPtr<U>& ptr) {
    ComPtr<T> result;
    if (ptr) {
        ptr.As(&result);
    }
    return result;
}
module;

#include "depend.h"
#include "macros.h"

#pragma comment(lib, "windowscodecs.lib")

export module Framework.Tools.As;

using namespace Microsoft::WRL;

/// <summary>
/// As 函数模板，用于 COM 指针之间的类型转换
/// </summary>
/// <typeparam name="T">目标类型</typeparam>
/// <typeparam name="U">源类型</typeparam>
/// <param name="ptr">原始指针</param>
/// <returns>转换后的 ComPtr<T></returns>
export template<typename T, typename U>
ComPtr<T> As(U* ptr) {
    ComPtr<T> result;
    if (ptr) {
        result.Attach(static_cast<T*>(ptr));
    }
    return result;
}

/// <summary>
/// As 函数模板，用于从 ComPtr<U> 转换到 ComPtr<T>
/// </summary>
/// <typeparam name="T">目标类型</typeparam>
/// <typeparam name="U">源类型</typeparam>
/// <param name="ptr">源 ComPtr</param>
/// <returns>转换后的 ComPtr<T></returns>
export template<typename T, typename U>
ComPtr<T> As(const ComPtr<U>& ptr) {
    ComPtr<T> result;
    if (ptr) {
        ptr.As(&result);
    }
    return result;
}
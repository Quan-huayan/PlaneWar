#pragma once

// 防止Windows头文件定义max和min宏
#ifndef NOMINMAX
#define NOMINMAX
#endif

//Windows
#include <wrl.h>
#include <windows.h>
#include <windowsx.h>
#include <windows.ui.composition.h>
#include <windows.ui.composition.interop.h>
#include <windows.ui.composition.desktop.h>
#include <DispatcherQueue.h>
#include <wincodec.h>
#include <activation.h>
#include <DispatcherQueue.h>
#include <winrt/Windows.Foundation.h>

// Audio
#include <mmdeviceapi.h>
#include <audioclient.h>
#include <avrt.h>
#include <mfidl.h>
#include <mfapi.h>
#include <mfreadwrite.h>

#pragma comment(lib, "avrt.lib")
#pragma comment(lib, "mfplat.lib")
#pragma comment(lib, "mfreadwrite.lib")
#pragma comment(lib, "mfuuid.lib")
#pragma comment(lib, "winmm.lib")

//DirectX
#include <d3d11.h>
#include <d3d11_4.h>
#include <d2d1_1.h>
#include <d2d1_2.h>
#include <d2d1_3.h>
#include <dxgi1_2.h>
#include <dwrite.h>

#pragma comment(lib, "d2d1.lib")
#pragma comment(lib, "dwrite.lib")
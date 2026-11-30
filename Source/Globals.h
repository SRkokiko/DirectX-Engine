#pragma once

#define NOMINMAX
#define INITGUID

#ifdef _DEBUG
#define USE_PIX 1
#else
#define USE_PIX 0
#endif 

#define _CRT_SECURE_NO_WARNINGS

#include <windows.h>
#include <memory>
#include <wrl.h>
#include <d3d12.h>
#include "d3dx12.h"

#include "SimpleMath.h"

#if USE_PIX
#include "WinPixEventRuntime/pix3.h"
#endif 

#include <assert.h>

using namespace DirectX;
using namespace DirectX::SimpleMath;
using Microsoft::WRL::ComPtr;

// Goes to the debugger output and to LogBuffer (shown by ViewLog)
enum class LogLevel
{
    Info,
    Warning,
    Error
};
void logLevel(LogLevel level, const char file[], int line, _Printf_format_string_ const char* format, ...);
#define LOG(format, ...) logLevel(LogLevel::Info, __FILE__, __LINE__, format, __VA_ARGS__)
#define LOG_WARN(format, ...) logLevel(LogLevel::Warning, __FILE__, __LINE__, format, __VA_ARGS__)
#define LOG_ERROR(format, ...) logLevel(LogLevel::Error, __FILE__, __LINE__, format, __VA_ARGS__)

#define FRAMES_IN_FLIGHT 2

#include "debug_draw.hpp"
inline const ddVec3& ddConvert(const Vector3& v) { return reinterpret_cast<const ddVec3&>(v); }
inline const ddMat4x4& ddConvert(const Matrix& m) { return reinterpret_cast<const ddMat4x4&>(m); }

inline size_t alignUp(size_t value, size_t alignment)
{
    return (value + alignment - 1) & ~(alignment - 1);
}

#if USE_PIX
#define BEGIN_EVENT(commandList, text)  PIXBeginEvent(commandList, PIX_COLOR_DEFAULT, text)
#define END_EVENT(commandList) PIXEndEvent(commandList)
#define SET_MARKER(commandList, text) PIXSetMarker(commandList, PIX_COLOR_DEFAULT, text)
#else
#define BEGIN_EVENT(commandList, text)
#define END_EVENT(commandList)
#define SET_MARKER(commandList, text) 
#endif  

#include <imgui.h>
#include <imgui_internal.h>

// ShaderProgram.cpp
module Framework.ShaderProgram;

import std;

import Logger;

using namespace Microsoft::WRL;

namespace {
    // 编译 HLSL（目标 vs_5_0/ps_5_0；失败时输出编译错误日志）
    ComPtr<ID3DBlob> CompileShader(const char* source, const char* entry, const char* target) {
        ComPtr<ID3DBlob> code;
        ComPtr<ID3DBlob> errors;
        UINT flags = D3DCOMPILE_ENABLE_STRICTNESS;
#ifdef _DEBUG
        flags |= D3DCOMPILE_DEBUG | D3DCOMPILE_SKIP_OPTIMIZATION;
#endif
        HRESULT hr = D3DCompile(source, std::strlen(source), nullptr, nullptr, nullptr,
                                entry, target, flags, 0, &code, &errors);
        if (Failed(hr)) {
            if (errors) {
                LogErrorFormat("着色器编译失败(%s): %s",
                    target, static_cast<const char*>(errors->GetBufferPointer()));
            } else {
                LogErrorFormat("着色器编译失败(%s): HRESULT 0x%08X", target, hr);
            }
            return nullptr;
        }
        return code;
    }
}

bool ShaderProgram::CreateFromSource(ID3D11Device* device,
                                     const char* vsSource, const char* psSource,
                                     const char* vsEntry, const char* psEntry) {
    Reset();
    if (!device || (!vsSource && !psSource)) return false;

    if (vsSource) {
        auto vsBlob = CompileShader(vsSource, vsEntry, "vs_5_0");
        if (!vsBlob) return false;
        HRESULT hr = device->CreateVertexShader(
            vsBlob->GetBufferPointer(), vsBlob->GetBufferSize(), nullptr, &m_vertexShader);
        if (Failed(hr)) {
            LogErrorFormat("创建顶点着色器失败: HRESULT 0x%08X", hr);
            return false;
        }
    }

    if (psSource) {
        auto psBlob = CompileShader(psSource, psEntry, "ps_5_0");
        if (!psBlob) return false;
        HRESULT hr = device->CreatePixelShader(
            psBlob->GetBufferPointer(), psBlob->GetBufferSize(), nullptr, &m_pixelShader);
        if (Failed(hr)) {
            LogErrorFormat("创建像素着色器失败: HRESULT 0x%08X", hr);
            return false;
        }
    }
    return true;
}

void ShaderProgram::Bind(ID3D11DeviceContext* context) const {
    if (!context) return;
    if (m_vertexShader) context->VSSetShader(m_vertexShader.Get(), nullptr, 0);
    if (m_pixelShader) context->PSSetShader(m_pixelShader.Get(), nullptr, 0);
}

void ShaderProgram::Reset() {
    m_vertexShader = nullptr;
    m_pixelShader = nullptr;
}

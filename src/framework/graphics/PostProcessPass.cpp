// PostProcessPass.cpp
module Framework.PostProcessPass;

import std;

import Logger;

using namespace Microsoft::WRL;

// ===== 内嵌 HLSL（vs_5_0/ps_5_0） =====
namespace {
    // 全屏三角形 VS：SV_VertexID → 覆盖全屏的 3 顶点三角形（无 input layout）
    const char kFullscreenVS[] = R"(
struct VSOutput {
    float4 position : SV_POSITION;
    float2 uv : TEXCOORD0;
};
VSOutput VSMain(uint vertexID : SV_VertexID) {
    VSOutput output;
    float2 pos = float2((vertexID << 1) & 2, vertexID & 2);
    output.position = float4(pos * 2.0 - 1.0, 0.0, 1.0);
    output.uv = pos;  // 0..2，插值后可见区域为 0..1（CLAMP 采样）
    return output;
}
)";

    // 直通 PS（默认；画面与无后处理一致）
    const char kPassthroughPS[] = R"(
Texture2D sceneTex : register(t0);
SamplerState sceneSam : register(s0);
float4 PSMain(float4 position : SV_POSITION, float2 uv : TEXCOORD0) : SV_Target {
    return sceneTex.Sample(sceneSam, uv);
}
)";

    // 灰度 PS
    const char kGrayscalePS[] = R"(
Texture2D sceneTex : register(t0);
SamplerState sceneSam : register(s0);
float4 PSMain(float4 position : SV_POSITION, float2 uv : TEXCOORD0) : SV_Target {
    float4 color = sceneTex.Sample(sceneSam, uv);
    float luma = dot(color.rgb, float3(0.299, 0.587, 0.114));
    return float4(luma, luma, luma, color.a);
}
)";

    // 暗角 PS（uEffectParams.x = 强度）
    const char kVignettePS[] = R"(
cbuffer Params : register(b0) {
    float4 uTimeResolution;  // xy = 分辨率（像素），z = 时间
    float4 uEffectParams;    // x = 暗角强度
};
Texture2D sceneTex : register(t0);
SamplerState sceneSam : register(s0);
float4 PSMain(float4 position : SV_POSITION, float2 uv : TEXCOORD0) : SV_Target {
    float2 ndc = uv * 2.0 - 1.0;
    float dist2 = dot(ndc, ndc);
    float factor = saturate(1.0 - uEffectParams.x * dist2);
    float4 color = sceneTex.Sample(sceneSam, uv);
    return float4(color.rgb * factor, color.a);
}
)";
}

bool PostProcessPass::Initialize(ID3D11Device* device, ID3D11DeviceContext* context, ID2D1DeviceContext* d2dContext) {
    m_device = device;
    m_context = context;
    m_d2dContext = d2dContext;
    if (!m_device || !m_context || !m_d2dContext) return false;

    // 编译着色器（vs_5_0/ps_5_0 需 D3D 功能级别 11；失败则 SetEffect 保持 None 优雅降级）
    if (!m_fullscreenVS.CreateFromSource(m_device.Get(), kFullscreenVS, nullptr)) return false;
    m_passthroughPS.CreateFromSource(m_device.Get(), nullptr, kPassthroughPS);
    m_grayscalePS.CreateFromSource(m_device.Get(), nullptr, kGrayscalePS);
    m_vignettePS.CreateFromSource(m_device.Get(), nullptr, kVignettePS);

    // 采样器（CLAMP：全屏三角形 UV 在 0..1 外也有插值样本）
    D3D11_SAMPLER_DESC samplerDesc{};
    samplerDesc.Filter = D3D11_FILTER_MIN_MAG_MIP_LINEAR;
    samplerDesc.AddressU = D3D11_TEXTURE_ADDRESS_CLAMP;
    samplerDesc.AddressV = D3D11_TEXTURE_ADDRESS_CLAMP;
    samplerDesc.AddressW = D3D11_TEXTURE_ADDRESS_CLAMP;
    samplerDesc.MaxLOD = std::numeric_limits<float>::max();
    if (Failed(m_device->CreateSamplerState(&samplerDesc, &m_sampler))) return false;

    // 常量缓冲（uTimeResolution + uEffectParams，供暗角等参数化效果）
    D3D11_BUFFER_DESC cbDesc{};
    cbDesc.ByteWidth = 32;
    cbDesc.Usage = D3D11_USAGE_DEFAULT;
    cbDesc.BindFlags = D3D11_BIND_CONSTANT_BUFFER;
    if (Failed(m_device->CreateBuffer(&cbDesc, nullptr, &m_constantBuffer))) return false;

    return true;
}

bool PostProcessPass::Resize(UINT width, UINT height) {
    // 尺寸始终记录（SetEffect 依赖；窗口缩放时更新）
    m_width = width;
    m_height = height;
    if (m_effect == PostProcessEffect::None) return true;
    return CreateOffscreenTarget(width, height);
}

bool PostProcessPass::SetEffect(PostProcessEffect effect) {
    if (effect == m_effect) return true;

    if (effect != PostProcessEffect::None) {
        // 启用效果：确保目标效果的着色器就绪并创建离屏目标
        ShaderProgram* targetPS = nullptr;
        switch (effect) {
        case PostProcessEffect::Grayscale: targetPS = &m_grayscalePS; break;
        case PostProcessEffect::Vignette: targetPS = &m_vignettePS; break;
        default: break;
        }
        if (!m_fullscreenVS.IsValid() || !targetPS || !targetPS->IsValid()) {
            LogError("后处理效果不可用（着色器编译失败或功能级别 < 11），保持无后处理");
            return false;
        }
        if (m_width == 0 || m_height == 0) {
            LogError("后处理效果不可用（离屏目标尺寸未设置），保持无后处理");
            return false;
        }
        if (!CreateOffscreenTarget(m_width, m_height)) {
            LogError("后处理离屏目标创建失败，保持无后处理");
            return false;
        }
    } else {
        ReleaseOffscreenTarget();
    }

    m_effect = effect;
    LogInfoFormat("后处理效果已切换: %d", static_cast<int>(effect));
    return true;
}

void PostProcessPass::Render(ID3D11RenderTargetView* backBufferRTV, float time) {
    if (!IsEnabled() || !backBufferRTV) return;

    ShaderProgram* ps = GetPixelShader();
    if (!ps || !ps->IsValid() || !m_sampler || !m_constantBuffer) return;

    // 输出到后备缓冲
    ID3D11RenderTargetView* rtvs[] = { backBufferRTV };
    m_context->OMSetRenderTargets(1, rtvs, nullptr);

    D3D11_VIEWPORT vp{0.0f, 0.0f, static_cast<float>(m_width), static_cast<float>(m_height), 0.0f, 1.0f};
    m_context->RSSetViewports(1, &vp);

    // 全屏三角形（SV_VertexID 生成顶点，无 input layout）
    m_context->IASetPrimitiveTopology(D3D11_PRIMITIVE_TOPOLOGY_TRIANGLELIST);
    m_fullscreenVS.Bind(m_context.Get());
    ps->Bind(m_context.Get());

    // 常量：分辨率 + 时间 + 效果参数
    struct Params {
        float uTimeResolution[4];
        float uEffectParams[4];
    };
    Params params{};
    params.uTimeResolution[0] = static_cast<float>(m_width);
    params.uTimeResolution[1] = static_cast<float>(m_height);
    params.uTimeResolution[2] = time;
    params.uTimeResolution[3] = time;
    params.uEffectParams[0] = (m_effect == PostProcessEffect::Vignette) ? 0.5f : 0.0f;
    m_context->UpdateSubresource(m_constantBuffer.Get(), 0, nullptr, &params, 0, 0);
    m_context->VSSetConstantBuffers(0, 1, m_constantBuffer.GetAddressOf());
    m_context->PSSetConstantBuffers(0, 1, m_constantBuffer.GetAddressOf());

    ID3D11ShaderResourceView* srvs[] = { m_srv.Get() };
    m_context->PSSetShaderResources(0, 1, srvs);
    ID3D11SamplerState* samplers[] = { m_sampler.Get() };
    m_context->PSSetSamplers(0, 1, samplers);

    m_context->Draw(3, 0);

    // 解绑 SRV/RTV：下一帧 D2D 将向离屏纹理绘制，不得同时绑定为 SRV（D3D11 绑定约束）
    ID3D11ShaderResourceView* nullSrvs[] = { nullptr };
    m_context->PSSetShaderResources(0, 1, nullSrvs);
    ID3D11RenderTargetView* nullRtvs[] = { nullptr };
    m_context->OMSetRenderTargets(1, nullRtvs, nullptr);
}

bool PostProcessPass::CreateOffscreenTarget(UINT width, UINT height) {
    ReleaseOffscreenTarget();
    m_width = width;
    m_height = height;

    // 离屏 RT：B8G8R8A8 / 无 MSAA / RENDER_TARGET | SHADER_RESOURCE（FLIP 模型约束内）
    D3D11_TEXTURE2D_DESC desc{};
    desc.Width = width;
    desc.Height = height;
    desc.MipLevels = 1;
    desc.ArraySize = 1;
    desc.Format = DXGI_FORMAT_B8G8R8A8_UNORM;
    desc.SampleDesc.Count = 1;
    desc.Usage = D3D11_USAGE_DEFAULT;
    desc.BindFlags = D3D11_BIND_RENDER_TARGET | D3D11_BIND_SHADER_RESOURCE;
    if (Failed(m_device->CreateTexture2D(&desc, nullptr, &m_texture))) return false;

    if (Failed(m_device->CreateRenderTargetView(m_texture.Get(), nullptr, &m_rtv))) return false;
    if (Failed(m_device->CreateShaderResourceView(m_texture.Get(), nullptr, &m_srv))) return false;

    // D2D 目标位图（D2D 全部绘制命令面向此目标）
    ComPtr<IDXGISurface> surface;
    if (Failed(m_texture.As(&surface))) return false;
    D2D1_BITMAP_PROPERTIES1 props = BitmapProperties1(
        static_cast<D2D1_BITMAP_OPTIONS>(D2D1_BITMAP_OPTIONS_TARGET | D2D1_BITMAP_OPTIONS_CANNOT_DRAW),
        PixelFormat(DXGI_FORMAT_B8G8R8A8_UNORM, D2D1_ALPHA_MODE_IGNORE),
        96.0f, 96.0f);
    if (Failed(m_d2dContext->CreateBitmapFromDxgiSurface(surface.Get(), props, &m_d2dBitmap))) return false;

    return true;
}

void PostProcessPass::ReleaseOffscreenTarget() {
    m_d2dBitmap = nullptr;
    m_srv = nullptr;
    m_rtv = nullptr;
    m_texture = nullptr;
}

ShaderProgram* PostProcessPass::GetPixelShader() {
    switch (m_effect) {
    case PostProcessEffect::Grayscale: return &m_grayscalePS;
    case PostProcessEffect::Vignette: return &m_vignettePS;
    default: return nullptr;
    }
}

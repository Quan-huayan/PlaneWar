// PostProcessPass.ixx — 后处理通道（离屏目标 + 全屏三角形着色器）
// D2D 绘制到离屏纹理 → EndDraw 后全屏三角形经 PS 采样合成到交换链后备缓冲
// effect == None 时零开销（D2D 直接绘制到后备缓冲，不创建离屏目标）
export module Framework.PostProcessPass;
import Framework.Platform;

import std;

import Framework.ShaderProgram;

export enum class PostProcessEffect {
    None,       // 默认路径（无后处理）
    Grayscale,  // 灰度
    Vignette    // 暗角
};

export class PostProcessPass {
public:
    bool Initialize(ID3D11Device* device, ID3D11DeviceContext* context, ID2D1DeviceContext* d2dContext);
    // 重建离屏目标（effect == None 时不创建；交换链 Resize 后调用）
    bool Resize(UINT width, UINT height);
    // 切换效果（首次启用时创建离屏目标；切回 None 释放）
    bool SetEffect(PostProcessEffect effect);
    PostProcessEffect GetEffect() const { return m_effect; }
    bool IsEnabled() const { return m_effect != PostProcessEffect::None && m_texture != nullptr; }
    // D2D 绘制目标位图（BeginDraw 用；effect == None 时返回 nullptr）
    ID2D1Bitmap1* GetTargetBitmap() const { return m_d2dBitmap.Get(); }
    // 全屏三角形 pass：采样离屏目标 → 输出到后备缓冲 RTV（调用后已解绑 SRV/RTV）
    void Render(ID3D11RenderTargetView* backBufferRTV, float time);

private:
    bool CreateOffscreenTarget(UINT width, UINT height);
    void ReleaseOffscreenTarget();
    ShaderProgram* GetPixelShader();

    ComPtr<ID3D11Device> m_device;
    ComPtr<ID3D11DeviceContext> m_context;
    ComPtr<ID2D1DeviceContext> m_d2dContext;

    ComPtr<ID3D11Texture2D> m_texture;
    ComPtr<ID3D11RenderTargetView> m_rtv;
    ComPtr<ID3D11ShaderResourceView> m_srv;
    ComPtr<ID2D1Bitmap1> m_d2dBitmap;
    ComPtr<ID3D11SamplerState> m_sampler;
    ComPtr<ID3D11Buffer> m_constantBuffer;
    UINT m_width = 0;
    UINT m_height = 0;

    ShaderProgram m_fullscreenVS;
    ShaderProgram m_passthroughPS;
    ShaderProgram m_grayscalePS;
    ShaderProgram m_vignettePS;
    PostProcessEffect m_effect = PostProcessEffect::None;
};

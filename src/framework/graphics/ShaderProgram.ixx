// ShaderProgram.ixx — 着色器程序（HLSL 源码编译 → VS/PS）
// 无 input layout：顶点由 VS 内 SV_VertexID 生成（全屏三角形等程序化几何）
export module Framework.ShaderProgram;
import Framework.Platform;

import std;

export class ShaderProgram {
public:
    // 编译并创建 VS/PS（vs/ps 源码可传 nullptr 只创建其一；vs_5_0/ps_5_0 需 D3D 功能级别 11）
    bool CreateFromSource(ID3D11Device* device,
                          const char* vsSource, const char* psSource,
                          const char* vsEntry = "VSMain", const char* psEntry = "PSMain");
    bool IsValid() const { return m_vertexShader || m_pixelShader; }
    // 绑定 VS/PS（存在者绑定；拓扑/视口/常量缓冲由调用方负责）
    void Bind(ID3D11DeviceContext* context) const;
    void Reset();

private:
    ComPtr<ID3D11VertexShader> m_vertexShader;
    ComPtr<ID3D11PixelShader> m_pixelShader;
};

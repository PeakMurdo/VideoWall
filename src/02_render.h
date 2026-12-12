//  渲染：D3D11 全屏四边形 + DirectComposition（壁纸层必须走合成，24H2 起普通
//  子窗口不被 DWM 合成）；亮度/对比度/饱和度/伽马在像素着色器里一次算完
#pragma once

class Renderer
{
public:
    ~Renderer() { Shutdown(); }

    bool Init(HWND hwnd, UINT width, UINT height, bool composition)
    {
        hwnd_ = hwnd;
        width_ = width ? width : 1;
        height_ = height ? height : 1;
        composition_ = composition;

        D3D_FEATURE_LEVEL want[] = { D3D_FEATURE_LEVEL_11_0, D3D_FEATURE_LEVEL_10_1, D3D_FEATURE_LEVEL_10_0 };
        IDXGIAdapter1* ad = PickAdapter();
        HRESULT hr = D3D11CreateDevice(ad, ad ? D3D_DRIVER_TYPE_UNKNOWN : D3D_DRIVER_TYPE_HARDWARE, nullptr,
                                       D3D11_CREATE_DEVICE_BGRA_SUPPORT,
                                       want, 3, D3D11_SDK_VERSION,
                                       &device_, nullptr, &ctx_);
        if (ad) ad->Release();
        if (FAILED(hr))
            hr = D3D11CreateDevice(nullptr, D3D_DRIVER_TYPE_WARP, nullptr,
                                   D3D11_CREATE_DEVICE_BGRA_SUPPORT,
                                   want, 3, D3D11_SDK_VERSION,
                                   &device_, nullptr, &ctx_);
        if (FAILED(hr) || !device_ || !ctx_)
        {
            LogLine("d3d11 device fail 0x%08lX", (unsigned long)hr);
            return false;
        }

        IDXGIDevice* dxdev = nullptr;
        if (FAILED(device_->QueryInterface(IID_IDXGIDevice, (void**)&dxdev)) || !dxdev) return false;
        IDXGIAdapter* adapter = nullptr;
        dxdev->GetAdapter(&adapter);
        if (!adapter) { dxdev->Release(); return false; }
        IDXGIFactory2* factory = nullptr;
        hr = adapter->GetParent(IID_IDXGIFactory2, (void**)&factory);
        adapter->Release();
        if (FAILED(hr) || !factory) { dxdev->Release(); return false; }

        DXGI_SWAP_CHAIN_DESC1 sc = {};
        sc.Width = width_;
        sc.Height = height_;
        sc.Format = DXGI_FORMAT_B8G8R8A8_UNORM;
        sc.SampleDesc.Count = 1;
        sc.BufferUsage = DXGI_USAGE_RENDER_TARGET_OUTPUT;
        sc.BufferCount = 2;
        sc.Scaling = DXGI_SCALING_STRETCH;
        sc.AlphaMode = DXGI_ALPHA_MODE_IGNORE;
        sc.SwapEffect = composition ? DXGI_SWAP_EFFECT_FLIP_SEQUENTIAL : DXGI_SWAP_EFFECT_DISCARD;

        if (composition)
            hr = factory->CreateSwapChainForComposition(device_, &sc, nullptr, &swap_);
        else
            hr = factory->CreateSwapChainForHwnd(device_, hwnd, &sc, nullptr, nullptr, &swap_);
        factory->Release();
        if (FAILED(hr) || !swap_)
        {
            LogLine("swapchain fail 0x%08lX", (unsigned long)hr);
            dxdev->Release();
            return false;
        }

        if (composition)
        {
            // 淡入要用 effect group 的不透明度：IDCompositionVisual 本身没有 SetOpacity，
            // 基础 DComp 的做法是建一个 effect group 挂到 visual 上，改它的 opacity。
            HRESULT hrc = DCompositionCreateDevice(dxdev, __uuidof(IDCompositionDevice), (void**)&compDevice_);
            if (FAILED(hrc) || !compDevice_ ||
                FAILED(compDevice_->CreateTargetForHwnd(hwnd, TRUE, &compTarget_)) ||
                FAILED(compDevice_->CreateVisual(&compVisual_)) ||
                FAILED(compDevice_->CreateEffectGroup(&compEffect_)) ||
                FAILED(compEffect_->SetOpacity(1.f)) ||
                FAILED(compVisual_->SetContent(swap_)) ||
                FAILED(compVisual_->SetEffect(compEffect_)) ||
                FAILED(compTarget_->SetRoot(compVisual_)) ||
                FAILED(compDevice_->Commit()))
            {
                dxdev->Release();
                LogLine("directcomposition setup fail");
                return false;
            }
        }
        dxdev->Release();

        if (!MakeTargets()) return false;
        if (!MakePipeline()) return false;
        LogLine("d3d11 ready %ux%u comp=%d", width_, height_, (int)composition_);
        return true;
    }

    void Shutdown()
    {
        if (compVisual_) { compVisual_->Release(); compVisual_ = nullptr; }
        if (compEffect_) { compEffect_->Release(); compEffect_ = nullptr; }
        if (compTarget_) { compTarget_->Release(); compTarget_ = nullptr; }
        if (compDevice_) { compDevice_->Release(); compDevice_ = nullptr; }
        if (srvY_) { srvY_->Release(); srvY_ = nullptr; }
        if (srvUV_) { srvUV_->Release(); srvUV_ = nullptr; }
        if (texY_) { texY_->Release(); texY_ = nullptr; }
        if (texUV_) { texUV_->Release(); texUV_ = nullptr; }
        if (psNV12_) { psNV12_->Release(); psNV12_ = nullptr; }
        texPW_ = texPH_ = 0;
        if (srv_) { srv_->Release(); srv_ = nullptr; }
        if (tex_) { tex_->Release(); tex_ = nullptr; }
        if (rtv_) { rtv_->Release(); rtv_ = nullptr; }
        if (swap_) { swap_->Release(); swap_ = nullptr; }
        if (vs_) { vs_->Release(); vs_ = nullptr; }
        if (ps_) { ps_->Release(); ps_ = nullptr; }
        if (layout_) { layout_->Release(); layout_ = nullptr; }
        if (vbo_) { vbo_->Release(); vbo_ = nullptr; }
        if (cbBuf_) { cbBuf_->Release(); cbBuf_ = nullptr; }
        if (smp_) { smp_->Release(); smp_ = nullptr; }
        if (ctx_) { ctx_->Release(); ctx_ = nullptr; }
        if (device_) { device_->Release(); device_ = nullptr; }
        texW_ = texH_ = 0;
        width_ = height_ = 0;
    }

    bool Resize(UINT width, UINT height)
    {
        if (!swap_ || width == 0 || height == 0) return false;
        if (width == width_ && height == height_) return true;
        if (rtv_) { rtv_->Release(); rtv_ = nullptr; }
        ctx_->OMSetRenderTargets(0, nullptr, nullptr);
        HRESULT hr = swap_->ResizeBuffers(2, width, height, DXGI_FORMAT_B8G8R8A8_UNORM, 0);
        if (FAILED(hr))
        {
            LogLine("resize fail 0x%08lX", (unsigned long)hr);
            return false;
        }
        width_ = width;
        height_ = height;
        return MakeTargets();
    }

    // look: 亮度/对比度/饱和度/伽马，每项 -50..50，0 = 原片
    void SetLook(int bright, int contrast, int sat, int gamma)
    {
        look_[0] = bright; look_[1] = contrast; look_[2] = sat; look_[3] = gamma;
    }

    // 交接淡入用：给合成视觉设不透明度。只有 DirectComposition 路径有视觉对象，
    // 普通 swapchain / GDI 路径没有，直接忽略（那两种环境本来就慢，淡入也没意义）。
    // 逐帧 Commit，改的是当前这帧的合成参数，不是攒到下一帧再一起提交。
    void SetOpacity(float a)
    {
        if (!compEffect_ || !compDevice_) return;
        if (a < 0.f) a = 0.f;
        if (a > 1.f) a = 1.f;
        if (compEffect_->SetOpacity(a) == S_OK) compDevice_->Commit();
    }

    // fill: 0 铺满(裁切)  1 适应(留边)  2 拉伸
    bool Draw(const VideoFrame& f, int fill)
    {
        if (!device_ || !ctx_ || !swap_) return false;
        bool planar = f.nv12 && f.nv;
        if (!planar && f.px.empty()) return false;

        if (planar)
        {
            if (!MakePlanar(f.w, f.h)) return false;
            D3D11_MAPPED_SUBRESOURCE m = {};
            if (SUCCEEDED(ctx_->Map(texY_, 0, D3D11_MAP_WRITE_DISCARD, 0, &m)))
            {
                for (UINT y = 0; y < f.h; ++y)
                    memcpy((BYTE*)m.pData + (size_t)y * m.RowPitch, f.nv + (size_t)y * f.w, f.w);
                ctx_->Unmap(texY_, 0);
            }
            const BYTE* uv = f.nv + (size_t)f.w * f.h;
            if (SUCCEEDED(ctx_->Map(texUV_, 0, D3D11_MAP_WRITE_DISCARD, 0, &m)))
            {
                for (UINT y = 0; y < (f.h + 1) / 2; ++y)
                    memcpy((BYTE*)m.pData + (size_t)y * m.RowPitch, uv + (size_t)y * f.w, f.w);
                ctx_->Unmap(texUV_, 0);
            }
        }
        else
        {
            if (f.w != texW_ || f.h != texH_) { if (!MakeTexture(f.w, f.h)) return false; }

            D3D11_MAPPED_SUBRESOURCE m = {};
            if (SUCCEEDED(ctx_->Map(tex_, 0, D3D11_MAP_WRITE_DISCARD, 0, &m)))
            {
                const size_t srcRow = (size_t)f.w * 4;
                for (UINT y = 0; y < f.h; ++y)
                    memcpy((BYTE*)m.pData + (size_t)y * m.RowPitch, f.px.data() + y * srcRow, srcRow);
                ctx_->Unmap(tex_, 0);
            }
        }

        float clear[4] = { 0.f, 0.f, 0.f, 1.f };
        ctx_->OMSetRenderTargets(1, &rtv_, nullptr);
        D3D11_VIEWPORT vp = { 0.f, 0.f, (float)width_, (float)height_, 0.f, 1.f };
        ctx_->RSSetViewports(1, &vp);
        ctx_->ClearRenderTargetView(rtv_, clear);

        CB cb = { { 1.f, 1.f, 0.f, 0.f }, { 1.f, 1.f, 0.f, 0.f },
                  { look_[0] / 50.f, look_[1] / 50.f, look_[2] / 50.f, look_[3] / 50.f } };
        float sw = (float)width_, sh = (float)height_, tw = (float)f.w, th = (float)f.h;
        if (fill == 1)          // 适应
        {
            float s = (sw / tw < sh / th) ? sw / tw : sh / th;
            cb.rect[0] = (tw * s) / sw;
            cb.rect[1] = (th * s) / sh;
        }
        else if (fill == 0)     // 铺满
        {
            float s = (sw / tw > sh / th) ? sw / tw : sh / th;
            cb.uv[0] = sw / (tw * s);
            cb.uv[1] = sh / (th * s);
            cb.uv[2] = (1.f - cb.uv[0]) * 0.5f;
            cb.uv[3] = (1.f - cb.uv[1]) * 0.5f;
        }

        D3D11_MAPPED_SUBRESOURCE mc = {};
        if (SUCCEEDED(ctx_->Map(cbBuf_, 0, D3D11_MAP_WRITE_DISCARD, 0, &mc)))
        {
            memcpy(mc.pData, &cb, sizeof(cb));
            ctx_->Unmap(cbBuf_, 0);
        }

        ctx_->IASetInputLayout(layout_);
        ctx_->IASetVertexBuffers(0, 1, &vbo_, &stride_, &offset_);
        ctx_->IASetPrimitiveTopology(D3D11_PRIMITIVE_TOPOLOGY_TRIANGLESTRIP);
        ctx_->VSSetShader(vs_, nullptr, 0);
        ctx_->VSSetConstantBuffers(0, 1, &cbBuf_);
        ctx_->PSSetConstantBuffers(0, 1, &cbBuf_);
        if (planar)
        {
            ctx_->PSSetShader(psNV12_, nullptr, 0);
            ID3D11ShaderResourceView* views[2] = { srvY_, srvUV_ };
            ctx_->PSSetShaderResources(0, 2, views);
        }
        else
        {
            ctx_->PSSetShader(ps_, nullptr, 0);
            ctx_->PSSetShaderResources(0, 1, &srv_);
        }
        ctx_->PSSetSamplers(0, 1, &smp_);
        ctx_->Draw(4, 0);

        swap_->Present(0, 0);
        return true;
    }

private:
    struct CB { float rect[4]; float uv[4]; float look[4]; };

    bool MakeTargets()
    {
        ID3D11Texture2D* back = nullptr;
        if (FAILED(swap_->GetBuffer(0, IID_ID3D11Texture2D, (void**)&back)) || !back) return false;
        HRESULT hr = device_->CreateRenderTargetView(back, nullptr, &rtv_);
        back->Release();
        return SUCCEEDED(hr);
    }

    bool MakeTexture(UINT w, UINT h)
    {
        if (srv_) { srv_->Release(); srv_ = nullptr; }
        if (tex_) { tex_->Release(); tex_ = nullptr; }
        D3D11_TEXTURE2D_DESC d = {};
        d.Width = w;
        d.Height = h;
        d.MipLevels = 1;
        d.ArraySize = 1;
        d.Format = DXGI_FORMAT_B8G8R8A8_UNORM;
        d.SampleDesc.Count = 1;
        d.Usage = D3D11_USAGE_DYNAMIC;
        d.BindFlags = D3D11_BIND_SHADER_RESOURCE;
        d.CPUAccessFlags = D3D11_CPU_ACCESS_WRITE;
        if (FAILED(device_->CreateTexture2D(&d, nullptr, &tex_))) return false;
        D3D11_SHADER_RESOURCE_VIEW_DESC sv = {};
        sv.Format = d.Format;
        sv.ViewDimension = D3D11_SRV_DIMENSION_TEXTURE2D;
        sv.Texture2D.MipLevels = 1;
        if (FAILED(device_->CreateShaderResourceView(tex_, &sv, &srv_))) return false;
        texW_ = w;
        texH_ = h;
        return true;
    }

    bool MakePlanar(UINT w, UINT h)
    {
        if (texY_ && texPW_ == w && texPH_ == h) return true;
        if (srvY_) { srvY_->Release(); srvY_ = nullptr; }
        if (srvUV_) { srvUV_->Release(); srvUV_ = nullptr; }
        if (texY_) { texY_->Release(); texY_ = nullptr; }
        if (texUV_) { texUV_->Release(); texUV_ = nullptr; }

        D3D11_TEXTURE2D_DESC d = {};
        d.Width = w;
        d.Height = h;
        d.MipLevels = 1;
        d.ArraySize = 1;
        d.Format = DXGI_FORMAT_R8_UNORM;
        d.SampleDesc.Count = 1;
        d.Usage = D3D11_USAGE_DYNAMIC;
        d.BindFlags = D3D11_BIND_SHADER_RESOURCE;
        d.CPUAccessFlags = D3D11_CPU_ACCESS_WRITE;
        if (FAILED(device_->CreateTexture2D(&d, nullptr, &texY_))) return false;
        D3D11_SHADER_RESOURCE_VIEW_DESC sv = {};
        sv.Format = d.Format;
        sv.ViewDimension = D3D11_SRV_DIMENSION_TEXTURE2D;
        sv.Texture2D.MipLevels = 1;
        if (FAILED(device_->CreateShaderResourceView(texY_, &sv, &srvY_))) return false;

        d.Width = (w + 1) / 2;
        d.Height = (h + 1) / 2;
        d.Format = DXGI_FORMAT_R8G8_UNORM;
        if (FAILED(device_->CreateTexture2D(&d, nullptr, &texUV_))) return false;
        sv.Format = d.Format;
        if (FAILED(device_->CreateShaderResourceView(texUV_, &sv, &srvUV_))) return false;

        texPW_ = w;
        texPH_ = h;
        return true;
    }

    bool MakePipeline()
    {
        static const char kHLSL[] = R"(
cbuffer CB : register(b0)
{
    float4 gRect;   // xy 缩放, zw 平移（NDC）
    float4 gUV;     // xy 缩放, zw 平移
    float4 gLook;   // 亮度 / 对比度 / 饱和度 / 伽马，各自 -1..1
};
struct VSOut { float4 pos : SV_Position; float2 uv : TEXCOORD0; };
VSOut VSMain(float2 pos : POSITION, float2 uv : TEXCOORD0)
{
    VSOut o;
    o.pos = float4(pos * gRect.xy + gRect.zw, 0.0, 1.0);
    o.uv  = uv * gUV.xy + gUV.zw;
    return o;
}
Texture2D tex : register(t0);
Texture2D texY : register(t0);
Texture2D texUV : register(t1);
SamplerState smp : register(s0);

float3 ApplyLook(float3 c)
{
    // 亮度：整体加减，±0.35 上限，别一拉就死黑死白
    c += gLook.x * 0.35;

    // 对比度：绕 0.5 缩放，±40% 
    c = (c - 0.5) * (1.0 + gLook.y * 0.8) + 0.5;

    // 饱和度：和灰度混
    float luma = dot(c, float3(0.299, 0.587, 0.114));
    c = lerp(float3(luma, luma, luma), c, 1.0 + gLook.z);

    // 伽马：0.5x - 2x
    c = pow(max(c, 0.0), 1.0 / max(0.45, 1.0 + gLook.w * 0.9));
    return c;
}

float4 PSMain(VSOut i) : SV_Target
{
    float3 c = tex.Sample(smp, i.uv).rgb;
    return float4(saturate(ApplyLook(c)), 1.0);
}

// NV12 直给：亮度在 Y 平面，色度在 UV 平面，颜色换算在 GPU 上做
float4 PSNV12(VSOut i) : SV_Target
{
    float y = texY.Sample(smp, i.uv).r;
    float2 uv = texUV.Sample(smp, i.uv).rg;
    y = saturate((y - 16.0 / 255.0) * (255.0 / 219.0));
    float u = (uv.x - 128.0 / 255.0) * (255.0 / 224.0);
    float v = (uv.y - 128.0 / 255.0) * (255.0 / 224.0);
    float3 c;
    c.r = y + 1.402 * v;
    c.g = y - 0.344136 * u - 0.714136 * v;
    c.b = y + 1.772 * u;
    return float4(saturate(ApplyLook(saturate(c))), 1.0);
}
)";

        ID3DBlob* vsb = nullptr;
        ID3DBlob* psb = nullptr;
        ID3DBlob* ps2 = nullptr;
        ID3DBlob* err = nullptr;
        HRESULT hr = D3DCompile(kHLSL, strlen(kHLSL), "vw.hlsl", nullptr, nullptr,
                                "VSMain", "vs_4_0", 0, 0, &vsb, &err);
        if (FAILED(hr))
        {
            LogLine("vs compile fail: %s", err ? (const char*)err->GetBufferPointer() : "?");
            if (err) err->Release();
            return false;
        }
        hr = D3DCompile(kHLSL, strlen(kHLSL), "vw.hlsl", nullptr, nullptr,
                        "PSMain", "ps_4_0", 0, 0, &psb, &err);
        if (FAILED(hr))
        {
            LogLine("ps compile fail: %s", err ? (const char*)err->GetBufferPointer() : "?");
            if (err) err->Release();
            vsb->Release();
            return false;
        }

        hr = D3DCompile(kHLSL, strlen(kHLSL), "vw.hlsl", nullptr, nullptr,
                        "PSNV12", "ps_4_0", 0, 0, &ps2, &err);
        if (FAILED(hr))
        {
            LogLine("ps nv12 compile fail: %s", err ? (const char*)err->GetBufferPointer() : "?");
            if (err) err->Release();
            vsb->Release();
            psb->Release();
            return false;
        }

        if (FAILED(device_->CreateVertexShader(vsb->GetBufferPointer(), vsb->GetBufferSize(), nullptr, &vs_)) ||
            FAILED(device_->CreatePixelShader(psb->GetBufferPointer(), psb->GetBufferSize(), nullptr, &ps_)) ||
            FAILED(device_->CreatePixelShader(ps2->GetBufferPointer(), ps2->GetBufferSize(), nullptr, &psNV12_)))
        {
            vsb->Release();
            psb->Release();
            ps2->Release();
            return false;
        }
        ps2->Release();

        D3D11_INPUT_ELEMENT_DESC elems[2] = {
            { "POSITION", 0, DXGI_FORMAT_R32G32_FLOAT, 0, 0, D3D11_INPUT_PER_VERTEX_DATA, 0 },
            { "TEXCOORD", 0, DXGI_FORMAT_R32G32_FLOAT, 0, 8, D3D11_INPUT_PER_VERTEX_DATA, 0 },
        };
        if (FAILED(device_->CreateInputLayout(elems, 2, vsb->GetBufferPointer(), vsb->GetBufferSize(), &layout_)))
        {
            vsb->Release();
            psb->Release();
            return false;
        }
        vsb->Release();
        psb->Release();

        const float verts[16] = {
            -1.f,  1.f, 0.f, 0.f,
             1.f,  1.f, 1.f, 0.f,
            -1.f, -1.f, 0.f, 1.f,
             1.f, -1.f, 1.f, 1.f,
        };
        D3D11_BUFFER_DESC bd = {};
        bd.ByteWidth = sizeof(verts);
        bd.Usage = D3D11_USAGE_IMMUTABLE;
        bd.BindFlags = D3D11_BIND_VERTEX_BUFFER;
        D3D11_SUBRESOURCE_DATA sd = { verts, 0, 0 };
        if (FAILED(device_->CreateBuffer(&bd, &sd, &vbo_))) return false;
        stride_ = 16;
        offset_ = 0;

        D3D11_BUFFER_DESC cbd = {};
        cbd.ByteWidth = sizeof(CB);
        cbd.Usage = D3D11_USAGE_DYNAMIC;
        cbd.BindFlags = D3D11_BIND_CONSTANT_BUFFER;
        cbd.CPUAccessFlags = D3D11_CPU_ACCESS_WRITE;
        if (FAILED(device_->CreateBuffer(&cbd, nullptr, &cbBuf_))) return false;

        D3D11_SAMPLER_DESC sm = {};
        sm.Filter = D3D11_FILTER_MIN_MAG_MIP_LINEAR;
        sm.AddressU = D3D11_TEXTURE_ADDRESS_CLAMP;
        sm.AddressV = D3D11_TEXTURE_ADDRESS_CLAMP;
        sm.AddressW = D3D11_TEXTURE_ADDRESS_CLAMP;
        sm.MaxLOD = D3D11_FLOAT32_MAX;
        if (FAILED(device_->CreateSamplerState(&sm, &smp_))) return false;

        return true;
    }

    HWND hwnd_ = nullptr;
    UINT width_ = 0, height_ = 0;
    UINT texW_ = 0, texH_ = 0;
    UINT texPW_ = 0, texPH_ = 0;
    bool composition_ = false;
    int  look_[4] = { 0, 0, 0, 0 };

    ID3D11Device* device_ = nullptr;
    ID3D11DeviceContext* ctx_ = nullptr;
    IDXGISwapChain1* swap_ = nullptr;
    ID3D11RenderTargetView* rtv_ = nullptr;
    ID3D11Texture2D* tex_ = nullptr;
    ID3D11ShaderResourceView* srv_ = nullptr;
    ID3D11Texture2D* texY_ = nullptr;
    ID3D11Texture2D* texUV_ = nullptr;
    ID3D11ShaderResourceView* srvY_ = nullptr;
    ID3D11ShaderResourceView* srvUV_ = nullptr;
    ID3D11PixelShader* psNV12_ = nullptr;
    ID3D11VertexShader* vs_ = nullptr;
    ID3D11PixelShader* ps_ = nullptr;
    ID3D11InputLayout* layout_ = nullptr;
    ID3D11Buffer* vbo_ = nullptr;
    ID3D11Buffer* cbBuf_ = nullptr;
    ID3D11SamplerState* smp_ = nullptr;
    IDCompositionDevice* compDevice_ = nullptr;
    IDCompositionTarget* compTarget_ = nullptr;
    IDCompositionVisual* compVisual_ = nullptr;
    IDCompositionEffectGroup* compEffect_ = nullptr;   // 挂 opacity，交接淡入用
    UINT stride_ = 16, offset_ = 0;
};

//  GDI 兜底渲染
//  虚拟显卡上 DirectComposition 表面建得起来、但根本不上屏（VMware SVGA 4 MB
//  显存就这毛病），这时改走纯 CPU 路径：帧已由 VideoSource 转成 BGRA，这里只
//  做一次拉伸贴到窗口 DC。
//  两个必须注意的点：
//   1. 窗口还没 Show 出来时画不进任何地方，必须先把帧缓存住，等开关可见再贴；
//   2. 桌面层会重绘，必须让宿主窗口在 WM_PAINT 里自己把缓存帧重贴一遍，
//      否则被擦一次就永远空白。
class GdiRenderer
{
public:
    ~GdiRenderer() { Shutdown(); }

    bool Init(HWND hwnd, UINT width, UINT height, bool /*composition*/)
    {
        hwnd_ = hwnd;
        w_ = width ? width : 1;
        h_ = height ? height : 1;
        return hwnd_ != nullptr;
    }

    void Shutdown()
    {
        hwnd_ = nullptr;
        w_ = h_ = 1;
        bw_ = bh_ = 0;
        fill_ = 0;
        buf_.clear();
        buf_.shrink_to_fit();
    }

    bool Resize(UINT width, UINT height)
    {
        if (!width || !height) return false;
        w_ = width;
        h_ = height;
        return true;
    }

    void SetLook(int, int, int, int) {}   // GDI 路径不做色彩微调

    // 缓存这一帧；窗口已可见就顺便贴上去
    bool Draw(const VideoFrame& f, int fill)
    {
        if (f.w == 0 || f.h == 0 || f.px.empty()) return false;
        bw_ = f.w;
        bh_ = f.h;
        fill_ = fill;
        buf_.assign(f.px.begin(), f.px.end());   // 保留容量，不反复分配
        if (!hwnd_ || !IsWindow(hwnd_)) return false;
        if (!IsWindowVisible(hwnd_)) return true;    // 还没上场，等 WM_PAINT
        return Present();
    }

    bool Present()
    {
        if (!hwnd_ || !IsWindow(hwnd_)) return false;
        HDC dc = GetDC(hwnd_);
        if (!dc) return false;
        DrawInto(dc);
        ReleaseDC(hwnd_, dc);
        return true;
    }

    void DrawInto(HDC dc)
    {
        if (!dc || buf_.empty() || bw_ == 0 || bh_ == 0) return;

        int sw = (int)bw_, sh = (int)bh_;
        BITMAPINFO bi = {};
        bi.bmiHeader.biSize = sizeof(BITMAPINFOHEADER);
        bi.bmiHeader.biWidth = (LONG)sw;
        bi.bmiHeader.biHeight = -(LONG)sh;      // 自上而下
        bi.bmiHeader.biPlanes = 1;
        bi.bmiHeader.biBitCount = 32;
        bi.bmiHeader.biCompression = BI_RGB;

        int dx = 0, dy = 0, dw = (int)w_, dh = (int)h_;
        int sx = 0, sy = 0, cw = sw, ch = sh;

        if (fill_ == 1)                         // 适应：整幅图居中，留边
        {
            double k = std::min((double)w_ / sw, (double)h_ / sh);
            dw = (int)(sw * k);
            dh = (int)(sh * k);
            dx = ((int)w_ - dw) / 2;
            dy = ((int)h_ - dh) / 2;
        }
        else if (fill_ == 0)                    // 铺满：目标铺满，源居中裁切
        {
            double k = std::max((double)w_ / sw, (double)h_ / sh);
            cw = (int)(w_ / k);
            ch = (int)(h_ / k);
            sx = (sw - cw) / 2;
            sy = (sh - ch) / 2;
        }
        // fill_ == 2（拉伸）：保持上面的整幅缩放

        SetStretchBltMode(dc, HALFTONE);
        StretchDIBits(dc, dx, dy, dw, dh, sx, sy, cw, ch,
                      buf_.data(), &bi, DIB_RGB_COLORS, SRCCOPY);
    }

private:
    HWND hwnd_ = nullptr;
    UINT w_ = 1, h_ = 1;
    UINT bw_ = 0, bh_ = 0;                  // 缓存帧的原始尺寸
    int  fill_ = 0;
    std::vector<BYTE> buf_;                 // 最后一帧 BGRA，供 WM_PAINT 重贴
};

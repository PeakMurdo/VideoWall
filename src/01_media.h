//  解码：视频走 Media Foundation（系统解码器，零依赖），图片走 WIC
//  统一输出 32 位 BGRA 帧，自带时间戳
#pragma once

struct VideoFrame
{
    std::vector<BYTE> px;      // BGRA，自上而下
    UINT   w = 0;
    UINT   h = 0;
    double pts = 0.0;          // 显示时间戳（秒）
    bool   nv12 = false;       // true 时 px 不用，看 nv（NV12 平面，宽 w 高 h，后面跟 UV）
    const BYTE* nv = nullptr;
};

// 系统解不开的编码走内置 ffmpeg（见 softdec.h）
#include "softdec.h"

// 让解码器把帧留在显存：8K 素材在系统内存里要 2~3 GB，硬件解码后只剩几十 MB
static ID3D11Device*        g_hwDev = nullptr;
static ID3D11DeviceContext* g_hwCtx = nullptr;

// 一帧到底有没有画面内容：BGRA 走 px，硬件解码走 nv 平面
static inline bool HasPixels(const VideoFrame& f)
{
    return !f.px.empty() || (f.nv12 && f.nv != nullptr);
}

static IMFDXGIDeviceManager* MediaHwManager()
{
    static IMFDXGIDeviceManager* mgr = nullptr;
    static bool tried = false;
    if (tried) return mgr;
    tried = true;

    ID3D11Device* dev = nullptr;
    D3D_FEATURE_LEVEL lv = D3D_FEATURE_LEVEL_11_0;
    IDXGIAdapter1* ad = PickAdapter();

    // 虚拟显卡（VMware SVGA / VirtualBox / 基础渲染驱动）显存只有几 MB，
    // 硬解要建一张和屏幕同样大的 staging 纹理回读，建不出来或者拷不回来，
    // 结果就是一帧都拿不到、壁纸窗口永远不显示。这类环境直接走软解。
    if (ad && GetEnvironmentVariableW(L"VW_FORCE_HW", nullptr, 0) == 0)
    {
        DXGI_ADAPTER_DESC1 d = {};
        if (SUCCEEDED(ad->GetDesc1(&d)))
        {
            bool virt = wcsstr(d.Description, L"VMware") || wcsstr(d.Description, L"VirtualBox") ||
                        wcsstr(d.Description, L"Basic Render") || wcsstr(d.Description, L"Hyper-V") ||
                        wcsstr(d.Description, L"Remote") || wcsstr(d.Description, L"Parsec");
            if (virt || d.DedicatedVideoMemory < 16ull * 1024 * 1024)
            {
                LogLine("hw decode disabled on virtual gpu: %ls vram=%uMB",
                        d.Description, (UINT)(d.DedicatedVideoMemory / (1024 * 1024)));
                ad->Release();
                return nullptr;
            }
        }
    }

    HRESULT hr = D3D11CreateDevice(ad, ad ? D3D_DRIVER_TYPE_UNKNOWN : D3D_DRIVER_TYPE_HARDWARE, nullptr,
                                   D3D11_CREATE_DEVICE_VIDEO_SUPPORT | D3D11_CREATE_DEVICE_BGRA_SUPPORT,
                                   nullptr, 0, D3D11_SDK_VERSION, &dev, &lv, nullptr);
    if (ad) ad->Release();
    if (FAILED(hr) || !dev) { LogLine("hw device fail 0x%08lX", (unsigned long)hr); return mgr; }

    // 解码器和我们自己都要用这块设备，必须开多线程保护，否则会互相等死
    {
        ID3D10Multithread* mt = nullptr;
        if (SUCCEEDED(dev->QueryInterface(__uuidof(ID3D10Multithread), (void**)&mt)) && mt)
        {
            mt->SetMultithreadProtected(TRUE);
            mt->Release();
        }
    }

    UINT token = 0;
    if (SUCCEEDED(MFCreateDXGIDeviceManager(&token, &mgr)) && mgr &&
        SUCCEEDED(mgr->ResetDevice(dev, token)))
    {
        g_hwDev = dev;
        dev->GetImmediateContext(&g_hwCtx);
        LogLine("hw decode manager ready");
    }
    else
    {
        if (mgr) { mgr->Release(); mgr = nullptr; }
        dev->Release();
        LogLine("hw manager fail");
    }
    return mgr;
}

// 从显存把一帧拷到内存（staging 纹理按调用方各自持有，避免多线程抢同一张）
static bool ReadGpuSample(IMFSample* sample, ID3D11Texture2D** pstage, UINT& sw, UINT& sh,
                          BYTE** data, UINT& pitch)
{
    *data = nullptr;
    IMFMediaBuffer* mb = nullptr;
    if (FAILED(sample->GetBufferByIndex(0, &mb)) || !mb) return false;

    IMFDXGIBuffer* dxb = nullptr;
    if (FAILED(mb->QueryInterface(IID_IMFDXGIBuffer, (void**)&dxb)) || !dxb) { mb->Release(); return false; }

    ID3D11Texture2D* tex = nullptr;
    UINT sub = 0;
    dxb->GetSubresourceIndex(&sub);
    HRESULT hr = dxb->GetResource(IID_ID3D11Texture2D, (void**)&tex);
    dxb->Release();
    mb->Release();
    if (FAILED(hr) || !tex) return false;

    D3D11_TEXTURE2D_DESC d = {};
    tex->GetDesc(&d);
    if (!*pstage || sw != d.Width || sh != d.Height || d.Format != DXGI_FORMAT_NV12)
    {
        if (*pstage) { (*pstage)->Release(); *pstage = nullptr; }
        D3D11_TEXTURE2D_DESC sd = d;
        sd.Usage = D3D11_USAGE_STAGING;
        sd.BindFlags = 0;
        sd.CPUAccessFlags = D3D11_CPU_ACCESS_READ;
        sd.MiscFlags = 0;
        sd.ArraySize = 1;
        sd.MipLevels = 1;
        sd.SampleDesc.Count = 1;
        sd.SampleDesc.Quality = 0;
        if (FAILED(g_hwDev->CreateTexture2D(&sd, nullptr, pstage)) || !*pstage)
        {
            tex->Release();
            return false;
        }
        sw = d.Width;
        sh = d.Height;
    }

    g_hwCtx->CopySubresourceRegion(*pstage, 0, 0, 0, 0, tex, sub, nullptr);
    tex->Release();

    D3D11_MAPPED_SUBRESOURCE m = {};
    if (FAILED(g_hwCtx->Map(*pstage, 0, D3D11_MAP_READ, 0, &m)) || !m.pData) return false;
    *data = (BYTE*)m.pData;
    pitch = m.RowPitch;
    return true;
}

// 解不开的文件记一笔：同一个文件、同一个解码尺寸在 60 秒内失败 3 次就不再反复尝试。
// 8K 这类超出本机解码能力的片子，会被缩略图线程、预览线程、壁纸线程各自反复重开，
// 每开一次就要建一遍拓扑，白白烧 CPU 刷日志，看上去像"内存溢出卡死"。
struct OpenFailRec { std::wstring path; UINT w, h; bool soft; ULONGLONG t; int n; };
static std::mutex g_openFailMu;
static std::vector<OpenFailRec> g_openFails;

static bool OpenGiveUp(const std::wstring& path, UINT w, UINT h, bool soft = false)
{
    std::lock_guard<std::mutex> lk(g_openFailMu);
    ULONGLONG now = GetTickCount64();
    for (auto& r : g_openFails)
        if (_wcsicmp(r.path.c_str(), path.c_str()) == 0 && r.w == w && r.h == h && r.soft == soft)
        {
            if (now - r.t > 60000) { r.n = 0; r.t = now; return false; }
            return r.n >= 3;
        }
    return false;
}

static void OpenFailNote(const std::wstring& path, UINT w, UINT h, bool soft = false)
{
    std::lock_guard<std::mutex> lk(g_openFailMu);
    ULONGLONG now = GetTickCount64();
    for (auto& r : g_openFails)
        if (_wcsicmp(r.path.c_str(), path.c_str()) == 0 && r.w == w && r.h == h && r.soft == soft)
        {
            if (now - r.t > 60000) r.n = 0;
            r.t = now;
            if (++r.n == 3) LogLine("open give up cap %ux%u soft=%d %ls", w, h, (int)soft, path.c_str());
            return;
        }
    OpenFailRec r{ path, w, h, soft, now, 1 };
    g_openFails.push_back(r);
}

static void OpenFailClear(const std::wstring& path)
{
    std::lock_guard<std::mutex> lk(g_openFailMu);
    for (size_t i = 0; i < g_openFails.size(); ++i)
        if (_wcsicmp(g_openFails[i].path.c_str(), path.c_str()) == 0)
        { g_openFails.erase(g_openFails.begin() + (ptrdiff_t)i); return; }
}

class VideoSource
{
public:
    ~VideoSource() { Close(); }

    bool Open(const std::wstring& path, UINT maxW = 0, UINT maxH = 0, bool gpuFrames = true)
    {
        Close();
        path_ = path;
        gpuFrames_ = gpuFrames;
        std::wstring ext = LowerExt(path);
        if (IsImageExt(ext)) return OpenImage();

        // 先让系统解码器试一把：能硬解就继续用它（省电、省 CPU）
        // 刚试过 3 次都解不开的片子不再重开，避免缩略图/预览/壁纸三个线程轮着把它开一遍
        bool ok = false;
        // VW_FORCE_SOFT=1：跳过系统解码，直接走内置软解（排查/对拍用）
        bool forceSoft = GetEnvironmentVariableW(L"VW_FORCE_SOFT", nullptr, 0) > 0;
        if (!forceSoft && !OpenGiveUp(path, maxW, maxH, false))
            ok = OpenMF(maxW, maxH, gpuFrames);

        // 系统解不开（缺 HEVC/AV1/VP9 解码器、8K 协商不出输出类型）：内置软解兜底
        if (!ok && !OpenGiveUp(path, maxW, maxH, true))
        {
            if (soft_.Open(path, maxW, maxH, gpuFrames))
            {
                softMode_ = true;
                w_ = soft_.OutW();
                h_ = soft_.OutH();
                srcW_ = soft_.SrcW();
                srcH_ = soft_.SrcH();
                fps_ = soft_.Fps();
                duration_ = soft_.DurMs();
                hasAudio_ = soft_.HasAudio();
                LogLine("decode path: built-in soft decoder %ls", path.c_str());
                OpenFailClear(path);
                return w_ > 0 && h_ > 0;
            }
            OpenFailNote(path, maxW, maxH, true);
        }
        if (ok) OpenFailClear(path);
        return ok;
    }

    // 系统解码（Media Foundation）：原来的那条路径，代码原样搬进来
    bool OpenMF(UINT maxW, UINT maxH, bool gpuFrames)
    {
        (void)gpuFrames;
        std::wstring path = path_;
        IMFAttributes* attrs = nullptr;
        if (SUCCEEDED(MFCreateAttributes(&attrs, 4)))
        {
            if (GetEnvironmentVariableW(L"VW_BASIC", nullptr, 0) > 0)
                attrs->SetUINT32(MF_SOURCE_READER_ENABLE_VIDEO_PROCESSING, TRUE);
            else
                attrs->SetUINT32(MF_SOURCE_READER_ENABLE_ADVANCED_VIDEO_PROCESSING, TRUE);
            attrs->SetUINT32(MF_READWRITE_ENABLE_HARDWARE_TRANSFORMS, TRUE);
            attrs->SetUINT32(MF_SOURCE_READER_DISCONNECT_MEDIASOURCE_ON_SHUTDOWN, FALSE);

            // 硬件解码：帧留在显存，系统内存占用从 GB 级降到几十 MB
            if (GetEnvironmentVariableW(L"VW_NO_HW", nullptr, 0) == 0)
            {
                IMFDXGIDeviceManager* mgr = MediaHwManager();
                if (mgr) attrs->SetUnknown(MF_SOURCE_READER_D3D_MANAGER, mgr);
            }
        }

        HRESULT hr = MFCreateSourceReaderFromURL(path.c_str(), attrs, &reader_);
        if (FAILED(hr) && attrs)
        {
            attrs->SetUINT32(MF_SOURCE_READER_ENABLE_ADVANCED_VIDEO_PROCESSING, FALSE);
            attrs->SetUINT32(MF_SOURCE_READER_ENABLE_VIDEO_PROCESSING, TRUE);
            hr = MFCreateSourceReaderFromURL(path.c_str(), attrs, &reader_);
        }
        if (attrs) attrs->Release();
        if (FAILED(hr) || !reader_)
        {
            LogLine("mf open fail 0x%08lX %ls", (unsigned long)hr, path.c_str());
            OpenFailNote(path, maxW, maxH);
            Close();
            return false;
        }

        reader_->SetStreamSelection(MF_SOURCE_READER_ALL_STREAMS, FALSE);
        reader_->SetStreamSelection(MF_SOURCE_READER_FIRST_VIDEO_STREAM, TRUE);

        IMFMediaType* nat = nullptr;
        UINT32 nw = 0, nh = 0;
        if (SUCCEEDED(reader_->GetNativeMediaType((DWORD)MF_SOURCE_READER_FIRST_VIDEO_STREAM, 0, &nat)) && nat)
        {
            MFGetAttributeSize(nat, MF_MT_FRAME_SIZE, &nw, &nh);
            nat->Release();
        }

        // 源比屏幕大就按屏幕尺寸等比缩小解码，别拿 8K 原尺寸占几个 G 内存
        UINT32 outW = 0, outH = 0;
        UINT capW = maxW, capH = maxH;
        if (GetEnvironmentVariableW(L"VW_NO_SCALE", nullptr, 0) > 0) { capW = capH = 0; }
        if (capW && capH && nw && nh)
        {
            double k = 1.0;
            if (nw > capW) k = (double)capW / nw;
            if (nh > capH && (double)capH / nh < k) k = (double)capH / nh;
            if (k < 1.0)
            {
                outW = ((UINT32)(nw * k)) & ~1u;
                outH = ((UINT32)(nh * k)) & ~1u;
                if (outW < 2) outW = 2;
                if (outH < 2) outH = 2;
            }
        }

        // 先要 NV12：RGB32 那条路解码器要留一大堆 8K 中转表面，内存直接飙到 3 G
        hr = E_FAIL;
        {
            IMFMediaType* mt = nullptr;
            if (SUCCEEDED(MFCreateMediaType(&mt)))
            {
                mt->SetGUID(MF_MT_MAJOR_TYPE, MFMediaType_Video);
                mt->SetGUID(MF_MT_SUBTYPE, MFVideoFormat_NV12);
                mt->SetUINT32(MF_MT_INTERLACE_MODE, MFVideoInterlace_Progressive);
                if (outW) MFSetAttributeSize(mt, MF_MT_FRAME_SIZE, outW, outH);
                hr = reader_->SetCurrentMediaType((DWORD)MF_SOURCE_READER_FIRST_VIDEO_STREAM, nullptr, mt);
                mt->Release();
            }
            if (SUCCEEDED(hr)) nv12_ = true;
        }

        // 缩小尺寸解不了（虚拟机纯软解常见）：先退回原尺寸 NV12 再试一次
        if (FAILED(hr) && outW)
        {
            IMFMediaType* mt = nullptr;
            if (SUCCEEDED(MFCreateMediaType(&mt)))
            {
                mt->SetGUID(MF_MT_MAJOR_TYPE, MFMediaType_Video);
                mt->SetGUID(MF_MT_SUBTYPE, MFVideoFormat_NV12);
                mt->SetUINT32(MF_MT_INTERLACE_MODE, MFVideoInterlace_Progressive);
                hr = reader_->SetCurrentMediaType((DWORD)MF_SOURCE_READER_FIRST_VIDEO_STREAM, nullptr, mt);
                mt->Release();
            }
            if (SUCCEEDED(hr))
            {
                nv12_ = true;
                LogLine("mf nv12 full-size fallback %ls", path.c_str());
            }
        }

        if (FAILED(hr))
        {
            nv12_ = false;
            IMFMediaType* mt = nullptr;
            if (SUCCEEDED(MFCreateMediaType(&mt)))
            {
                mt->SetGUID(MF_MT_MAJOR_TYPE, MFMediaType_Video);
                mt->SetGUID(MF_MT_SUBTYPE, MFVideoFormat_RGB32);
                mt->SetUINT32(MF_MT_INTERLACE_MODE, MFVideoInterlace_Progressive);
                mt->SetUINT32(MF_MT_ALL_SAMPLES_INDEPENDENT, TRUE);
                if (outW) MFSetAttributeSize(mt, MF_MT_FRAME_SIZE, outW, outH);
                hr = reader_->SetCurrentMediaType((DWORD)MF_SOURCE_READER_FIRST_VIDEO_STREAM, nullptr, mt);
                if (FAILED(hr) && outW)
                {
                    // 缩不了就退回原尺寸
                    mt->DeleteItem(MF_MT_FRAME_SIZE);
                    hr = reader_->SetCurrentMediaType((DWORD)MF_SOURCE_READER_FIRST_VIDEO_STREAM, nullptr, mt);
                }
                mt->Release();
            }
        }
        if (FAILED(hr))
        {
            LogLine("mf output type fail 0x%08lX %ls", (unsigned long)hr, path.c_str());
            OpenFailNote(path, maxW, maxH);
            Close();
            return false;
        }

        IMFMediaType* cur = nullptr;
        if (SUCCEEDED(reader_->GetCurrentMediaType((DWORD)MF_SOURCE_READER_FIRST_VIDEO_STREAM, &cur)))
        {
            UINT32 w = 0, h = 0;
            MFGetAttributeSize(cur, MF_MT_FRAME_SIZE, &w, &h);
            UINT32 n = 0, d = 1;
            MFGetAttributeRatio(cur, MF_MT_FRAME_RATE, &n, &d);
            if (d == 0) d = 1;
            if (n > 0 && n < 1000) fps_ = (double)n / (double)d;
            w_ = w;
            h_ = h;
            cur->Release();
        }

        // 源尺寸（解码可能已缩小，界面显示要用原始分辨率）
        {
            IMFMediaType* nat = nullptr;
            if (SUCCEEDED(reader_->GetNativeMediaType((DWORD)MF_SOURCE_READER_FIRST_VIDEO_STREAM, 0, &nat)) && nat)
            {
                UINT32 nw = 0, nh = 0;
                MFGetAttributeSize(nat, MF_MT_FRAME_SIZE, &nw, &nh);
                srcW_ = nw ? nw : w_;
                srcH_ = nh ? nh : h_;
                nat->Release();
            }
            else { srcW_ = w_; srcH_ = h_; }
        }

        PROPVARIANT pv;
        PropVariantInit(&pv);
        if (SUCCEEDED(reader_->GetPresentationAttribute((DWORD)MF_SOURCE_READER_MEDIASOURCE, MF_PD_DURATION, &pv)))
        {
            if (pv.vt == VT_UI8) duration_ = (LONGLONG)(pv.uhVal.QuadPart / 10000);
            PropVariantClear(&pv);
        }

        // 顺带看一下有没有音轨（壁纸默认静音，做音轨判断用）
        IMFMediaType* at = nullptr;
        if (SUCCEEDED(reader_->GetNativeMediaType((DWORD)MF_SOURCE_READER_FIRST_AUDIO_STREAM, 0, &at)) && at)
        {
            hasAudio_ = true;
            at->Release();
        }

        LogLine("mf open ok %ux%u fps=%.2f dur=%lldms audio=%d %ls %ls",
                w_, h_, fps_, duration_, (int)hasAudio_, nv12_ ? L"nv12" : L"rgb32", path.c_str());
        OpenFailClear(path);
        return w_ > 0 && h_ > 0;
    }

    void Close()
    {
        if (softMode_ || soft_.Ok()) { soft_.Close(); softMode_ = false; }
        if (reader_) { reader_->Release(); reader_ = nullptr; }
        if (stage_) { stage_->Release(); stage_ = nullptr; }
        stageW_ = stageH_ = 0;
        still_ = false;
        nv12_ = false;
        hasAudio_ = false;
        w_ = h_ = 0;
        srcW_ = srcH_ = 0;
        duration_ = 0;
    }

    bool Still() const { return still_; }
    bool HasAudio() const { return hasAudio_; }

    // 图片：WIC 解一张，转成 BGRA 常驻
    bool OpenImage()
    {
        IWICImagingFactory* fac = nullptr;
        if (FAILED(CoCreateInstance(CLSID_WICImagingFactory, nullptr, CLSCTX_INPROC_SERVER,
                                    IID_IWICImagingFactory, (void**)&fac)) || !fac)
            return false;

        IWICBitmapDecoder* dec = nullptr;
        IWICBitmapFrameDecode* frm = nullptr;
        IWICFormatConverter* cvt = nullptr;
        bool ok = false;

        if (SUCCEEDED(fac->CreateDecoderFromFilename(path_.c_str(), nullptr, GENERIC_READ,
                                                     WICDecodeMetadataCacheOnDemand, &dec)) &&
            dec && SUCCEEDED(dec->GetFrame(0, &frm)) && frm &&
            SUCCEEDED(fac->CreateFormatConverter(&cvt)) && cvt &&
            SUCCEEDED(cvt->Initialize(frm, GUID_WICPixelFormat32bppBGRA,
                                      WICBitmapDitherTypeNone, nullptr, 0.0,
                                      WICBitmapPaletteTypeCustom)))
        {
            UINT w = 0, h = 0;
            cvt->GetSize(&w, &h);
            if (w > 0 && h > 0)
            {
                stillFrame_.w = w;
                stillFrame_.h = h;
                stillFrame_.px.resize((size_t)w * 4 * h);
                if (SUCCEEDED(cvt->CopyPixels(nullptr, w * 4, (UINT)stillFrame_.px.size(), stillFrame_.px.data())))
                {
                    w_ = w;
                    h_ = h;
                    srcW_ = w;
                    srcH_ = h;
                    still_ = true;
                    ok = true;
                    LogLine("image open ok %ux%u %ls", w, h, path_.c_str());
                }
            }
        }
        if (cvt) cvt->Release();
        if (frm) frm->Release();
        if (dec) dec->Release();
        fac->Release();
        return ok;
    }

    // 读下一帧；eos 表示已到结尾
    bool Read(VideoFrame& out, bool& eos)
    {
        eos = false;
        if (still_) { out = stillFrame_; eos = true; return true; }
        if (softMode_) return soft_.Read(out, eos);
        if (!reader_) return false;

        IMFSample* sample = nullptr;
        DWORD flags = 0;
        LONGLONG ts = 0;
        HRESULT hr = reader_->ReadSample((DWORD)MF_SOURCE_READER_FIRST_VIDEO_STREAM, 0,
                                         nullptr, &flags, &ts, &sample);
        if (FAILED(hr))
        {
            LogLine("mf readsample fail 0x%08lX", (unsigned long)hr);
            return false;
        }

        if (flags & MF_SOURCE_READERF_ENDOFSTREAM)
        {
            eos = true;
            if (sample) sample->Release();
            return true;
        }
        if (!sample) return true;

        // 硬件解码路径：直接从显存取一帧，系统内存不涨
        if (g_hwDev)
        {
            static int skipGpu = -1;
            if (skipGpu < 0) skipGpu = GetEnvironmentVariableW(L"VW_NO_GPU", nullptr, 0) > 0 ? 1 : 0;
            if (skipGpu)
            {
                out.w = w_; out.h = h_; out.pts = (double)ts / 10000000.0;
                sample->Release();
                return true;
            }
            BYTE* gdata = nullptr;
            UINT  gpitch = 0;
            if (ReadGpuSample(sample, &stage_, stageW_, stageH_, &gdata, gpitch) && gdata)
            {
                // 解码器输出的纹理尺寸可能比请求尺寸宽几个像素（按 16 对齐），
                // 这种情况不能直接丢掉，否则整条硬解路径一帧都出不来
                bool exact = (stageW_ == w_ && stageH_ == h_);
                bool nearS = (stageW_ >= w_ && stageH_ >= h_ &&
                              stageW_ - w_ <= 16 && stageH_ - h_ <= 16 &&
                              (stageW_ & 1u) == 0 && (stageH_ & 1u) == 0);
                if (exact || nearS)
                {
                    UINT fw = exact ? w_ : stageW_;
                    UINT fh = exact ? h_ : stageH_;
                    if (gpuFrames_ && nv12_)
                    {
                        // 只做一次行拷贝，颜色转换交给 GPU 着色器
                        const size_t ysz = (size_t)fw * fh;
                        nv12buf_.resize(ysz * 3 / 2);
                        for (UINT y = 0; y < fh; ++y)
                            memcpy(nv12buf_.data() + (size_t)y * fw, gdata + (size_t)y * gpitch, fw);
                        for (UINT y = 0; y < (fh + 1) / 2; ++y)
                            memcpy(nv12buf_.data() + ysz + (size_t)y * fw,
                                   gdata + (size_t)(fh + y) * gpitch, fw);
                        out.nv12 = true;
                        out.nv = nv12buf_.data();
                        out.w = fw; out.h = fh;
                    }
                    else ToFrame(out, gdata, (size_t)gpitch);
                    g_hwCtx->Unmap(stage_, 0);
                    sample->Release();
                    out.pts = (double)ts / 10000000.0;
                    return true;
                }
                g_hwCtx->Unmap(stage_, 0);
            }
        }

        IMFMediaBuffer* mbuf = nullptr;
        if (FAILED(sample->ConvertToContiguousBuffer(&mbuf)) || !mbuf)
        {
            sample->Release();
            return true;
        }

        BYTE* data = nullptr;
        LONG pitch = 0;
        IMF2DBuffer* m2d = nullptr;
        size_t realPitch = 0;
        bool got = false;
        if (SUCCEEDED(mbuf->QueryInterface(IID_IMF2DBuffer, (void**)&m2d)) && m2d)
        {
            if (SUCCEEDED(m2d->Lock2D(&data, &pitch)) && data)
            {
                realPitch = (size_t)(pitch < 0 ? -pitch : pitch);
                if (data)
                {
                    // 软解出来的 NV12 也直接给 GPU 着色器，省掉整帧 CPU 色彩转换
                    if (nv12_ && gpuFrames_) PackNV12(out, data, realPitch);
                    else ToFrame(out, data, realPitch);
                    got = true;
                }
                m2d->Unlock2D();
            }
            m2d->Release();
        }
        if (!got)
        {
            BYTE* raw = nullptr;
            DWORD len = 0;
            if (SUCCEEDED(mbuf->Lock(&raw, nullptr, &len)) && raw)
            {
                realPitch = w_ * (nv12_ ? 1 : 4);
                size_t need = nv12_ ? (realPitch * h_ * 3) / 2 : realPitch * h_;
                if (len >= (DWORD)need)
                {
                    if (nv12_ && gpuFrames_) PackNV12(out, raw, realPitch);
                    else ToFrame(out, raw, realPitch);
                }
                mbuf->Unlock();
            }
        }

        mbuf->Release();
        sample->Release();
        out.pts = (double)ts / 10000000.0;
        return true;
    }

    // 从头开始（Resume 时用）
    void Rewind() { SeekTo(0.0); }

    void SeekTo(double sec)
    {
        if (softMode_) { soft_.SeekTo(sec); return; }
        if (still_ || !reader_) return;
        PROPVARIANT v;
        PropVariantInit(&v);
        v.vt = VT_I8;
        v.hVal.QuadPart = (LONGLONG)(sec * 10000000.0);
        reader_->SetCurrentPosition(GUID_NULL, v);
        PropVariantClear(&v);
    }

    UINT Width()  const { return w_; }
    UINT Height() const { return h_; }
    UINT SrcWidth()  const { return srcW_ ? srcW_ : w_; }
    UINT SrcHeight() const { return srcH_ ? srcH_ : h_; }
    double Fps()  const { return fps_ > 0 ? fps_ : 30.0; }
    LONGLONG DurationMs() const { return duration_; }
    const std::wstring& Path() const { return path_; }

private:
    void CopyFrame(VideoFrame& out, const BYTE* src, size_t pitch)
    {
        const size_t rowBytes = (size_t)w_ * 4;
        out.w = w_;
        out.h = h_;
        out.px.resize(rowBytes * h_);
        for (UINT y = 0; y < h_; ++y)
            memcpy(out.px.data() + y * rowBytes, src + y * pitch, rowBytes);
    }

    // NV12 -> BGRA（BT.601 limited range），省掉解码器 8K RGB32 中转
    void CopyFrameNV12(VideoFrame& out, const BYTE* src, size_t pitch)
    {
        const size_t rowBytes = (size_t)w_ * 4;
        out.w = w_;
        out.h = h_;
        out.px.resize(rowBytes * h_);
        const BYTE* uvBase = src + pitch * h_;
        BYTE* dst = out.px.data();
        for (UINT y = 0; y < h_; ++y)
        {
            const BYTE* yrow = src + pitch * y;
            const BYTE* uvrow = uvBase + pitch * (y >> 1);
            BYTE* drow = dst + rowBytes * y;
            for (UINT x = 0; x < w_; ++x)
            {
                int Y = (int)yrow[x] - 16; if (Y < 0) Y = 0;
                const BYTE* uv = uvrow + ((size_t)x & ~(size_t)1);
                int U = (int)uv[0] - 128;
                int V = (int)uv[1] - 128;
                int C = 298 * Y + 128;
                int R = (C + 409 * V) >> 8;
                int G = (C - 100 * U - 208 * V) >> 8;
                int B = (C + 516 * U) >> 8;
                drow[x * 4 + 0] = (BYTE)(B < 0 ? 0 : B > 255 ? 255 : B);
                drow[x * 4 + 1] = (BYTE)(G < 0 ? 0 : G > 255 ? 255 : G);
                drow[x * 4 + 2] = (BYTE)(R < 0 ? 0 : R > 255 ? 255 : R);
                drow[x * 4 + 3] = 255;
            }
        }
    }

    // 软解 NV12 直接交给 GPU 着色器做色彩转换，省掉整帧 CPU 转换
    void PackNV12(VideoFrame& out, const BYTE* src, size_t pitch)
    {
        const size_t ysz = (size_t)w_ * h_;
        nv12buf_.resize(ysz * 3 / 2);
        for (UINT y = 0; y < h_; ++y)
            memcpy(nv12buf_.data() + (size_t)y * w_, src + (size_t)y * pitch, w_);
        const BYTE* uv = src + pitch * h_;
        for (UINT y = 0; y < (h_ + 1) / 2; ++y)
            memcpy(nv12buf_.data() + ysz + (size_t)y * w_, uv + (size_t)y * pitch, w_);
        out.nv12 = true;
        out.nv = nv12buf_.data();
        out.w = w_;
        out.h = h_;
    }

    void ToFrame(VideoFrame& out, const BYTE* src, size_t pitch)
    {
        if (nv12_)
        {
            static int skipConv = -1;
            if (skipConv < 0) skipConv = GetEnvironmentVariableW(L"VW_SKIP_CONV", nullptr, 0) > 0 ? 1 : 0;
            if (skipConv)
            {
                out.w = w_; out.h = h_;
                out.px.assign((size_t)w_ * 4 * h_, 0x40);
                return;
            }
            CopyFrameNV12(out, src, pitch);
        }
        else CopyFrame(out, src, pitch);
    }

    SoftSource soft_;
    bool softMode_ = false;
    IMFSourceReader* reader_ = nullptr;
    ID3D11Texture2D* stage_ = nullptr;   // 本实例的显存回读纹理
    UINT stageW_ = 0, stageH_ = 0;
    std::vector<BYTE> nv12buf_;          // GPU 帧：Y + UV 连在一起
    bool gpuFrames_ = true;
    std::wstring path_;
    bool   still_ = false;
    bool   nv12_ = false;
    bool   hasAudio_ = false;
    VideoFrame stillFrame_;
    UINT w_ = 0, h_ = 0;
    UINT srcW_ = 0, srcH_ = 0;      // 原始分辨率（解码可能缩小）
    double fps_ = 30.0;
    LONGLONG duration_ = 0;
};

// 声音：MF 解音轨 -> WASAPI 共享模式输出（桌面壁纸默认静音）
class AudioOut
{
public:
    ~AudioOut() { Stop(); }

    bool Start(const std::wstring& path, int volume, bool muted)
    {
        Stop();
        if (path.empty()) return false;
        path_ = path;
        volume_.store(volume);
        muted_.store(muted);
        quit_ = false;
        ran_ = false;
        th_ = std::thread(&AudioOut::Run, this);
        for (int i = 0; i < 20 && !ran_ && !quit_; ++i) Sleep(50);
        return ran_;
    }

    void Stop()
    {
        if (th_.joinable())
        {
            quit_ = true;
            th_.join();
        }
    }

    void SetVolume(int v)  { volume_.store(v); ApplyVol(); }
    void SetMuted(bool m)  { muted_.store(m); ApplyVol(); }

private:
    void ApplyVol()
    {
        if (vol_) vol_->SetMasterVolume(muted_ ? 0.0f : (float)volume_ / 100.0f, nullptr);
    }

    void Run()
    {
        CoInitializeEx(nullptr, COINIT_MULTITHREADED);

        IMMDeviceEnumerator* en = nullptr;
        IMMDevice* dev = nullptr;
        IAudioClient* ac = nullptr;
        IAudioRenderClient* rc = nullptr;
        WAVEFORMATEX* mix = nullptr;
        IMFSourceReader* ar = nullptr;

        auto cleanup = [&]() {
            if (ar) ar->Release();
            if (ac) { ac->Stop(); ac->Release(); }
            if (mix) CoTaskMemFree(mix);
            if (rc) rc->Release();
            if (vol_) { vol_->Release(); vol_ = nullptr; }
            if (dev) dev->Release();
            if (en) en->Release();
            CoUninitialize();
        };

        if (!path_.empty())
        {
            // 打开视频音轨
            IMFAttributes* attrs = nullptr;
            MFCreateAttributes(&attrs, 1);
            HRESULT hr = MFCreateSourceReaderFromURL(path_.c_str(), attrs, &ar);
            if (attrs) attrs->Release();
            if (FAILED(hr) || !ar) { LogLine("audio open fail"); cleanup(); return; }

            ar->SetStreamSelection(MF_SOURCE_READER_ALL_STREAMS, FALSE);
            ar->SetStreamSelection(MF_SOURCE_READER_FIRST_AUDIO_STREAM, TRUE);

            if (FAILED(CoCreateInstance(__uuidof(MMDeviceEnumerator), nullptr, CLSCTX_ALL,
                                        __uuidof(IMMDeviceEnumerator), (void**)&en)) || !en)
            {
                cleanup();
                return;
            }
            if (FAILED(en->GetDefaultAudioEndpoint(eRender, eConsole, &dev)) || !dev)
            {
                cleanup();
                return;
            }
            if (FAILED(dev->Activate(__uuidof(IAudioClient), CLSCTX_ALL, nullptr, (void**)&ac)) || !ac)
            {
                cleanup();
                return;
            }
            if (FAILED(ac->GetMixFormat(&mix)) || !mix)
            {
                cleanup();
                return;
            }

            IMFMediaType* mt = nullptr;
            if (SUCCEEDED(MFCreateMediaType(&mt)))
            {
                mt->SetGUID(MF_MT_MAJOR_TYPE, MFMediaType_Audio);
                mt->SetGUID(MF_MT_SUBTYPE, MFAudioFormat_PCM);
                mt->SetUINT32(MF_MT_AUDIO_NUM_CHANNELS, mix->nChannels);
                mt->SetUINT32(MF_MT_AUDIO_SAMPLES_PER_SECOND, mix->nSamplesPerSec);
                mt->SetUINT32(MF_MT_AUDIO_BITS_PER_SAMPLE, 16);
                mt->SetUINT32(MF_MT_AUDIO_BLOCK_ALIGNMENT, 2 * mix->nChannels);
                mt->SetUINT32(MF_MT_AUDIO_AVG_BYTES_PER_SECOND, 2 * mix->nChannels * mix->nSamplesPerSec);
                mt->SetUINT32(MF_MT_ALL_SAMPLES_INDEPENDENT, TRUE);
                hr = ar->SetCurrentMediaType((DWORD)MF_SOURCE_READER_FIRST_AUDIO_STREAM, nullptr, mt);
                mt->Release();
            }
            if (FAILED(hr))
            {
                LogLine("audio type fail 0x%08lX", (unsigned long)hr);
                cleanup();
                return;
            }

            const LONGLONG kBuffer100ns = 2000000;      // 200 ms
            hr = ac->Initialize(AUDCLNT_SHAREMODE_SHARED, 0, kBuffer100ns, 0, mix, nullptr);
            if (FAILED(hr))
            {
                LogLine("audio init fail 0x%08lX", (unsigned long)hr);
                cleanup();
                return;
            }
            UINT32 frames = 0;
            ac->GetBufferSize(&frames);
            bufFrames_ = frames;
            ac->GetService(__uuidof(IAudioRenderClient), (void**)&rc);
            ac->GetService(__uuidof(ISimpleAudioVolume), (void**)&vol_);
            if (!rc) { cleanup(); return; }
            ApplyVol();
            ac->Start();

            bool isFloat = false;
            if (mix->wFormatTag == WAVE_FORMAT_IEEE_FLOAT) isFloat = true;
            else if (mix->wFormatTag == WAVE_FORMAT_EXTENSIBLE)
            {
                WAVEFORMATEXTENSIBLE* ex = (WAVEFORMATEXTENSIBLE*)mix;
                static const GUID kFloatSub =
                    { 0x00000003, 0x0000, 0x0010, { 0x80, 0x00, 0x00, 0xAA, 0x00, 0x38, 0x9B, 0x71 } };
                isFloat = IsEqualGUID(ex->SubFormat, kFloatSub);
            }
            UINT32 ch = mix->nChannels;
            ran_ = true;
            LogLine("audio start ch=%u rate=%u float=%d vol=%d", ch, mix->nSamplesPerSec, (int)isFloat, (int)volume_.load());

            std::vector<float> buf;
            while (!quit_)
            {
                IMFSample* smp = nullptr;
                DWORD flags = 0;
                LONGLONG ts = 0;
                if (FAILED(ar->ReadSample((DWORD)MF_SOURCE_READER_FIRST_AUDIO_STREAM, 0, nullptr, &flags, &ts, &smp)))
                    break;
                if (flags & MF_SOURCE_READERF_ENDOFSTREAM)
                {
                    if (smp) smp->Release();
                    PROPVARIANT pv;
                    PropVariantInit(&pv);
                    pv.vt = VT_I8;
                    ar->SetCurrentPosition(GUID_NULL, pv);
                    PropVariantClear(&pv);
                    continue;
                }
                if (!smp) { Sleep(5); continue; }

                IMFMediaBuffer* mb = nullptr;
                if (FAILED(smp->ConvertToContiguousBuffer(&mb)) || !mb) { smp->Release(); continue; }

                BYTE* data = nullptr;
                DWORD len = 0;
                if (SUCCEEDED(mb->Lock(&data, nullptr, &len)) && data && len)
                {
                    size_t frameCount = len / (2 * ch);
                    buf.resize(frameCount * ch);
                    const short* s = (const short*)data;
                    for (size_t i = 0; i < frameCount * ch; ++i) buf[i] = (float)s[i] / 32768.0f;

                    size_t off = 0;
                    while (off < frameCount && !quit_)
                    {
                        UINT32 pad = 0;
                        ac->GetCurrentPadding(&pad);
                        UINT32 avail = bufFrames_ - pad;
                        if (avail == 0) { Sleep(4); continue; }
                        UINT32 chunk = (UINT32)std::min<size_t>(avail, frameCount - off);
                        BYTE* dst = nullptr;
                        if (FAILED(rc->GetBuffer(chunk, &dst)) || !dst) break;
                        if (isFloat)
                        {
                            float* f = (float*)dst;
                            for (UINT32 i = 0; i < chunk * ch; ++i) f[i] = buf[off * ch + i];
                        }
                        else
                        {
                            short* p = (short*)dst;
                            for (UINT32 i = 0; i < chunk * ch; ++i)
                                p[i] = (short)(buf[off * ch + i] * 32767.0f);
                        }
                        rc->ReleaseBuffer(chunk, 0);
                        off += chunk;
                    }
                    mb->Unlock();
                }
                mb->Release();
                smp->Release();
            }
            LogLine("audio stop");
        }

        cleanup();
    }

    std::wstring path_;
    std::thread th_;
    std::atomic<bool> quit_{ false }, ran_{ false }, muted_{ false };
    std::atomic<int> volume_{ 100 };
    IAudioClient* ac_keep_ = nullptr;
    ISimpleAudioVolume* vol_ = nullptr;
    UINT32 bufFrames_ = 0;
};


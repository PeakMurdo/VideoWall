//  壁纸引擎：一个实例 = 一块屏的一个播放线程
//  · 壁纸层挂载：WorkerW 子窗口 + DirectComposition（24H2+ 唯一可行路子）
//  · 支持播放中改填充/画面参数/速度/帧率上限，支持暂停、播完上报
#pragma once

#define VW_HOST_CLASS L"VideoWallHostWnd"

// 交接期标记：新旧两个壁纸窗口同时在屏上的那 1~2 秒里，绝不能做 z 序维护。
// 旧代码每 3 秒无条件 SetWindowPos(host, HWND_BOTTOM)，交接时正好把刚贴上去的
// 新窗口压到旧窗口下面 —— 画面会退回上一张、等旧窗口销毁再跳回来，那就是
// 「切换时的卡顿感」。交接期间这个标记为 true，z 序维护跳过。
static std::atomic<bool> g_lwHandover{ false };

struct EngineCfg
{
    std::wstring path;
    int  fill = 0;                 // 0 铺满 1 适应 2 拉伸
    int  speed = 100;              // 25..300 (%)
    int  fpsCap = 0;               // 0 不限
    int  look[4] = { 0, 0, 0, 0 }; // 亮度/对比度/饱和度/伽马
    bool loop = true;
    bool preview = false;
    HWND previewHost = nullptr;    // 非空：把画面渲染到这个窗口里（应用内预览）
    HWND host = nullptr;           // 调用方事先建好的宿主窗口（跨线程安全，退出时由调用方销毁）
    bool audio = false;            // 出声音（默认关，壁纸静音）
    int  volume = 100;             // 0..100
    RECT mon = { 0, 0, 0, 0 };     // 目标屏（虚拟桌面坐标）；全 0 = 主屏
};

struct TopPick
{
    HWND w = nullptr;
    DWORD pid = 0;
    HWND prefer = nullptr;          // 优先取这个父窗口的子窗口（Progman）
};

// 判断一个候选层是不是"真能用"的：explorer 里还有一堆 0x0、136x39 的隐藏
// 辅助 WorkerW，挂上去画面就画进一个不存在的地方，桌面永远不变。
static bool LayerUsable(HWND h)
{
    if (!h || !IsWindow(h) || !IsWindowVisible(h)) return false;
    RECT r = {};
    if (!GetWindowRect(h, &r)) return false;
    int cw = (int)(r.right - r.left), ch = (int)(r.bottom - r.top);
    int sw = GetSystemMetrics(SM_CXSCREEN), sh = GetSystemMetrics(SM_CYSCREEN);
    if (sw <= 0) sw = 1920;
    if (sh <= 0) sh = 1080;
    return cw * 2 >= sw && ch * 2 >= sh;
}

static BOOL CALLBACK FindTopLayerProc(HWND h, LPARAM lp)
{
    auto* p = reinterpret_cast<TopPick*>(lp);
    wchar_t cls[64] = {};
    GetClassNameW(h, cls, 64);
    if (lstrcmpW(cls, L"WorkerW") != 0) return TRUE;
    DWORD pid = 0;
    GetWindowThreadProcessId(h, &pid);
    if (pid != p->pid) return TRUE;                                  // 别的进程的动画窗口，跳过
    if (FindWindowExW(h, nullptr, L"SHELLDLL_DefView", nullptr)) return TRUE;
    if (!LayerUsable(h)) return TRUE;                                // 0×0 / 不可见的隐藏窗口
    if (p->prefer && GetParent(h) == p->prefer) { p->w = h; return FALSE; }  // 最优：Progman 的子窗口
    if (!p->w) p->w = h;
    return TRUE;
}

// 壁纸必须挂在图标层下面的那层，否则桌面右键菜单、图标都会被壁纸盖住。
// 首选 Progman 的直接子窗口（真正的壁纸层就在这里），找不到退回 Progman，
// 绝不挂进图标层。虚拟机/精简镜像里 explorer 建层可能慢半拍，多给几轮机会。
// outFallback 非空时回填：true = 只能挂在 Progman 上（图下层要另行压顺序）。
static HWND FindWallpaperLayer(bool* outFallback = nullptr)
{
    if (outFallback) *outFallback = false;

    HWND shell = GetShellWindow();
    if (!shell) shell = FindWindowW(L"Progman", nullptr);
    if (!shell) return nullptr;

    for (int attempt = 0; attempt < 4; ++attempt)
    {
        // 让 explorer 生成专门的壁纸层（24H2+ 必需，重复发送无副作用）
        DWORD_PTR r = 0;
        SendMessageTimeoutW(shell, 0x052C, 0, 0, SMTO_NORMAL, 2000, &r);

        // 1) Progman 的直接子窗口：挑那个没有 SHELLDLL_DefView 的 WorkerW
        HWND icon = nullptr, desk = nullptr;
        int skipped = 0;
        for (HWND c = GetWindow(shell, GW_CHILD); c; c = GetWindow(c, GW_HWNDNEXT))
        {
            wchar_t cls[64] = {};
            GetClassNameW(c, cls, 64);
            if (lstrcmpW(cls, L"WorkerW") != 0) continue;
            if (FindWindowExW(c, nullptr, L"SHELLDLL_DefView", nullptr))
            {
                if (!icon) icon = c;
            }
            else if (LayerUsable(c))
            {
                if (!desk) desk = c;
            }
            else
            {
                ++skipped;
            }
        }
        if (desk)
        {
            if (attempt) LogLine("wallpaper layer found on attempt %d", attempt + 1);
            return desk;
        }
        if (skipped && attempt == 0)
            LogLine("skipped %d unusable WorkerW under Progman", skipped);

        // 2) 顶层里找同一进程的、不含图标层的 WorkerW（优先 Progman 的子窗口）
        TopPick tp;
        GetWindowThreadProcessId(shell, &tp.pid);
        tp.prefer = shell;
        EnumWindows(FindTopLayerProc, reinterpret_cast<LPARAM>(&tp));
        if (tp.w)
        {
            if (attempt) LogLine("wallpaper layer(top) found on attempt %d", attempt + 1);
            return tp.w;
        }

        Sleep(250);
        HWND s2 = GetShellWindow();
        if (!s2) s2 = FindWindowW(L"Progman", nullptr);
        if (!s2) return nullptr;
        shell = s2;
    }

    if (outFallback) *outFallback = true;
    LogLine("no wallpaper WorkerW, fallback to Progman");
    return shell;
}

// 挂在 Progman 上时（没有专用 WorkerW），壁纸窗口会被图标层压住：
// 把壁纸插到 SHELLDLL_DefView 之后（z 序更底），图标和右键菜单继续盖在上面
static void SinkBelowIconLayer(HWND host)
{
    if (!host || !IsWindow(host)) return;
    HWND parent = GetParent(host);
    HWND dv = parent ? FindWindowExW(parent, nullptr, L"SHELLDLL_DefView", nullptr) : nullptr;
    if (dv)
        SetWindowPos(host, dv, 0, 0, 0, 0, SWP_NOMOVE | SWP_NOSIZE | SWP_NOACTIVATE);
    else
        SetWindowPos(host, HWND_BOTTOM, 0, 0, 0, 0, SWP_NOMOVE | SWP_NOSIZE | SWP_NOACTIVATE);
}

// 让桌面图标层重画，丢掉静态壁纸快照（24H2+ 首次挂载时必需）
// 只在「这一层第一次挂上去」时做一次：这动作要 hide/show 图标层两轮、共 4 次
// 60ms 的 Sleep，每次换壁纸都做就是桌面图标闪一下 + 肉眼可见的顿。
// 按 layer 句柄记，explorer 重启换了新层会再刷一次。
static void RefreshIconLayer(HWND layer)
{
    if (!layer) return;
    static std::atomic<uintptr_t> doneLayer{ 0 };
    uintptr_t prev = doneLayer.exchange((uintptr_t)layer);
    if (prev == (uintptr_t)layer) return;

    HWND defview = FindWindowExW(layer, nullptr, L"SHELLDLL_DefView", nullptr);
    if (!defview) defview = FindWindowExW(GetShellWindow(), nullptr, L"SHELLDLL_DefView", nullptr);
    if (!defview) return;
    RedrawWindow(defview, nullptr, nullptr, RDW_INVALIDATE | RDW_ALLCHILDREN | RDW_ERASE | RDW_UPDATENOW);
    for (int i = 0; i < 2; ++i)
    {
        ShowWindow(defview, SW_HIDE);
        Sleep(60);
        ShowWindow(defview, SW_SHOWNORMAL);
        Sleep(60);
    }
    LogLine("icon layer refreshed");
}

// 撤掉壁纸后把系统静态壁纸贴回去，不留一块黑
static void RestoreDesktopWallpaper()
{
    wchar_t wp[MAX_PATH] = {};
    DWORD cb = sizeof(wp), type = 0;
    if (RegGetValueW(HKEY_CURRENT_USER, L"Control Panel\\Desktop", L"WallPaper",
                     RRF_RT_REG_SZ, &type, wp, &cb) == ERROR_SUCCESS && wp[0])
    {
        SystemParametersInfoW(SPI_SETDESKWALLPAPER, 0, wp, SPIF_UPDATEINIFILE | SPIF_SENDWININICHANGE);
    }
    else
    {
        HWND shell = GetShellWindow();
        if (shell) InvalidateRect(shell, nullptr, TRUE);
    }
}

// 桌面图标显示 / 隐藏（旧版"隐藏桌面图标"）
static void SetDesktopIconsVisible(bool on)
{
    HWND shell = GetShellWindow();
    HWND defview = nullptr;
    if (shell) defview = FindWindowExW(shell, nullptr, L"SHELLDLL_DefView", nullptr);
    if (!defview)
    {
        HWND ww = FindWallpaperLayer();
        if (ww) defview = FindWindowExW(ww, nullptr, L"SHELLDLL_DefView", nullptr);
    }
    if (!defview) return;
    HWND list = FindWindowExW(defview, nullptr, L"SysListView32", nullptr);
    if (list) ShowWindow(list, on ? SW_SHOW : SW_HIDE);
}

// 当前 Windows 内部版本号（24H2 = 26000 起，壁纸层子窗口只认 DirectComposition）
static int WinBuildNumber()
{
    static int cached = -1;
    if (cached >= 0) return cached;
    cached = 0;
    HKEY k = nullptr;
    if (RegOpenKeyExW(HKEY_LOCAL_MACHINE, L"SOFTWARE\\Microsoft\\Windows NT\\CurrentVersion",
                      0, KEY_READ | KEY_WOW64_64KEY, &k) == ERROR_SUCCESS)
    {
        wchar_t buf[32] = {};
        DWORD cb = sizeof(buf), type = 0;
        if (RegGetValueW(k, nullptr, L"CurrentBuildNumber", RRF_RT_REG_SZ, &type, buf, &cb) == ERROR_SUCCESS)
            cached = _wtoi(buf);
        RegCloseKey(k);
    }
    return cached;
}

// 是不是虚拟显卡（VMware / VirtualBox / 沙箱软件渲染）。这类卡有个共同毛病：
// DirectComposition 表面建得起来，但根本合成不上屏，画面永远是黑的。
static bool IsVirtualGpu()
{
    static int cached = -1;
    if (cached >= 0) return cached != 0;
    cached = 0;

    IDXGIFactory1* fac = nullptr;
    if (FAILED(CreateDXGIFactory1(__uuidof(IDXGIFactory1), (void**)&fac)) || !fac) return false;

    DXGI_ADAPTER_DESC1 best = {};
    size_t bestMem = 0;
    IDXGIAdapter1* cur = nullptr;
    for (UINT i = 0; fac->EnumAdapters1(i, &cur) != DXGI_ERROR_NOT_FOUND; ++i)
    {
        DXGI_ADAPTER_DESC1 d = {};
        if (SUCCEEDED(cur->GetDesc1(&d)) && !(d.Flags & DXGI_ADAPTER_FLAG_SOFTWARE))
        {
            if (d.DedicatedVideoMemory >= bestMem) { bestMem = d.DedicatedVideoMemory; best = d; }
        }
        cur->Release();
        cur = nullptr;
    }
    fac->Release();

    bool virt = wcsstr(best.Description, L"VMware") || wcsstr(best.Description, L"VirtualBox") ||
                wcsstr(best.Description, L"Basic Render") || wcsstr(best.Description, L"Hyper-V") ||
                wcsstr(best.Description, L"Remote") || wcsstr(best.Description, L"Parsec") ||
                best.DedicatedVideoMemory < 16ull * 1024 * 1024;
    cached = virt ? 1 : 0;
    LogLine("gpu virtual=%d desc=%ls vram=%uMB build=%d", (int)virt, best.Description,
            (UINT)(best.DedicatedVideoMemory / (1024 * 1024)), WinBuildNumber());
    return virt;
}

static LRESULT CALLBACK HostProc(HWND h, UINT m, WPARAM w, LPARAM l)
{
    switch (m)
    {
    case WM_ERASEBKGND:
        return 1;
    case WM_PAINT:
    {
        PAINTSTRUCT ps;
        BeginPaint(h, &ps);
        // GDI 兜底模式：系统每要求重绘一次就把缓存帧重贴一遍，
        // 否则桌面层刷一次就把画面擦成空白
        GdiRenderer* g = reinterpret_cast<GdiRenderer*>(GetWindowLongPtrW(h, GWLP_USERDATA));
        if (g) g->DrawInto(ps.hdc);
        EndPaint(h, &ps);
        return 0;
    }
    case WM_KEYDOWN:
        if (w == VK_ESCAPE) { HWND p = GetParent(h); if (p) PostMessageW(p, WM_CLOSE, 0, 0); }
        return 0;
    }
    return DefWindowProcW(h, m, w, l);
}

static void RegisterHostClass()
{
    static bool done = false;
    if (done) return;
    WNDCLASSEXW wc = {};
    wc.cbSize = sizeof(wc);
    wc.lpfnWndProc = HostProc;
    wc.hInstance = GetModuleHandleW(nullptr);
    wc.lpszClassName = VW_HOST_CLASS;
    RegisterClassExW(&wc);
    done = true;
}

class WallpaperEngine
{
public:
    ~WallpaperEngine() { Stop(); }

    bool Apply(const EngineCfg& cfg)
    {
        Stop();
        if (cfg.path.empty() || !FileExists(cfg.path)) return false;
        cfg_ = cfg;
        fill_ = cfg.fill;
        speed_ = cfg.speed;
        fpsCap_ = cfg.fpsCap;
        look_[0] = cfg.look[0];
        look_[1] = cfg.look[1];
        look_[2] = cfg.look[2];
        look_[3] = cfg.look[3];
        loop_ = cfg.loop;
        quit_ = false;
        ended_ = false;
        ready_ = false;
        paused_ = false;
        th_ = std::thread(&WallpaperEngine::Run, this);
        return true;
    }

    void Stop()
    {
        if (th_.joinable())
        {
            quit_ = true;
            HWND h = host_;
            if (h && IsWindow(h)) PostMessageW(h, WM_NULL, 0, 0);
            th_.join();
        }
        host_ = nullptr;
        cfg_.path.clear();
    }

    // 播放中调整
    void SetFill(int f)            { fill_ = f; }
    void SetSpeed(int s)           { speed_ = s; }
    void SetFpsCap(int c)          { fpsCap_ = c; }
    void SetLook(int b, int c, int s, int g) { look_[0] = b; look_[1] = c; look_[2] = s; look_[3] = g; }
    void SetPaused(bool p)         { paused_ = p; if (audioStarted_) audio_.SetMuted(p || muted_); }
    void SetLoop(bool l)           { loop_ = l; }
    void SetAudio(bool on, int vol)
    {
        muted_ = !on;
        audio_.SetVolume(vol);
        if (audioStarted_) audio_.SetMuted(muted_);
    }

    bool Running()  const { return running_.load() && !quit_; }
    bool Ready()    const { return ready_.load(); }
    bool Ended()    const { return ended_.load(); }
    int  Fill()     const { return fill_; }
    bool IsImage()  const { return still_; }
    UINT SrcW()     const { return srcW_; }
    UINT SrcH()     const { return srcH_; }
    double SrcFps() const { return srcFps_; }
    LONGLONG DurMs() const { return durMs_; }
    double Pos()    const { return pos_.load(); }
    const std::wstring& Path() const { return cfg_.path; }
    const RECT& Mon() const { return cfg_.mon; }

private:
    void Run()
    {
        struct Guard
        {
            std::atomic<bool>* a;
            ~Guard() { a->store(false); }
        } guard{ &running_ };
        running_ = true;
        alive_ = true;

        CoInitializeEx(nullptr, COINIT_MULTITHREADED);
        // 交接时新旧两个引擎会同时跑：老引擎正在展示、新引擎在初始化（建设备、开解码器、
        // 解首帧，8K 软解还要吃满一个核）。这时候必须让老引擎优先拿到 CPU，
        // 否则用户看到的就是「切换前那张壁纸先掉帧」。降一档就够了，不能更低，
        // 再低新引擎自己会慢到明显拖后切换。
        SetThreadPriority(GetCurrentThread(), THREAD_PRIORITY_BELOW_NORMAL);
        RegisterHostClass();
        LogLine("engine start %ls fill=%d mon=%ld,%ld", cfg_.path.c_str(), fill_,
                cfg_.mon.left, cfg_.mon.top);

        int sw = cfg_.mon.right - cfg_.mon.left;
        int sh = cfg_.mon.bottom - cfg_.mon.top;
        if (sw <= 0 || sh <= 0)
        {
            sw = GetSystemMetrics(SM_CXSCREEN);
            sh = GetSystemMetrics(SM_CYSCREEN);
        }

        HWND layer = nullptr;
        HWND host = nullptr;
        bool ownHost = true;         // 窗口是不是本线程建的（只有本线程能销毁）
        bool topFallback = false;    // 没有 explorer 桌面，退化成置底顶层窗口
        bool virtualGpu = IsVirtualGpu();
        RECT lr = {};

        if (cfg_.previewHost)
        {
            // 应用内预览：宿主窗口通常由界面线程建好传进来，避免跨线程销毁时互锁
            if (cfg_.host && IsWindow(cfg_.host))
            {
                host = cfg_.host;
                ownHost = false;
            }
            else
            {
                host = CreateWindowExW(0, VW_HOST_CLASS, L"VideoWallPreviewHost",
                                       WS_CHILD | WS_VISIBLE, 0, 0, sw, sh, cfg_.previewHost,
                                       nullptr, GetModuleHandleW(nullptr), nullptr);
            }
        }
        else if (cfg_.preview)
        {
            host = CreateWindowExW(0, VW_HOST_CLASS, L"VideoWall 预览",
                                   WS_POPUP, 0, 0, sw, sh, nullptr, nullptr,
                                   GetModuleHandleW(nullptr), nullptr);
        }
        else
        {
            bool fallback = false;
            layer = FindWallpaperLayer(&fallback);
            if (!layer)
            {
                // 没有 shell 桌面（虚拟沙箱 / 桌面被禁的环境）：
                // 退化成置底顶层窗口，画面能看见，但会被普通窗口盖住 —— 兜底方案
                LogLine("no shell window, use bottom-most top-level fallback");
                topFallback = true;
                host = CreateWindowExW(WS_EX_NOACTIVATE | WS_EX_TOOLWINDOW | WS_EX_TRANSPARENT,
                                       VW_HOST_CLASS, L"VideoWall",
                                       WS_POPUP, cfg_.mon.left, cfg_.mon.top, sw, sh,
                                       nullptr, nullptr, GetModuleHandleW(nullptr), nullptr);
                if (host)
                    SetWindowPos(host, HWND_BOTTOM, cfg_.mon.left, cfg_.mon.top, sw, sh, SWP_NOACTIVATE);
            }
            else
            {
                GetWindowRect(layer, &lr);
                wchar_t lcls[64] = {};
                GetClassNameW(layer, lcls, 64);
                LogLine("wallpaper layer wnd=%p class=%ls rect=%ld,%ld-%ld,%ld vis=%d fallback=%d",
                        layer, lcls, lr.left, lr.top, lr.right, lr.bottom,
                        (int)IsWindowVisible(layer), (int)fallback);

                // 虚拟显卡上 GDI 才画得出画面，所以不能加 NOREDIRECTIONBITMAP
                // （那个样式会把窗口的重定向表面去掉，GDI 就没地方落笔了）
                DWORD exStyle = virtualGpu ? (WS_EX_NOACTIVATE | WS_EX_TRANSPARENT)
                                           : (WS_EX_NOREDIRECTIONBITMAP | WS_EX_NOACTIVATE | WS_EX_TRANSPARENT);
                host = CreateWindowExW(exStyle, VW_HOST_CLASS, L"VideoWall",
                                       WS_CHILD | WS_CLIPCHILDREN, 0, 0, sw, sh, layer, nullptr,
                                       GetModuleHandleW(nullptr), nullptr);
                if (host)
                {
                    SetWindowPos(host, HWND_BOTTOM,
                                 cfg_.mon.left - lr.left, cfg_.mon.top - lr.top, sw, sh,
                                 SWP_NOACTIVATE | SWP_NOZORDER);
                    if (fallback) SinkBelowIconLayer(host);
                }
            }
        }
        if (!host)
        {
            LogLine("create host fail %lu", GetLastError());
            CoUninitialize();
            return;
        }
        host_ = host;

        Renderer rd;
        GdiRenderer gd;
        bool gdiMode = virtualGpu;          // 虚拟显卡：DComp 表面建得起来但不上屏，直接走 GDI
        rd.SetLook(look_[0], look_[1], look_[2], look_[3]);
        auto drawFrame = [&](const VideoFrame& fr) -> bool {
            return gdiMode ? gd.Draw(fr, fill_) : rd.Draw(fr, fill_);
        };
        // 让宿主窗口过程能拿到渲染器，WM_PAINT 时自己把画面贴回去
        SetWindowLongPtrW(host, GWLP_USERDATA, (LONG_PTR)&gd);

        bool inited = false;
        if (gdiMode)
        {
            inited = gd.Init(host, (UINT)sw, (UINT)sh, false);
            if (inited) LogLine("renderer: gdi (virtual gpu)");
        }
        else if (topFallback || cfg_.preview || cfg_.previewHost)
        {
            inited = rd.Init(host, (UINT)sw, (UINT)sh, false);
        }
        else
        {
            // 主路径：DirectComposition（真机 24H2 唯一能上桌面的合成方式）
            inited = rd.Init(host, (UINT)sw, (UINT)sh, true);
            if (!inited)
            {
                // 虚拟 GPU（VMware SVGA / 沙箱软件渲染）经常建不起合成表面
                LogLine("composition path failed build=%d, try fallback", WinBuildNumber());
                rd.Shutdown();
                DestroyWindow(host);
                host_ = nullptr;

                if (layer && IsWindow(layer))
                {
                    // 22H2 及更早：壁纸层子窗口还能被 DWM 正常合成，普通 swapchain 可以用。
                    // 注意要把窗口换成带重定向表面的版本，NOREDIRECTIONBITMAP 下普通交换链画不出东西
                    GetWindowRect(layer, &lr);
                    host = CreateWindowExW(WS_EX_NOACTIVATE | WS_EX_TRANSPARENT,
                                           VW_HOST_CLASS, L"VideoWall",
                                           WS_CHILD | WS_CLIPCHILDREN, 0, 0, sw, sh, layer, nullptr,
                                           GetModuleHandleW(nullptr), nullptr);
                    if (host)
                    {
                        SetWindowPos(host, HWND_BOTTOM,
                                     cfg_.mon.left - lr.left, cfg_.mon.top - lr.top, sw, sh,
                                     SWP_NOACTIVATE | SWP_NOZORDER);
                        host_ = host;
                        inited = rd.Init(host, (UINT)sw, (UINT)sh, false);
                        if (inited) LogLine("fallback to classic swapchain ok");
                        else
                        {
                            // 交换链也画不上去：直接 CPU 贴图，慢，但一定看得见
                            LogLine("swapchain failed too, use gdi");
                            rd.Shutdown();
                            DestroyWindow(host);
                            host_ = nullptr;
                            host = CreateWindowExW(WS_EX_NOACTIVATE | WS_EX_TRANSPARENT,
                                                   VW_HOST_CLASS, L"VideoWall",
                                                   WS_CHILD | WS_CLIPCHILDREN, 0, 0, sw, sh, layer, nullptr,
                                                   GetModuleHandleW(nullptr), nullptr);
                            if (host)
                            {
                                SetWindowPos(host, HWND_BOTTOM,
                                             cfg_.mon.left - lr.left, cfg_.mon.top - lr.top, sw, sh,
                                             SWP_NOACTIVATE | SWP_NOZORDER);
                                host_ = host;
                                gdiMode = true;
                                inited = gd.Init(host, (UINT)sw, (UINT)sh, false);
                                if (inited) LogLine("renderer: gdi fallback");
                            }
                        }
                    }
                }
            }
        }
        if (!inited || !host)
        {
            LogLine("renderer init fail");
            rd.Shutdown();
            gd.Shutdown();
            if (host && IsWindow(host)) DestroyWindow(host);
            host_ = nullptr;
            CoUninitialize();
            return;
        }

        VideoSource src;
        // GDI 路径要 BGRA 帧（自己贴图才能显示），D3D 路径保留 NV12 交给着色器
        if (!src.Open(cfg_.path, (UINT)sw, (UINT)sh, !gdiMode))
        {
            rd.Shutdown();
            gd.Shutdown();
            if (ownHost && IsWindow(host)) DestroyWindow(host);
            host_ = nullptr;
            CoUninitialize();
            return;
        }

        // 供界面显示的信息（分辨率用原始尺寸，不显示解码后的缩小值）
        srcW_ = src.SrcWidth();
        srcH_ = src.SrcHeight();
        srcFps_ = src.Fps();
        durMs_ = src.DurationMs();
        still_ = src.Still();
        pos_ = 0.0;

        // 有音轨就起一个 WASAPI 输出（默认静音，设置里放开才会响）
        muted_ = !cfg_.audio;
        if (src.HasAudio())
        {
            audioStarted_ = audio_.Start(cfg_.path, cfg_.volume, muted_);
            LogLine("audio %d", (int)audioStarted_);
        }

        // 先出第一帧再让窗口登场：切壁纸不闪黑、不闪旧画面
        VideoFrame frame;
        bool eos = false;
        bool have = false;
        for (int i = 0; i < 90 && !quit_; ++i)
        {
            if (!src.Read(frame, eos)) break;
            if (HasPixels(frame)) { have = true; break; }
            if (eos) src.Rewind();
        }
        // 虚拟机/弱机器上解码器头几帧常常还没吐数据，给它一点时间再判死
        for (int i = 0; i < 150 && !quit_ && !have; ++i)
        {
            Sleep(10);
            if (!src.Read(frame, eos)) break;
            if (HasPixels(frame)) { have = true; break; }
            if (eos) src.Rewind();
        }
        if (!have) LogLine("first frame not available, host stays hidden");
        // 交接淡入：新窗口先以完全透明登场，旧壁纸在下面透出来，再 320ms 升到实心，
        // 切换就是「渐显」而不是硬切。图片壁纸、GDI、预览、顶层兜底没有可淡的合成视觉，
        // 一律直接硬切。VW_NOFADE=1 可关掉（真机上出异常时的排障开关）。
        bool noFadeEnv = GetEnvironmentVariableW(L"VW_NOFADE", nullptr, 0) != 0;
        bool fade = !gdiMode && !noFadeEnv && !still_ &&
                    !cfg_.preview && !cfg_.previewHost && !topFallback;
        if (have)
        {
            // GDI 必须先把窗口显示出来再贴图：隐藏窗口的 DC 上没有重定向表面，
            // 画上去的内容等于直接丢掉（这就是之前"日志一切正常、桌面没变化"的原因）
            if (gdiMode) ShowWindow(host, SW_SHOWNA);
            if (fade) rd.SetOpacity(0.f);
            drawFrame(frame);
            pos_ = frame.pts;
            if (!gdiMode) ShowWindow(host, SW_SHOWNA);
            if (!cfg_.preview && !cfg_.previewHost) RefreshIconLayer(layer);
            ready_ = true;
            if (fade) { fadeStart_ = std::chrono::steady_clock::now(); fading_ = true; }
        }

        using clock = std::chrono::steady_clock;
        auto start = clock::now();
        double base = 0;
        bool rebase = true;
        auto lastSize = clock::now();
        auto lastLayer = clock::now();
        auto lastGdiKick = clock::now();
        auto lastDraw = clock::now() - std::chrono::seconds(1);
        double lastLook[4] = { 9e9, 9e9, 9e9, 9e9 };
        int lastFill = -1;
        bool lastPaused = false;

        while (!quit_)
        {
            MSG msg;
            while (PeekMessageW(&msg, nullptr, 0, 0, PM_REMOVE))
            {
                TranslateMessage(&msg);
                DispatchMessageW(&msg);
            }

            auto now = clock::now();

            // GDI 模式定期把自己标脏，让 WM_PAINT 重贴缓存帧：
            // 桌面层 / explorer 重绘一次就会把画面擦掉，不补就永久空白
            if (gdiMode && now - lastGdiKick > std::chrono::milliseconds(400))
            {
                lastGdiKick = now;
                InvalidateRect(host, nullptr, FALSE);
            }

            // 画面参数 / 填充变了就即时推给渲染器，不用重开
            if (lastFill != fill_ || lastLook[0] != look_[0] || lastLook[1] != look_[1] ||
                lastLook[2] != look_[2] || lastLook[3] != look_[3])
            {
                lastFill = fill_;
                lastLook[0] = look_[0]; lastLook[1] = look_[1];
                lastLook[2] = look_[2]; lastLook[3] = look_[3];
                rd.SetLook(look_[0], look_[1], look_[2], look_[3]);
                if (have && HasPixels(frame)) drawFrame(frame);
            }

            // 暂停：停在这儿等，时间基准不往前走
            if (paused_)
            {
                if (!lastPaused) { lastPaused = true; LogLine("engine paused"); }
                Sleep(30);
                continue;
            }
            if (lastPaused) { lastPaused = false; rebase = true; }

            if (now - lastSize > std::chrono::milliseconds(1500))
            {
                lastSize = now;
                int nw = cfg_.mon.right - cfg_.mon.left;
                int nh = cfg_.mon.bottom - cfg_.mon.top;
                if (nw <= 0) nw = GetSystemMetrics(SM_CXSCREEN);
                if (nh <= 0) nh = GetSystemMetrics(SM_CYSCREEN);
                if (nw != sw || nh != sh)
                {
                    sw = nw; sh = nh;
                    if (layer) GetWindowRect(layer, &lr);
                    SetWindowPos(host, HWND_BOTTOM,
                                 cfg_.mon.left - lr.left, cfg_.mon.top - lr.top, sw, sh,
                                 SWP_NOACTIVATE);
                    if (gdiMode) gd.Resize((UINT)sw, (UINT)sh);
                    else rd.Resize((UINT)sw, (UINT)sh);
                    LogLine("monitor changed %dx%d", sw, sh);
                }
            }
            if (now - lastLayer > std::chrono::milliseconds(3000))
            {
                lastLayer = now;
                if (!IsWindow(host))
                {
                    LogLine("host window gone, engine exit");
                    break;
                }
                // explorer 重启 / 结构变化后自愈：父窗口不对就重新挂到壁纸层，并压到最底
                if (!cfg_.preview && !cfg_.previewHost)
                {
                    if (topFallback)
                    {
                        SetWindowPos(host, HWND_BOTTOM, 0, 0, 0, 0,
                                     SWP_NOMOVE | SWP_NOSIZE | SWP_NOACTIVATE);
                    }
                    else
                    {
                        HWND parent = GetParent(host);
                        if (!layer || !IsWindow(layer) || parent != layer)
                        {
                            bool fb = false;
                            HWND nl = FindWallpaperLayer(&fb);
                            if (nl && nl != parent)
                            {
                                SetParent(host, nl);
                                layer = nl;
                                GetWindowRect(layer, &lr);
                                SetWindowPos(host, HWND_BOTTOM,
                                             cfg_.mon.left - lr.left, cfg_.mon.top - lr.top, sw, sh,
                                             SWP_NOACTIVATE);
                                if (fb) SinkBelowIconLayer(host);
                                LogLine("wallpaper layer remounted");
                            }
                        }
                        else if (!g_lwHandover)
                        {
                            // 平时把窗口压在图标层下面，防止图标层重排后盖住壁纸；
                            // 交接期必须跳过，否则会把新窗口压到还没销毁的旧窗口下面
                            SetWindowPos(host, HWND_BOTTOM, 0, 0, 0, 0,
                                         SWP_NOMOVE | SWP_NOSIZE | SWP_NOACTIVATE);
                            SinkBelowIconLayer(host);
                        }
                    }
                }
            }

            if (src.Still())
            {
                have = true;                 // 图片：frame 一直有效，改填充时能直接重画
                Sleep(120);
                continue;
            }

            if (!have)
            {
                if (!src.Read(frame, eos)) break;
                if (eos) { src.Rewind(); Sleep(2); continue; }
                if (!HasPixels(frame)) { Sleep(1); continue; }
                have = true;
                rebase = true;
            }

            if (rebase)
            {
                start = clock::now();
                base = frame.pts;
                rebase = false;
            }
            else
            {
                double sp = speed_ / 100.0;
                if (sp < 0.25) sp = 0.25;
                double due = (frame.pts - base) * 1000.0 / sp;
                double elapsed = std::chrono::duration<double, std::milli>(clock::now() - start).count();
                double wait = due - elapsed;
                while (wait > 0 && !quit_ && !paused_)
                {
                    if (wait > 8) Sleep((DWORD)std::min(wait - 3.0, 15.0));
                    else Sleep(1);
                    elapsed = std::chrono::duration<double, std::milli>(clock::now() - start).count();
                    wait = due - elapsed;
                }
                if (paused_) { rebase = true; continue; }
            }

            // 帧率上限：不到点就不画（省 GPU，画面本来也没变）
            if (fpsCap_ > 0)
            {
                double gap = 1000.0 / fpsCap_;
                double since = std::chrono::duration<double, std::milli>(clock::now() - lastDraw).count();
                if (since + 0.5 < gap)
                {
                    have = false;
                    continue;
                }
            }
            lastDraw = clock::now();

            // 交接淡入：按时间推进而不是按帧数，8K 软解 20 帧也照样 320ms 走完
            if (fading_)
            {
                double t = std::chrono::duration<double, std::milli>(
                               clock::now() - fadeStart_).count() / 320.0;
                if (t >= 1.0) { t = 1.0; fading_ = false; }
                double e = 1.0 - (1.0 - t) * (1.0 - t);        // ease-out，尾巴收得慢一点
                rd.SetOpacity((float)e);
                if (!fading_) LogLine("fade in done");
            }

            if (!drawFrame(frame)) break;
            pos_ = frame.pts;

            have = false;
            if (!src.Read(frame, eos)) break;
            if (eos)
            {
                if (!loop_)
                {
                    // 不循环：停在最后一帧，等外面换下一条
                    LogLine("engine ended %ls", cfg_.path.c_str());
                    ended_ = true;
                    while (!quit_ && !loop_) Sleep(20);
                    if (quit_) break;
                    ended_ = false;
                }
                src.Rewind();
                rebase = true;
                Sleep(1);
                continue;
            }
            if (!HasPixels(frame)) { have = false; Sleep(1); continue; }
            have = true;
        }

        LogLine("engine stop");
        audio_.Stop();
        audioStarted_ = false;
        src.Close();
        rd.Shutdown();
        gd.Shutdown();
        if (ownHost && IsWindow(host)) DestroyWindow(host);   // 调用方建的窗口交给调用方销毁
        host_ = nullptr;
        CoUninitialize();
    }

    std::thread th_;
    AudioOut audio_;
    volatile bool audioStarted_ = false;
    volatile bool muted_ = true;
    HWND host_ = nullptr;
    EngineCfg cfg_;
    std::atomic<bool> quit_{ false }, paused_{ false }, ended_{ false }, ready_{ false }, alive_{ false }, running_{ false };
    std::atomic<bool> fading_{ false };                       // 正在交接淡入
    std::chrono::steady_clock::time_point fadeStart_{};       // 淡入起点
    std::atomic<double> pos_{ 0.0 };
    volatile bool still_ = false;
    volatile UINT srcW_ = 0, srcH_ = 0;
    volatile double srcFps_ = 30.0;
    volatile LONGLONG durMs_ = 0;
    volatile int fill_ = 0;
    volatile int speed_ = 100;
    volatile int fpsCap_ = 0;
    volatile int look_[4] = { 0, 0, 0, 0 };
    volatile bool loop_ = true;
};


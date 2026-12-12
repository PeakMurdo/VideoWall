//  VideoWall 动态壁纸 —— 程序入口
//  v1.0.0   Media Foundation 解码 + D3D11/DirectComposition 桌面层渲染
#include "src/00_common.h"
#include "src/01_media.h"
#include "src/02_render.h"
#include "src/03_wallpaper.h"
#include "src/04_state.h"
#include "src/05_settings.h"
#include "src/06_ui.h"
#include "src/07_agreement.h"

// 取 "-probe" 后面那个参数（命令行里的文件路径）
static std::wstring ArgValue(const wchar_t* key)
{
    int n = 0;
    LPWSTR* args = CommandLineToArgvW(GetCommandLineW(), &n);
    std::wstring v;
    if (args)
    {
        for (int i = 0; i + 1 < n; ++i)
            if (lstrcmpW(args[i], key) == 0) { v = args[i + 1]; break; }
        LocalFree(args);
    }
    return v;
}

int WINAPI WinMain(HINSTANCE inst, HINSTANCE, LPSTR, int)
{
    SetProcessDpiAwarenessContext(DPI_AWARENESS_CONTEXT_PER_MONITOR_AWARE_V2);
    SetProcessShutdownParameters(0x3FF, 0);

    bool probeMode = HasArg(L"-probe");
    if (probeMode) SetEnvironmentVariableW(L"VW_LOG", L"1");

    InitPaths();
    LogLine("=== start v%ls ===", APP_VERSION);

    // 命令行自检：VideoWall.exe -monitors
    // 只枚举显示器、不接桌面，验证多屏识别与离线屏过滤（换机器排查用）
    if (HasArg(L"-monitors"))
    {
        SetEnvironmentVariableW(L"VW_LOG", L"1");
        EnumerateMons();
        LogLine("monitors=%d", (int)g_mons.size());
        for (size_t i = 0; i < g_mons.size(); ++i)
            LogLine("mon %d: %ld,%ld %ldx%ld %ls", (int)i,
                    g_mons[i].left, g_mons[i].top,
                    g_mons[i].right - g_mons[i].left, g_mons[i].bottom - g_mons[i].top,
                    i < g_monName.size() ? g_monName[i].c_str() : L"");
        return 0;
    }

    // 命令行自检：VideoWall.exe -probe "文件路径"
    // 不接桌面、不起界面，只验证走哪条解码路径、解一帧要多久 —— 换机器排查用
    if (probeMode)
    {
        std::wstring f = ArgValue(L"-probe");
        if (f.empty()) { LogLine("probe: no file given"); return 2; }
        MFStartup(MF_VERSION, MFSTARTUP_LITE);
        VideoSource src;
        ULONGLONG t0 = GetTickCount64();
        bool wantNv12 = !HasArg(L"-bgra");
        bool ok = src.Open(f, (UINT)GetSystemMetrics(SM_CXSCREEN), (UINT)GetSystemMetrics(SM_CYSCREEN), wantNv12);
        ULONGLONG tOpen = GetTickCount64() - t0;
        if (!ok) { LogLine("probe: open failed %ls", f.c_str()); return 2; }
        VideoFrame fr;
        bool eos = false;
        int n = 0;
        ULONGLONG t1 = GetTickCount64();
        for (int i = 0; i < 90; ++i)
        {
            if (!src.Read(fr, eos) || eos) break;
            ++n;
        }
        ULONGLONG ms = GetTickCount64() - t1;
        LogLine("probe: open=%llums decode %d frames in %llums = %.1f fps, frame=%ux%u nv12=%d src=%ux%u",
                tOpen, n, ms, ms ? (n * 1000.0 / (double)ms) : 0.0, fr.w, fr.h, (int)fr.nv12,
                src.SrcWidth(), src.SrcHeight());
        return 0;
    }
    LoadCfg();
    // 系统控件（下拉、勾选、滑条）的深浅要赶在任何窗口创建之前定下来
    ApplyAppThemeMode(g_cfg.light == 0);

    // 壁纸库 -> 顺序/星标
    g_order = SplitNames(CfgStr(L"order"));
    g_stars = SplitNames(CfgStr(L"stars"));
    MonVideoLoad(CfgStr(L"monvideo"));
    ScanLibrary();

    // 单实例
    std::wstring cls = MainClassName();
    HWND old = FindWindowW(cls.c_str(), nullptr);
    if (old)
    {
        PostMessageW(old, WM_TRAYICON, ID_TRAY, WM_LBUTTONUP);
        return 0;
    }

    srand((unsigned)time(nullptr));
    // 系统媒体组件起不来（精简系统 / N 版 / 老镜像）不再直接罢工：
    // 内置软解不依赖 MF，照样能把壁纸放出来
    if (FAILED(MFStartup(MF_VERSION, MFSTARTUP_LITE)))
        LogLine("MediaFoundation startup failed, use built-in decoder only");

    bool silent = HasArg(L"-silent");

    g_icon = LoadIconW(inst, MAKEINTRESOURCEW(1));
    if (!g_icon) g_icon = LoadIconW(nullptr, IDI_APPLICATION);

    InitComCtl();
    CreateFonts();
    StartThumbThread();

    // 协议在安装程序的许可页点过同意，首次启动不再重复弹窗；
    // 这里只把当前协议版本记下来，设置 → 关于 里仍可回看文本
    CfgSetDword(L"agreeVer", AGREEMENT_VERSION);

    if (!CreateMainWindow(inst, silent)) return 1;

    // 预览模式：直接开预览窗口，不动桌面壁纸
    if (HasArg(L"-preview") && !g_cfg.last.empty())
        OpenPreview(g_cfg.last);

    // 排障用：启动后直接打开设置窗口（不注明则不打开）
    if (HasArg(L"-settings"))
        OpenSettings(g_main);

    RebuildList();
    UpdateStatus();

    MSG msg;
    while (GetMessageW(&msg, nullptr, 0, 0))
    {
        if (msg.hwnd == g_list && msg.message == WM_KEYDOWN) { /* 交给 ListView */ }
        TranslateMessage(&msg);
        DispatchMessageW(&msg);
    }

    g_thumbQuit = true;
    if (g_thumbThread.joinable()) g_thumbThread.join();
    if (g_thumbCsReady) DeleteCriticalSection(&g_thumbCs);
    g_wp.Stop();
    RestoreDesktopWallpaper();
    if (g_imgList) ImageList_Destroy(g_imgList);
    MFShutdown();
    return 0;
}

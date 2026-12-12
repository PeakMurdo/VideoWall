// 首次启动的协议窗口：隐私政策 + 用户协议两份文本一起维护，版本随程序走
#define AGREEMENT_VERSION 3

static const wchar_t* kClsAgree = L"VideoWallAgreement";

// 协议文本随版本维护：仓库地址统一写在 kRepoUrl，发布前替换成真实用户名

static const wchar_t* kAgreePrivacy =
    L"VideoWall 隐私政策\n"
    L"VideoWall 开源项目　项目主页：https://github.com/PeakMurdo/VideoWall\n"
    L"适用产品：VideoWall 动态壁纸（Windows 版）\n\n"
    L"VideoWall 完全在这台电脑上运行：不联网、不上传、不含广告与统计。"
    L"本政策说明我们接触哪些信息、用来做什么、存在哪里、存多久，以及你如何控制。\n\n"
    L"一、我们接触的信息\n"
    L"本程序不注册账号，不做任何网络请求，不收集姓名、电话、位置、设备标识（设备名、"
    L"硬件序列号、MAC 等）和使用统计。以下信息均只存在于这台电脑本地，不上传、不共享：\n\n"
    L"· 你主动导入的视频、图片：用于生成桌面动态壁纸，复制到程序目录下的 wallpapers 文件夹。\n"
    L"· 导入文件的文件名、时长、大小、首帧画面：用于素材列表与缩略图，缓存在程序目录；"
    L"随素材删除或卸载清除。\n"
    L"· 程序设置（播放顺序、停留时长、主题等）：用于记住你的偏好，存于当前用户注册表"
    L" HKCU\\Software\\VideoWallOfficial；卸载时删除。\n"
    L"· 协议同意记录：只保存已同意的协议版本号，用于判断下次启动是否还需要提示。\n\n"
    L"程序不读取剪贴板，不扫描你的磁盘目录；文件都是你在文件选择框里逐个指定的。\n\n"
    L"二、你的文件怎么处理\n"
    L"· 导入的素材复制一份到程序目录 wallpapers，原文件不被修改、不被移动。\n"
    L"· 缩略图缓存在程序目录，随素材删除、卸载程序一并清除。\n"
    L"· 删除素材只删程序目录里的副本，你原位置的源文件不受影响。\n\n"
    L"三、系统改动与权限\n"
    L"· 桌面壁纸：播放时接管桌面绘制，退出程序或切换回静态壁纸即还原。\n"
    L"· 开机自启（可选，默认关闭）：开启后只在 HKCU\\Software\\Microsoft\\Windows\\"
    L"CurrentVersion\\Run 写一条，可随时在设置里关掉。\n"
    L"· 单实例与托盘图标：常驻运行所需，不读取其他程序的数据。\n"
    L"· 安装与卸载：安装包写入程序目录并在开始菜单建立快捷方式；卸载时删除程序目录与注册表项。\n\n"
    L"四、联网与上传\n"
    L"程序不做任何网络请求，画面、文件和设置都不会离开这台电脑。"
    L"本程序不设服务器，不存在云端副本，也不向任何第三方共享、转让或公开你的信息。\n\n"
    L"五、存储与保存期限\n"
    L"素材与缓存保存在程序目录，注册表项只存设置与同意版本，"
    L"均在实现功能所必需的期间内保存：你删除素材、卸载程序时即被清除。"
    L"程序不做日志上传，也不留存任何使用记录。\n\n"
    L"六、你的权利\n"
    L"· 查阅与复制：素材就在程序目录与你的原位置，可随时查看和复制。\n"
    L"· 删除：可在程序内删除任意素材，或直接卸载程序，一次性清除程序目录与注册表配置。\n"
    L"· 撤回同意：卸载程序即视为停止使用；再次安装会重新征求同意。\n"
    L"· 账号注销：本程序不设账号体系，无需注销。\n"
    L"· 如行使上述权利遇到困难，或对本政策有疑问、意见、投诉，可通过下方联系方式与我们联系。\n\n"
    L"七、未成年人保护\n"
    L"本程序不含社交、支付和内容推荐功能，不面向未成年人单独收集任何信息。"
    L"若你是未满 14 周岁的未成年人，请在监护人陪同和同意下阅读本政策并使用本程序。"
    L"监护人如发现异常，可卸载程序，也可通过下方联系方式与我们联系。\n\n"
    L"八、本政策的更新\n"
    L"本政策随版本维护。处理规则发生实质变化时，协议版本号加一，并在程序启动时重新弹窗征求你的同意；"
    L"未获同意前，不会按新规则处理任何信息。你可在设置 → 关于 → 隐私政策与用户协议中随时查看当前文本。\n\n"
    L"九、联系我们\n"
    L"个人信息处理者：VideoWall 开源项目（纯本地处理，不设服务器）\n"
    L"联系渠道：GitHub Issues（见项目主页）\n"
    L"我们将在收到你的请求后 15 个工作日内答复。若你认为我们的处理行为损害了你的合法权益，"
    L"也可以向网信、市场监管等有关部门投诉举报，或依法向有管辖权的人民法院提起诉讼。";

static const wchar_t* kAgreeTerms =
    L"VideoWall 用户协议\n"
    L"VideoWall 开源项目　项目主页：https://github.com/PeakMurdo/VideoWall\n"
    L"本协议是你与 VideoWall 动态壁纸（Windows 版）开发者之间关于安装、使用本程序的约定。"
    L"涉及你个人信息的内容，见单独成文的《隐私政策》。\n\n"
    L"一、许可范围\n"
    L"本程序源代码以 MIT 许可证开源，全文见仓库根目录的 LICENSE。"
    L"你可以自由使用、复制、修改、合并、发布、分发、再许可甚至销售本程序的副本，"
    L"唯一要求是在副本或实质部分中保留版权声明与许可声明。\n"
    L"程序按「现状」提供，不附带任何明示或默示担保。\n\n"
    L"二、素材与版权\n"
    L"你导入的视频、图片仍归你或原作者所有，本程序不主张任何权利，也不会上传或分享。"
    L"请确认你对导入的素材拥有合法使用权；因素材版权引起的纠纷由使用者自行承担。\n\n"
    L"三、使用规则\n"
    L"不得利用本程序制作、传播违法违规内容，不得用于侵犯他人隐私、肖像权或著作权的用途。"
    L"你应遵守所在地区的法律法规。\n\n"
    L"四、功能说明\n"
    L"· 壁纸由本程序在桌面层绘制，退出程序、切换用户或系统进入锁屏时可能暂停。\n"
    L"· 视频解码优先用系统组件，缺少系统解码器时使用内置软解，个别编码格式可能无法播放。\n"
    L"· 开机自启为可选项，默认关闭；单实例与托盘图标用于常驻运行。\n"
    L"· 本程序完全在本机运行，不联网、不上传；素材与设置只保存在本机，"
    L"卸载即删除，请自行备份原始文件。\n\n"
    L"五、责任限制\n"
    L"本程序为个人作品，按现状提供。在法律允许的最大范围内，开发者不对因使用或无法使用本程序"
    L"造成的间接损失（如数据丢失、业务中断）承担责任；但本条不排除或限制依法不得排除的责任"
    L"（包括因故意或重大过失造成的损害，以及法律法规规定的消费者权利）。"
    L"因自行修改程序文件、使用非官方渠道版本导致的问题不在支持范围。\n\n"
    L"六、协议更新\n"
    L"本协议与《隐私政策》一起随版本维护：条款有实质调整时协议版本号加一，"
    L"并在程序启动时重新弹窗征求你的同意。你不同意新版条款的，可停止使用并卸载程序；"
    L"卸载前可在程序内删除素材，本地数据随卸载清除。\n\n"
    L"七、法律适用与争议解决\n"
    L"本协议的订立、执行与解释适用中华人民共和国法律。本协议与强制性法律规定冲突时，"
    L"以法律规定为准。因本协议产生的争议，双方应先友好协商；协商不成的，"
    L"任何一方可依法向有管辖权的人民法院提起诉讼。\n\n"
    L"八、联系方式\n"
    L"问题反馈：GitHub Issues\n"
    L"项目主页：https://github.com/PeakMurdo/VideoWall";

struct AgreeUi
{
    int tab = 0;
    int scroll = 0;
    int textH = 0;
    bool readOnly = false;
    bool ok = false;
    bool record = false;
    float s = 1.0f;
    HFONT fT = nullptr, fH = nullptr, fS = nullptr;
};

static AgreeUi g_ag;
static HWND g_agreeWnd = nullptr;

static int AD(int v) { return (int)(v * g_ag.s + 0.5f); }

static RECT AgreeTabRect(HWND h, int i)
{
    RECT cr = {};
    GetClientRect(h, &cr);
    int x = AD(26) + i * (AD(122) + AD(8));
    return RECT{ x, AD(100), x + AD(122), AD(100) + AD(32) };
}

static RECT AgreeBodyRect(HWND h)
{
    RECT cr = {};
    GetClientRect(h, &cr);
    return RECT{ AD(26), AD(144), cr.right - AD(26), cr.bottom - AD(96) };
}

static RECT AgreeBtnRect(HWND h, int i)
{
    RECT cr = {};
    GetClientRect(h, &cr);
    int y2 = cr.bottom - AD(20), y1 = y2 - AD(38);
    if (g_ag.readOnly)
        return RECT{ cr.right - AD(140), y1, cr.right - AD(26), y2 };
    int x2 = cr.right - AD(26), x1 = x2 - AD(140);
    if (i == 1) return RECT{ x1, y1, x2, y2 };
    if (i == 0) return RECT{ x1 - AD(14) - AD(150), y1, x1 - AD(14), y2 };
    return RECT{ AD(26), y1, AD(26) + AD(150), y2 };
}

// 正文高度（按当前宽度换行后量一次，滚动的上限靠它）
static int AgreeMeasure(HDC dc, HWND h, const wchar_t* s)
{
    RECT r = AgreeBodyRect(h);
    InflateRect(&r, -AD(14), -AD(12));
    HGDIOBJ of = SelectObject(dc, g_ag.fT);
    DrawTextW(dc, s, -1, &r, DT_CALCRECT | DT_WORDBREAK | DT_NOPREFIX | DT_EDITCONTROL);
    SelectObject(dc, of);
    return r.bottom - r.top + AD(24);
}

static void AgreeScrollTo(HWND h, int pos)
{
    RECT br = AgreeBodyRect(h);
    int viewH = br.bottom - br.top;
    int maxPos = g_ag.textH - viewH;
    if (maxPos < 0) maxPos = 0;
    if (pos < 0) pos = 0;
    if (pos > maxPos) pos = maxPos;
    if (pos != g_ag.scroll)
    {
        g_ag.scroll = pos;
        InvalidateRect(h, nullptr, FALSE);
    }
}

static void AgreePaint(HWND h)
{
    PAINTSTRUCT ps;
    HDC dc = BeginPaint(h, &ps);
    RECT cr = {};
    GetClientRect(h, &cr);
    SFillRect(dc, cr, TH().bg);

    RECT card = { AD(10), AD(8), cr.right - AD(10), cr.bottom - AD(8) };
    SFillRound(dc, card, AD(16), TH().card);
    SStrokeRound(dc, card, AD(16), TH().border);

    SText(dc, L"隐私政策与用户协议", { AD(26), AD(22), cr.right - AD(26), AD(54) },
          TH().ink, g_ag.fH, DT_LEFT | DT_SINGLELINE | DT_NOPREFIX);
    std::wstring sub = std::wstring(L"VideoWall v") + APP_VERSION + L"　协议版本 "
        + std::to_wstring(AGREEMENT_VERSION) + L"　更新 2026-12-12";
    SText(dc, sub.c_str(), { AD(26), AD(56), cr.right - AD(26), AD(74) },
          TH().dim, g_ag.fS, DT_LEFT | DT_SINGLELINE | DT_NOPREFIX);
    SText(dc, L"本机运行 · 不联网不上传 · 无广告统计 · 只在你主动导入素材或开启自启时改动本机",
          { AD(26), AD(74), cr.right - AD(26), AD(96) },
          TH().dim, g_ag.fS, DT_LEFT | DT_SINGLELINE | DT_NOPREFIX | DT_END_ELLIPSIS);

    // 页签
    const wchar_t* tabs[2] = { L"隐私政策", L"用户协议" };
    for (int i = 0; i < 2; ++i)
    {
        RECT r = AgreeTabRect(h, i);
        bool on = i == g_ag.tab;
        SFillRound(dc, r, AD(9), on ? TH().card : SMix(TH().card, TH().ink, 4, 100));
        SStrokeRound(dc, r, AD(9), on ? TH().accent : TH().border);
        SText(dc, tabs[i], r, on ? TH().ink : TH().dim, g_ag.fS,
              DT_CENTER | DT_VCENTER | DT_SINGLELINE | DT_NOPREFIX);
    }

    // 正文
    RECT br = AgreeBodyRect(h);
    SFillRound(dc, br, AD(12), SMix(TH().card, TH().ink, 4, 100));
    SStrokeRound(dc, br, AD(12), TH().border);
    const wchar_t* body = g_ag.tab == 0 ? kAgreePrivacy : kAgreeTerms;
    g_ag.textH = AgreeMeasure(dc, h, body);

    RECT inner = br;
    InflateRect(&inner, -AD(14), -AD(12));
    int viewH = br.bottom - br.top;
    int maxPos = g_ag.textH - viewH;
    bool needBar = maxPos > 0;
    if (needBar) inner.right -= AD(10);

    int save = SaveDC(dc);
    IntersectClipRect(dc, br.left + 2, br.top + 2, br.right - 2, br.bottom - 2);
    RECT tr = inner;
    tr.top -= g_ag.scroll;
    tr.bottom = tr.top + g_ag.textH + AD(40);
    HGDIOBJ of = SelectObject(dc, g_ag.fT);
    SetTextColor(dc, TH().ink);
    SetBkMode(dc, TRANSPARENT);
    DrawTextW(dc, body, -1, &tr, DT_WORDBREAK | DT_NOPREFIX | DT_EDITCONTROL);
    SelectObject(dc, of);
    RestoreDC(dc, save);

    // 滚动条：只画一条细的，位置按比例
    if (needBar)
    {
        int trackTop = br.top + AD(8), trackBot = br.bottom - AD(8);
        int trackH = trackBot - trackTop;
        int thumbH = (int)((double)trackH * viewH / (double)g_ag.textH);
        if (thumbH < AD(30)) thumbH = AD(30);
        int thumbTop = trackTop + (int)((double)(trackH - thumbH) * g_ag.scroll / (double)maxPos);
        RECT tk = { br.right - AD(8), trackTop, br.right - AD(4), trackBot };
        SFillRound(dc, tk, AD(2), SMix(TH().card, TH().ink, 8, 100));
        RECT th = { tk.left, thumbTop, tk.right, thumbTop + thumbH };
        SFillRound(dc, th, AD(2), SMix(TH().card, TH().ink, 26, 100));
    }

    SText(dc, L"两份条款都可滚动查看全文", { br.left, br.bottom + AD(6), br.right, br.bottom + AD(26) },
          TH().dim, g_ag.fS, DT_LEFT | DT_SINGLELINE | DT_NOPREFIX);

    // 按钮
    if (g_ag.readOnly)
    {
        RECT r = AgreeBtnRect(h, 1);
        SFillRoundGrad(dc, r, (r.bottom - r.top) / 2, TH().accent, TH().accent2);
        SText(dc, L"关闭", r, RGB(255, 255, 255), g_ag.fS,
              DT_CENTER | DT_VCENTER | DT_SINGLELINE | DT_NOPREFIX);
    }
    else
    {
        RECT quit = AgreeBtnRect(h, 2);
        SText(dc, L"不同意，退出应用", quit, TH().dim, g_ag.fS,
              DT_CENTER | DT_VCENTER | DT_SINGLELINE | DT_NOPREFIX);

        RECT no = AgreeBtnRect(h, 0);
        SFillRound(dc, no, (no.bottom - no.top) / 2, TH().card);
        SStrokeRound(dc, no, (no.bottom - no.top) / 2, TH().border);
        SText(dc, L"不同意，仅本机使用", no, TH().ink, g_ag.fS,
              DT_CENTER | DT_VCENTER | DT_SINGLELINE | DT_NOPREFIX);

        RECT ok = AgreeBtnRect(h, 1);
        SFillRoundGrad(dc, ok, (ok.bottom - ok.top) / 2, TH().accent, TH().accent2);
        SText(dc, L"同意并继续", ok, RGB(255, 255, 255), g_ag.fS,
              DT_CENTER | DT_VCENTER | DT_SINGLELINE | DT_NOPREFIX);
    }

    EndPaint(h, &ps);
}

static void AgreeFinish(HWND h, bool ok, bool record)
{
    g_ag.ok = ok;
    g_ag.record = record;
    DestroyWindow(h);
}

static LRESULT CALLBACK AgreeProc(HWND h, UINT m, WPARAM w, LPARAM l)
{
    switch (m)
    {
    case WM_ERASEBKGND:
        return 1;
    case WM_PAINT:
        AgreePaint(h);
        return 0;
    case WM_MOUSEWHEEL:
    {
        int d = GET_WHEEL_DELTA_WPARAM(w);
        AgreeScrollTo(h, g_ag.scroll - (d / WHEEL_DELTA) * AD(56));
        return 0;
    }
    case WM_LBUTTONUP:
    {
        POINT p = { GET_X_LPARAM(l), GET_Y_LPARAM(l) };
        for (int i = 0; i < 2; ++i)
        {
            RECT r = AgreeTabRect(h, i);
            if (PtInRect(&r, p))
            {
                if (g_ag.tab != i)
                {
                    g_ag.tab = i;
                    g_ag.scroll = 0;
                    InvalidateRect(h, nullptr, FALSE);
                }
                return 0;
            }
        }
        RECT ok = AgreeBtnRect(h, 1);
        if (PtInRect(&ok, p))
        {
            AgreeFinish(h, true, true);
            return 0;
        }
        if (!g_ag.readOnly)
        {
            RECT local = AgreeBtnRect(h, 0);
            if (PtInRect(&local, p))
            {
                AgreeFinish(h, true, false);
                return 0;
            }
            RECT quit = AgreeBtnRect(h, 2);
            if (PtInRect(&quit, p))
            {
                AgreeFinish(h, false, false);
                return 0;
            }
        }
        return 0;
    }
    case WM_KEYDOWN:
        if (w == VK_ESCAPE || w == VK_RETURN)
        {
            AgreeFinish(h, w == VK_RETURN, w == VK_RETURN);
            return 0;
        }
        break;
    case WM_CLOSE:
        AgreeFinish(h, g_ag.readOnly, false);
        return 0;
    case WM_DESTROY:
    {
        if (g_ag.fT) DeleteObject(g_ag.fT);
        if (g_ag.fH) DeleteObject(g_ag.fH);
        if (g_ag.fS) DeleteObject(g_ag.fS);
        g_ag.fT = g_ag.fH = g_ag.fS = nullptr;
        g_agreeWnd = nullptr;
        return 0;
    }
    }
    return DefWindowProcW(h, m, w, l);
}

// readOnly 时只给一个「关闭」，用在设置页回看
static bool AgreementDialog(HWND owner, bool readOnly)
{
    static bool clsReady = false;
    if (!clsReady)
    {
        WNDCLASSEXW wc = { sizeof(wc) };
        wc.lpfnWndProc = AgreeProc;
        wc.hInstance = GetModuleHandleW(nullptr);
        wc.hCursor = LoadCursorW(nullptr, IDC_ARROW);
        wc.lpszClassName = kClsAgree;
        RegisterClassExW(&wc);
        clsReady = true;
    }

    g_ag = AgreeUi();
    g_ag.readOnly = readOnly;
    UINT dpi = owner ? GetDpiForWindow(owner) : 96;
    if (dpi < 96) dpi = 96;
    g_ag.s = (float)dpi / 96.0f;

    int fh = -AD(15);
    g_ag.fT = CreateFontW(fh, 0, 0, 0, FW_NORMAL, 0, 0, 0, DEFAULT_CHARSET,
                          OUT_TT_PRECIS, CLIP_DEFAULT_PRECIS, CLEARTYPE_QUALITY,
                          DEFAULT_PITCH, L"Microsoft YaHei UI");
    g_ag.fH = CreateFontW(-AD(21), 0, 0, 0, FW_SEMIBOLD, 0, 0, 0, DEFAULT_CHARSET,
                          OUT_TT_PRECIS, CLIP_DEFAULT_PRECIS, CLEARTYPE_QUALITY,
                          DEFAULT_PITCH, L"Microsoft YaHei UI");
    g_ag.fS = CreateFontW(-AD(14), 0, 0, 0, FW_NORMAL, 0, 0, 0, DEFAULT_CHARSET,
                          OUT_TT_PRECIS, CLIP_DEFAULT_PRECIS, CLEARTYPE_QUALITY,
                          DEFAULT_PITCH, L"Microsoft YaHei UI");

    RECT wa = {};
    SystemParametersInfoW(SPI_GETWORKAREA, 0, &wa, 0);
    int w = AD(780), hh = AD(640);
    if (w > wa.right - wa.left) w = wa.right - wa.left;
    if (hh > wa.bottom - wa.top) hh = wa.bottom - wa.top;
    int x = wa.left + (wa.right - wa.left - w) / 2;
    int y = wa.top + (wa.bottom - wa.top - hh) / 2;

    g_agreeWnd = CreateWindowExW(0, kClsAgree, L"VideoWall 隐私政策与用户协议",
                                 WS_POPUP | WS_CAPTION | WS_SYSMENU, x, y, w, hh,
                                 owner, nullptr, GetModuleHandleW(nullptr), nullptr);
    if (!g_agreeWnd) return false;

    ShowWindow(g_agreeWnd, SW_SHOWNORMAL);
    SetForegroundWindow(g_agreeWnd);
    UpdateWindow(g_agreeWnd);

    while (g_agreeWnd)
    {
        MSG msg;
        if (!GetMessageW(&msg, nullptr, 0, 0)) break;
        TranslateMessage(&msg);
        DispatchMessageW(&msg);
    }
    if (g_ag.ok && g_ag.record) CfgSetDword(L"agreeVer", AGREEMENT_VERSION);
    return g_ag.ok;
}

// 设置页里的回看入口（首次启动不再弹，安装程序的许可页已经过了这一关）
void OpenAgreement(HWND owner)
{
    AgreementDialog(owner, true);
}

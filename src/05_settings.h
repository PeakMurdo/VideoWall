//  设置窗口：轮换 / 画面 / 场景 / 系统 / 多屏
//  大多改动即时生效；换片时长和图片停留要按各自那行的「确定」才写进配置
#pragma once

#define ID_SET_DUR        5001
#define ID_SET_SEC        5002
#define ID_SET_ORDER      5003
#define ID_SET_STAR       5004
#define ID_SET_SPEED      5005
#define ID_SET_FPS        5006
#define ID_SET_FILL       5007
#define ID_SET_BR         5010
#define ID_SET_CT         5011
#define ID_SET_SA         5012
#define ID_SET_GAM        5013
#define ID_SET_RESET      5014
#define ID_SET_AUTOPAUSE  5020
#define ID_SET_FULLSLOW   5021
#define ID_SET_POWER      5022
#define ID_SET_NIGHT      5023
#define ID_SET_LOCK       5024
#define ID_SET_SLEEP      5025
#define ID_SET_AUTOFP     5026
#define ID_SET_BOOT       5030
#define ID_SET_MINTRAY    5031
#define ID_SET_HIDEICONS  5032
#define ID_SET_AUTOSTART  5033
#define ID_SET_THEME      5034
#define ID_SET_MUTE       5060
#define ID_SET_VOL        5061
#define ID_SET_DIR        5040
#define ID_SET_MONLIST    5041
#define ID_SET_MONPICK    5042
#define ID_SET_MONCLR     5043
#define ID_SET_MONRES     5044
#define ID_SET_MONROW     5045
#define ID_SET_DONE       5050
#define ID_SET_IMG        5062      // 图片停留时长
#define ID_SET_SECOK      5063      // 换片时长那行的「确定」
#define ID_SET_IMGOK      5064      // 图片停留那行的「确定」
#define ID_SET_ABOUT      5070      // 关于卡片（只当版位用，内容在 WM_PAINT 里画）

static const wchar_t* kClsSettings = L"VideoWallSettings";
static HWND g_setWnd = nullptr;
static bool g_setMonOpen = false;    // 目标屏幕详情是否展开（推入式行）
static int  g_setAboutY = 0;         // 关于卡片的基准 y（展开时整体下移）
static int  g_setPendDur = -1;       // 换片时长：下拉里选中但还没按「确定」的值
static int  g_setPendImg = -1;       // 图片停留：同上

// 「确定」按下后的那条反馈：右下角"完成"左边显示几秒，替代 Android 端的气泡
static std::wstring g_setTip;
static bool         g_setTipOk = true;
static bool         g_setTipLive = false;
static ULONGLONG    g_setTipUntil = 0;
static const UINT_PTR kSetTipTimer = 71;

static HWND MkCtl(const wchar_t* cls, const wchar_t* text, DWORD style, int x, int y, int w, int h, int id)
{
    return CreateWindowExW(0, cls, text, WS_CHILD | WS_VISIBLE | style,
                           x, y, w, h, g_setWnd, (HMENU)(INT_PTR)id,
                           GetModuleHandleW(nullptr), nullptr);
}

static void SetComboSel(HWND cb, int i) { SendMessageW(cb, CB_SETCURSEL, i, 0); }

// 设置窗的主题化小工具（05 在 06 之前 include，绘图函数得自带）
static COLORREF SMix(COLORREF a, COLORREF b, int t, int n)
{
    if (n <= 0) n = 1;
    int r = GetRValue(a) + (GetRValue(b) - GetRValue(a)) * t / n;
    int g = GetGValue(a) + (GetGValue(b) - GetGValue(a)) * t / n;
    int bl = GetBValue(a) + (GetBValue(b) - GetBValue(a)) * t / n;
    return RGB(r, g, bl);
}

static COLORREF SetCardCol()
{
    return LGT() ? RGB(255, 255, 255) : RGB(27, 29, 37);
}
static COLORREF SetPanelCol()
{
    return LGT() ? RGB(247, 248, 252) : RGB(20, 22, 28);
}
static COLORREF SetBgCol()
{
    return LGT() ? RGB(244, 245, 249) : RGB(14, 15, 20);
}

static void SFillRect(HDC dc, const RECT& r, COLORREF c)
{
    HBRUSH b = CreateSolidBrush(c);
    FillRect(dc, &r, b);
    DeleteObject(b);
}

static void SFillRound(HDC dc, RECT r, int rad, COLORREF c)
{
    AAFillRound(dc, r, rad, c);
}

static void SStrokeRound(HDC dc, RECT r, int rad, COLORREF c)
{
    AAStrokeRound(dc, r, rad, c);
}

// 横向渐变胶囊（抗锯齿）
static void SFillRoundGrad(HDC dc, RECT r, int rad, COLORREF a, COLORREF b)
{
    AAFillRoundGradH(dc, r, rad, a, b);
}

static void SText(HDC dc, const wchar_t* s, RECT r, COLORREF c, HFONT f, UINT fmt)
{
    HGDIOBJ of = f ? SelectObject(dc, f) : nullptr;
    SetTextColor(dc, c);
    SetBkMode(dc, TRANSPARENT);
    DrawTextW(dc, s, -1, &r, fmt);
    if (of) SelectObject(dc, of);
}

// 带字距的小标题：逐字画，字间多留 track 像素（macOS 那种小号分组标题）
static void STextTracked(HDC dc, const wchar_t* s, int x, int y, COLORREF c, HFONT f, int track)
{
    HGDIOBJ of = f ? SelectObject(dc, f) : nullptr;
    SetTextColor(dc, c);
    SetBkMode(dc, TRANSPARENT);
    for (const wchar_t* p = s; *p; ++p)
    {
        wchar_t ch[2] = { *p, 0 };
        SIZE sz = {};
        GetTextExtentPoint32W(dc, ch, 1, &sz);
        TextOutW(dc, x, y, ch, 1);
        x += sz.cx + track;
    }
    if (of) SelectObject(dc, of);
}

static HBRUSH SetBrushCached(COLORREF c)
{
    // 缓存几支刷子就行；别删旧的——控件可能还捏着上一支没画完
    static HBRUSH b[6] = {};
    static COLORREF bc[6] = {};
    static int n = 0;
    for (int i = 0; i < n; ++i)
        if (bc[i] == c) return b[i];
    if (n < 6)
    {
        b[n] = CreateSolidBrush(c);
        bc[n] = c;
        n++;
        return b[n - 1];
    }
    return (HBRUSH)GetStockObject(NULL_BRUSH);
}

static bool IsGroupBoxCtrl(HWND c)
{
    wchar_t cls[64] = {};
    if (!GetClassNameW(c, cls, 64)) return false;
    if (_wcsicmp(cls, L"Button") != 0) return false;
    return (GetWindowLongW(c, GWL_STYLE) & 0xF) == BS_GROUPBOX;
}

// 卡片比原生分组框四周各让出一点，看起来像一张浮起来的卡
static RECT SetCardRect(HWND h, HWND gb)
{
    RECT r;
    GetWindowRect(gb, &r);
    MapWindowPoints(nullptr, h, (POINT*)&r, 2);
    r.right += 4;
    return r;
}

static bool SetInCard(HWND h, HWND c)
{
    RECT cr;
    if (!GetWindowRect(c, &cr)) return false;
    MapWindowPoints(nullptr, h, (POINT*)&cr, 2);
    for (HWND g = GetWindow(h, GW_CHILD); g; g = GetWindow(g, GW_HWNDNEXT))
    {
        if (!IsGroupBoxCtrl(g)) continue;
        RECT k = SetCardRect(h, g);
        if (cr.left >= k.left && cr.right <= k.right && cr.top >= k.top && cr.bottom <= k.bottom)
            return true;
    }
    return false;
}

// 控件脚下的底色：面板里的用面板色，面板外的用卡片色
static COLORREF SetSurfCol(HWND settings, HWND c)
{
    return SetInCard(settings, c) ? SetPanelCol() : SetCardCol();
}

// 自绘复选框的勾选状态自己存（改成 BS_OWNERDRAW 后系统不再维护 BM_GETCHECK）
static int ChkGet(HWND b) { return b ? (int)(INT_PTR)GetWindowLongPtrW(b, GWLP_USERDATA) : 0; }
static void ChkSet(HWND b, int v)
{
    if (!b) return;
    SetWindowLongPtrW(b, GWLP_USERDATA, v ? 1 : 0);
    InvalidateRect(b, nullptr, FALSE);
}

// 深色走系统自己的深色控件（Win11 上复选框/下拉/滑条一起变深），浅色回到默认
static void ApplyAppThemeMode(bool dark)
{
    typedef int (WINAPI* SetPreferredAppMode_t)(int);
    static SetPreferredAppMode_t pfn = nullptr;
    static bool once = false;
    if (!once)
    {
        once = true;
        HMODULE ux = LoadLibraryExW(L"uxtheme.dll", nullptr, LOAD_LIBRARY_SEARCH_SYSTEM32);
        if (ux) pfn = (SetPreferredAppMode_t)GetProcAddress(ux, MAKEINTRESOURCEA(135));
    }
    if (pfn) pfn(dark ? 2 : 0);   // 2 = ForceDark
}

static HFONT g_setFontB = nullptr;   // 卡片标题
static HFONT g_setFontS = nullptr;   // 按钮文字
static HFONT g_setFontT = nullptr;   // 分节小标题（小一号）
static HFONT g_setFontH = nullptr;   // 关于卡片里的软件名（大一号常规字重）

// 自绘控件
// 原生的下拉框和滑条到了深色主题下还是白的（系统根本没提供深色版），
// 干脆自己画一套：浅色深色都是同一套笔画，观感才跟主界面一致。
static const wchar_t* kClsVWSlider   = L"VWSetSlider";
static const wchar_t* kClsVWCombo    = L"VWSetCombo";
static const wchar_t* kClsVWComboPop = L"VWSetComboPop";
static const wchar_t* kClsVWList     = L"VWSetList";

static COLORREF SetInputCol()
{
    return LGT() ? RGB(246, 247, 251) : RGB(33, 36, 46);
}
static COLORREF SetTrackCol()
{
    return LGT() ? RGB(224, 227, 235) : RGB(62, 67, 82);
}

// 滑条
static int SliderVal(HWND h) { return (int)(INT_PTR)GetWindowLongPtrW(h, GWLP_USERDATA); }

static void SliderSetVal(HWND h, int v, bool notify, bool drag)
{
    if (v < 0) v = 0;
    if (v > 100) v = 100;
    int old = SliderVal(h);
    if (v == old) return;
    SetWindowLongPtrW(h, GWLP_USERDATA, (LONG_PTR)v);
    InvalidateRect(h, nullptr, FALSE);
    if (notify)
        SendMessageW(GetParent(h), WM_HSCROLL,
                     MAKEWPARAM(GetDlgCtrlID(h), drag ? TB_THUMBTRACK : TB_ENDTRACK), (LPARAM)h);
}

static void SliderFromX(HWND h, int x, bool drag)
{
    RECT cr;
    GetClientRect(h, &cr);
    int x0 = 12, x1 = cr.right - 12;
    if (x1 <= x0) return;
    int v = (x - x0) * 100 / (x1 - x0);
    SliderSetVal(h, v, true, drag);
}

static void PaintSlider(HWND h)
{
    PAINTSTRUCT ps;
    HDC dc = BeginPaint(h, &ps);
    RECT cr;
    GetClientRect(h, &cr);
    int cy = cr.bottom / 2;
    int x0 = 12, x1 = cr.right - 12;
    int v = SliderVal(h);
    int kx = x0 + (x1 - x0) * v / 100;

    SFillRect(dc, cr, SetSurfCol(GetParent(h), h));
    RECT tr = { x0, cy - 2, x1, cy + 2 };
    SFillRound(dc, tr, 3, SetTrackCol());
    if (kx > x0 + 4)
    {
        RECT fr = { x0, cy - 2, kx, cy + 2 };
        SFillRoundGrad(dc, fr, 3, TH().accent, TH().accent2);
    }
    // 手柄：白心圆点，一圈细边，投一点浅影（全部抗锯齿）
    AAFillCircle(dc, kx, cy + 1.0, 7.0, LGT() ? RGB(208, 212, 222) : RGB(8, 9, 12));
    AAFillCircle(dc, kx, cy, 7.0, TH().border);
    AAFillCircle(dc, kx, cy, 6.0, LGT() ? RGB(255, 255, 255) : RGB(238, 241, 248));
    EndPaint(h, &ps);
}

static LRESULT CALLBACK SliderProc(HWND h, UINT m, WPARAM w, LPARAM l)
{
    switch (m)
    {
    case WM_ERASEBKGND: return 1;
    case WM_PAINT: PaintSlider(h); return 0;
    case WM_LBUTTONDOWN:
        SetCapture(h);
        SliderFromX(h, GET_X_LPARAM(l), true);
        return 0;
    case WM_MOUSEMOVE:
        if (GetCapture() == h) SliderFromX(h, GET_X_LPARAM(l), true);
        return 0;
    case WM_LBUTTONUP:
        if (GetCapture() == h)
        {
            SliderFromX(h, GET_X_LPARAM(l), false);
            ReleaseCapture();
        }
        return 0;
    case TBM_GETPOS: return SliderVal(h);
    case TBM_SETPOS:
        SliderSetVal(h, (int)l, false, false);
        return 0;
    case TBM_SETRANGE:
    case TBM_SETPAGESIZE:
    case TBM_SETTIC:
        return 0;
    }
    return DefWindowProcW(h, m, w, l);
}

// 下拉框
struct VWComboData
{
    std::vector<std::wstring> items;
    int sel = -1;
    bool hot = false;
    HWND pop = nullptr;
};

static VWComboData* ComboData(HWND h)
{
    return (VWComboData*)GetWindowLongPtrW(h, GWLP_USERDATA);
}

static void PaintCombo(HWND h)
{
    VWComboData* d = ComboData(h);
    PAINTSTRUCT ps;
    HDC dc = BeginPaint(h, &ps);
    RECT cr;
    GetClientRect(h, &cr);
    // 先用所在面板底色铺满整块，再画圆角输入框——否则四个圆角外会残留未绘制像素
    SFillRect(dc, cr, SetSurfCol(GetParent(h), h));
    SFillRound(dc, cr, 8, SetInputCol());
    SStrokeRound(dc, cr, 8, d && d->hot ? TH().accent : TH().border);

    std::wstring txt;
    if (d && d->sel >= 0 && d->sel < (int)d->items.size()) txt = d->items[d->sel];
    RECT tr = { cr.left + 12, cr.top, cr.right - 26, cr.bottom };
    SText(dc, txt.c_str(), tr, TH().ink, g_setFontS ? g_setFontS : (HFONT)SendMessageW(GetParent(h), WM_GETFONT, 0, 0),
          DT_LEFT | DT_VCENTER | DT_SINGLELINE | DT_END_ELLIPSIS);

    // 右侧小箭头
    int ax = cr.right - 18, ay = cr.bottom / 2 - 2;
    HPEN pn = CreatePen(PS_SOLID, 2, TH().dim);
    HGDIOBJ op = SelectObject(dc, pn);
    MoveToEx(dc, ax - 4, ay - 2, nullptr);
    LineTo(dc, ax, ay + 3);
    LineTo(dc, ax + 4, ay - 2);
    SelectObject(dc, op);
    DeleteObject(pn);
    EndPaint(h, &ps);
}

struct VWPopData
{
    HWND combo = nullptr;
    int hot = -1;
    int scroll = 0;
};

static int PopItemH() { return 30; }

static void PaintComboPop(HWND h)
{
    VWPopData* pd = (VWPopData*)GetWindowLongPtrW(h, GWLP_USERDATA);
    VWComboData* cd = pd ? ComboData(pd->combo) : nullptr;
    if (!cd) return;
    PAINTSTRUCT ps;
    HDC dc = BeginPaint(h, &ps);
    RECT cr;
    GetClientRect(h, &cr);
    SFillRect(dc, cr, LGT() ? RGB(255, 255, 255) : RGB(30, 33, 42));
    SStrokeRound(dc, cr, 10, TH().border);

    int ih = PopItemH();
    int top = 6 - pd->scroll;
    for (int i = 0; i < (int)cd->items.size(); ++i)
    {
        RECT ir = { 6, top + i * ih, cr.right - 6, top + i * ih + ih };
        if (ir.bottom < 6 || ir.top > cr.bottom - 6) continue;
        bool sel = (i == cd->sel);
        bool hot = (i == pd->hot);
        if (sel || hot)
        {
            COLORREF bg = sel ? TH().accent : (LGT() ? RGB(238, 240, 246) : RGB(44, 48, 60));
            SFillRound(dc, ir, 7, bg);
        }
        RECT tr = { ir.left + 10, ir.top, ir.right - 8, ir.bottom };
        SText(dc, cd->items[i].c_str(), tr, sel ? RGB(255, 255, 255) : TH().ink, g_setFontS,
              DT_LEFT | DT_VCENTER | DT_SINGLELINE | DT_END_ELLIPSIS);
    }
    EndPaint(h, &ps);
}

static void CloseComboPop(HWND combo)
{
    VWComboData* d = ComboData(combo);
    if (d && d->pop) { DestroyWindow(d->pop); d->pop = nullptr; }
    InvalidateRect(combo, nullptr, FALSE);
}

static void PickComboIndex(HWND combo, int i)
{
    VWComboData* d = ComboData(combo);
    if (!d || i < 0 || i >= (int)d->items.size()) return;
    if (d->sel == i) { CloseComboPop(combo); return; }
    d->sel = i;
    InvalidateRect(combo, nullptr, TRUE);
    CloseComboPop(combo);
    SendMessageW(GetParent(combo), WM_COMMAND,
                 MAKEWPARAM(GetDlgCtrlID(combo), CBN_SELCHANGE), (LPARAM)combo);
}

static void OpenComboPop(HWND combo)
{
    VWComboData* d = ComboData(combo);
    if (!d || d->pop) return;
    int n = (int)d->items.size();
    if (n <= 0) return;
    RECT r;
    GetWindowRect(combo, &r);
    int ih = PopItemH();
    int hgt = n * ih + 12;
    if (hgt > 336) hgt = 336;
    int wdt = r.right - r.left;
    if (wdt < 90) wdt = 90;
    RECT wa = {};
    SystemParametersInfoW(SPI_GETWORKAREA, 0, &wa, 0);
    int x = r.left, y = r.bottom + 2;
    if (y + hgt > wa.bottom) y = r.top - hgt - 2;
    if (x + wdt > wa.right) x = wa.right - wdt;
    HWND pop = CreateWindowExW(WS_EX_TOOLWINDOW | WS_EX_TOPMOST, kClsVWComboPop, L"", WS_POPUP,
                               x, y, wdt, hgt, GetParent(combo), nullptr, GetModuleHandleW(nullptr), nullptr);
    if (!pop) { LogLine("combopop: create failed err=%lu", GetLastError()); return; }
    HRGN rr = CreateRoundRectRgn(0, 0, wdt + 1, hgt + 1, 20, 20);
    SetWindowRgn(pop, rr, FALSE);
    VWPopData* pd = new VWPopData();
    pd->combo = combo;
    // 让当前选中项尽量露出来
    int viewH = hgt - 12;
    if (d->sel >= 0)
    {
        int need = (d->sel + 1) * ih;
        if (need > viewH) pd->scroll = need - viewH;
    }
    SetWindowLongPtrW(pop, GWLP_USERDATA, (LONG_PTR)pd);
    d->pop = pop;
    ShowWindow(pop, SW_SHOW);
    SetForegroundWindow(pop);
    SetFocus(pop);
    InvalidateRect(pop, nullptr, TRUE);
    InvalidateRect(combo, nullptr, FALSE);
}

static LRESULT CALLBACK ComboPopProc(HWND h, UINT m, WPARAM w, LPARAM l)
{
    VWPopData* pd = (VWPopData*)GetWindowLongPtrW(h, GWLP_USERDATA);
    switch (m)
    {
    case WM_ERASEBKGND: return 1;
    case WM_PAINT: PaintComboPop(h); return 0;
    case WM_MOUSEMOVE:
    {
        if (!pd) break;
        int i = (GET_Y_LPARAM(l) - 6 + pd->scroll) / PopItemH();
        if (i != pd->hot) { pd->hot = i; InvalidateRect(h, nullptr, FALSE); }
        return 0;
    }
    case WM_LBUTTONDOWN:
    {
        if (!pd) break;
        int i = (GET_Y_LPARAM(l) - 6 + pd->scroll) / PopItemH();
        PickComboIndex(pd->combo, i);
        return 0;
    }
    case WM_MOUSEWHEEL:
    {
        if (!pd) break;
        VWComboData* cd = ComboData(pd->combo);
        int viewH = 0;
        RECT cr; GetClientRect(h, &cr); viewH = cr.bottom - 12;
        int maxS = (int)cd->items.size() * PopItemH() - viewH;
        if (maxS < 0) maxS = 0;
        pd->scroll -= GET_WHEEL_DELTA_WPARAM(w) / WHEEL_DELTA * 30;
        if (pd->scroll < 0) pd->scroll = 0;
        if (pd->scroll > maxS) pd->scroll = maxS;
        pd->hot = -1;
        InvalidateRect(h, nullptr, FALSE);
        return 0;
    }
    case WM_KEYDOWN:
        if (!pd) break;
        if (w == VK_ESCAPE) { CloseComboPop(pd->combo); return 0; }
        if (w == VK_RETURN) { PickComboIndex(pd->combo, pd->hot); return 0; }
        if (w == VK_DOWN || w == VK_UP)
        {
            VWComboData* cd = ComboData(pd->combo);
            int i = pd->hot < 0 ? cd->sel : pd->hot;
            i += (w == VK_DOWN) ? 1 : -1;
            if (i < 0) i = 0;
            if (i >= (int)cd->items.size()) i = (int)cd->items.size() - 1;
            pd->hot = i;
            RECT cr; GetClientRect(h, &cr);
            int viewH = cr.bottom - 12;
            int y = i * PopItemH();
            if (y < pd->scroll) pd->scroll = y;
            if (y + PopItemH() > pd->scroll + viewH) pd->scroll = y + PopItemH() - viewH;
            InvalidateRect(h, nullptr, FALSE);
            return 0;
        }
        break;
    case WM_ACTIVATE:
        // 点到别处就收起（和系统下拉一个脾气）
        if (pd && LOWORD(w) == WA_INACTIVE) PostMessageW(h, WM_APP + 70, 0, 0);
        return 0;
    case WM_APP + 70:
        if (pd) CloseComboPop(pd->combo);
        return 0;
    case WM_DESTROY:
        if (pd) { SetWindowLongPtrW(h, GWLP_USERDATA, 0); delete pd; }
        return 0;
    }
    return DefWindowProcW(h, m, w, l);
}

static LRESULT CALLBACK ComboProc(HWND h, UINT m, WPARAM w, LPARAM l)
{
    VWComboData* d = ComboData(h);
    switch (m)
    {
    case WM_ERASEBKGND: return 1;
    case WM_PAINT: PaintCombo(h); return 0;
    case WM_LBUTTONDOWN:
        if (d->pop) CloseComboPop(h);
        else OpenComboPop(h);
        return 0;
    case WM_MOUSEMOVE:
        if (d && !d->hot)
        {
            d->hot = true;
            InvalidateRect(h, nullptr, FALSE);
            TRACKMOUSEEVENT tme = { sizeof(tme), TME_LEAVE, h, 0 };
            TrackMouseEvent(&tme);
        }
        return 0;
    case WM_MOUSELEAVE:
        if (d && d->hot) { d->hot = false; InvalidateRect(h, nullptr, FALSE); }
        return 0;
    case WM_KEYDOWN:
        if (!d) break;
        if (w == VK_DOWN || w == VK_UP)
        {
            int i = d->sel + (w == VK_DOWN ? 1 : -1);
            if (i < 0) i = 0;
            if (i >= (int)d->items.size()) i = (int)d->items.size() - 1;
            PickComboIndex(h, i);
            return 0;
        }
        break;
    case CB_ADDSTRING:
    {
        if (!d) break;
        d->items.push_back((const wchar_t*)l);
        if (d->sel < 0) d->sel = 0;
        InvalidateRect(h, nullptr, FALSE);
        return (LRESULT)(d->items.size() - 1);
    }
    case CB_RESETCONTENT:
        if (!d) break;
        d->items.clear();
        d->sel = -1;
        CloseComboPop(h);
        InvalidateRect(h, nullptr, FALSE);
        return 0;
    case CB_SETCURSEL:
        if (!d) break;
        d->sel = (int)w;
        InvalidateRect(h, nullptr, FALSE);
        return 0;
    case CB_GETCURSEL: return d ? d->sel : -1;
    case CB_GETCOUNT: return d ? (LRESULT)d->items.size() : 0;
    case WM_DESTROY:
        if (d) { CloseComboPop(h); SetWindowLongPtrW(h, GWLP_USERDATA, 0); delete d; }
        return 0;
    }
    return DefWindowProcW(h, m, w, l);
}

static HWND MakeCombo(int x, int y, int w, int id)
{
    HWND c = CreateWindowExW(0, kClsVWCombo, L"", WS_CHILD | WS_VISIBLE,
                             x, y, w, 30, g_setWnd, (HMENU)(INT_PTR)id,
                             GetModuleHandleW(nullptr), nullptr);
    VWComboData* d = new VWComboData();
    SetWindowLongPtrW(c, GWLP_USERDATA, (LONG_PTR)d);
    return c;
}

// 每屏列表（两列，自己画）
struct VWListData
{
    std::vector<std::pair<std::wstring, std::wstring>> rows;
    int sel = -1;
    int hot = -1;
};

static VWListData* ListData(HWND h) { return (VWListData*)GetWindowLongPtrW(h, GWLP_USERDATA); }

static void ListClear(HWND h)
{
    VWListData* d = ListData(h);
    if (!d) return;
    d->rows.clear();
    d->sel = -1;
    d->hot = -1;
    InvalidateRect(h, nullptr, TRUE);
}

static void ListAdd(HWND h, const std::wstring& a, const std::wstring& b)
{
    VWListData* d = ListData(h);
    if (!d) return;
    d->rows.push_back({ a, b });
    if (d->sel < 0) d->sel = 0;
    InvalidateRect(h, nullptr, TRUE);
}

static int ListSel(HWND h)
{
    VWListData* d = ListData(h);
    return d ? d->sel : -1;
}

static int ListRowH() { return 28; }

static void PaintList(HWND h)
{
    VWListData* d = ListData(h);
    PAINTSTRUCT ps;
    HDC dc = BeginPaint(h, &ps);
    RECT cr;
    GetClientRect(h, &cr);
    SFillRect(dc, cr, SetSurfCol(GetParent(h), h));
    SFillRound(dc, cr, 10, SetInputCol());
    SStrokeRound(dc, cr, 10, TH().border);
    if (!d) { EndPaint(h, &ps); return; }

    int hdr = 26;
    RECT hr = { cr.left + 1, cr.top + 1, cr.right - 1, cr.top + hdr };
    SFillRound(dc, hr, 9, LGT() ? RGB(238, 240, 246) : RGB(26, 28, 36));
    RECT c1 = { hr.left + 12, hr.top, hr.left + 250, hr.bottom };
    RECT c2 = { hr.left + 258, hr.top, hr.right - 10, hr.bottom };
    SText(dc, L"屏幕", c1, TH().dim, g_setFontB, DT_LEFT | DT_VCENTER | DT_SINGLELINE);
    SText(dc, L"壁纸", c2, TH().dim, g_setFontB, DT_LEFT | DT_VCENTER | DT_SINGLELINE);

    int top = cr.top + hdr;
    for (int i = 0; i < (int)d->rows.size(); ++i)
    {
        RECT r = { cr.left + 1, top + i * ListRowH(), cr.right - 1, top + (i + 1) * ListRowH() };
        if (r.bottom > cr.bottom - 1) break;
        bool sel = (i == d->sel);
        if (sel) SFillRound(dc, r, 6, LGT() ? RGB(232, 235, 245) : RGB(44, 48, 60));
        else if (i == d->hot) SFillRound(dc, r, 6, LGT() ? RGB(242, 243, 248) : RGB(36, 39, 50));
        RECT t1 = { r.left + 12, r.top, r.left + 250, r.bottom };
        RECT t2 = { r.left + 258, r.top, r.right - 10, r.bottom };
        SText(dc, d->rows[i].first.c_str(), t1, TH().ink, g_setFontS, DT_LEFT | DT_VCENTER | DT_SINGLELINE | DT_END_ELLIPSIS);
        SText(dc, d->rows[i].second.c_str(), t2, TH().dim, g_setFontS, DT_LEFT | DT_VCENTER | DT_SINGLELINE | DT_END_ELLIPSIS);
    }
    EndPaint(h, &ps);
}

static LRESULT CALLBACK ListProc(HWND h, UINT m, WPARAM w, LPARAM l)
{
    VWListData* d = ListData(h);
    switch (m)
    {
    case WM_ERASEBKGND: return 1;
    case WM_PAINT: PaintList(h); return 0;
    case WM_LBUTTONDOWN:
        if (!d) break;
        {
            int i = (GET_Y_LPARAM(l) - 27) / ListRowH();
            if (i >= 0 && i < (int)d->rows.size()) { d->sel = i; InvalidateRect(h, nullptr, FALSE); }
        }
        return 0;
    case WM_MOUSEMOVE:
        if (!d) break;
        {
            int i = (GET_Y_LPARAM(l) - 27) / ListRowH();
            if (i >= (int)d->rows.size()) i = -1;
            if (i != d->hot) { d->hot = i; InvalidateRect(h, nullptr, FALSE); }
            TRACKMOUSEEVENT tme = { sizeof(tme), TME_LEAVE, h, 0 };
            TrackMouseEvent(&tme);
        }
        return 0;
    case WM_MOUSELEAVE:
        if (d && d->hot != -1) { d->hot = -1; InvalidateRect(h, nullptr, FALSE); }
        return 0;
    case WM_DESTROY:
        if (d) { SetWindowLongPtrW(h, GWLP_USERDATA, 0); delete d; }
        return 0;
    }
    return DefWindowProcW(h, m, w, l);
}

static HWND MakeList(int x, int y, int w, int h, int id)
{
    HWND c = CreateWindowExW(0, kClsVWList, L"", WS_CHILD | WS_VISIBLE,
                             x, y, w, h, g_setWnd, (HMENU)(INT_PTR)id,
                             GetModuleHandleW(nullptr), nullptr);
    SetWindowLongPtrW(c, GWLP_USERDATA, (LONG_PTR)new VWListData());
    return c;
}

static HWND MakeSlider(int x, int y, int w, int h, int id)
{
    HWND c = CreateWindowExW(0, kClsVWSlider, L"", WS_CHILD | WS_VISIBLE,
                             x, y, w, h, g_setWnd, (HMENU)(INT_PTR)id,
                             GetModuleHandleW(nullptr), nullptr);
    SetWindowLongPtrW(c, GWLP_USERDATA, (LONG_PTR)0);
    return c;
}

static void EnsureSetCtlClasses()
{
    static bool ready = false;
    if (ready) return;
    ready = true;
    HINSTANCE inst = GetModuleHandleW(nullptr);
    auto Reg = [&](const wchar_t* name, WNDPROC proc) {
        WNDCLASSEXW c = {};
        c.cbSize = sizeof(c);
        c.lpfnWndProc = proc;
        c.hInstance = inst;
        c.hCursor = LoadCursorW(nullptr, IDC_ARROW);
        c.hbrBackground = nullptr;
        c.lpszClassName = name;
        RegisterClassExW(&c);
    };
    Reg(kClsVWSlider, SliderProc);
    Reg(kClsVWCombo, ComboProc);
    Reg(kClsVWComboPop, ComboPopProc);
    Reg(kClsVWList, ListProc);
}

static void MakeSetFonts(HFONT base)
{
    LOGFONTW lf = {};
    if (!base || !GetObjectW(base, sizeof(lf), &lf)) return;
    // 注意：本机 "Microsoft YaHei UI" 只有 400 / 700 两种真字重。
    // 以前要 500 / 600，GDI 找不到就自己"双重描边"伪造粗体，
    // 每个字都会多出 1px 的复印影子——也就是滚动时看到的"重影"。
    // 所以这里只用真实字重：标题 700，正文 400。
    if (!g_setFontB)
    {
        LOGFONTW b = lf;
        b.lfWeight = FW_BOLD;
        g_setFontB = CreateFontIndirectW(&b);
    }
    if (!g_setFontS)
    {
        LOGFONTW s = lf;
        s.lfWeight = FW_NORMAL;
        g_setFontS = CreateFontIndirectW(&s);
    }
    if (!g_setFontT)
    {
        LOGFONTW t = lf;
        t.lfWeight = FW_BOLD;
        if (t.lfHeight < 0) t.lfHeight = (LONG)(t.lfHeight * 0.88f);
        g_setFontT = CreateFontIndirectW(&t);
    }
    if (!g_setFontH)
    {
        LOGFONTW n = lf;
        n.lfWeight = FW_NORMAL;
        if (n.lfHeight < 0) n.lfHeight = (LONG)(n.lfHeight * 1.2f + 0.5f);
        g_setFontH = CreateFontIndirectW(&n);
    }
}

// 时长文案：小于 1 分钟按秒，小于 1 小时按分钟，往上按小时/天
static void FormatDur(int sec, wchar_t* b, int cap)
{
    if (sec <= 0) { swprintf(b, cap, L"一直显示（不换）"); return; }
    if (sec < 60)      swprintf(b, cap, L"%d 秒", sec);
    else if (sec < 3600) swprintf(b, cap, L"%d 分钟", sec / 60);
    else if (sec % 86400 == 0) swprintf(b, cap, L"%d 天", sec / 86400);
    else               swprintf(b, cap, L"%d 小时", sec / 3600);
}

// 视频换片时长：几秒到两天
static const int kSec[] = {
    5, 10, 15, 30, 60, 120, 180, 300, 600, 1200, 1800, 2400,
    3600, 7200, 14400, 21600, 28800, 43200, 57600, 64800, 72000, 86400, 172800
};

static int SecIndex(int cur)
{
    const int n = (int)(sizeof(kSec) / sizeof(kSec[0]));
    for (int i = 0; i < n; ++i) if (kSec[i] == cur) return i;
    return 0;
}

static int FillComboSec(HWND cb, int cur)
{
    const int n = (int)(sizeof(kSec) / sizeof(kSec[0]));
    int sel = 0;
    for (int i = 0; i < n; ++i)
    {
        wchar_t b[32];
        FormatDur(kSec[i], b, 32);
        SendMessageW(cb, CB_ADDSTRING, 0, (LPARAM)b);
        if (kSec[i] == cur) sel = i;
    }
    SendMessageW(cb, CB_SETCURSEL, sel, 0);
    return 0;
}

// 图片停留：10 秒起步，最长两天，最后一档是一直显示
static const int kImgSec[] = {
    10, 30, 60, 180, 300, 600, 1200, 1800, 2400,
    3600, 7200, 14400, 21600, 28800, 43200, 57600, 64800, 72000, 86400, 172800, 0
};

static int ImgSecIndex(int cur)
{
    const int n = (int)(sizeof(kImgSec) / sizeof(kImgSec[0]));
    for (int i = 0; i < n; ++i) if (kImgSec[i] == cur) return i;
    return 1;   // 默认 30 秒
}

static void FillComboImg(HWND cb, int cur)
{
    const int n = (int)(sizeof(kImgSec) / sizeof(kImgSec[0]));
    for (int i = 0; i < n; ++i)
    {
        wchar_t b[32];
        FormatDur(kImgSec[i], b, 32);
        SendMessageW(cb, CB_ADDSTRING, 0, (LPARAM)b);
    }
    SendMessageW(cb, CB_SETCURSEL, ImgSecIndex(cur), 0);
}

static void ApplySettingsLive()
{
    SaveCfg();
    g_wp.PushFill(g_cfg.fill);
    g_wp.PushSpeed(g_cfg.speed);
    g_wp.PushLook(g_cfg.look[0], g_cfg.look[1], g_cfg.look[2], g_cfg.look[3]);
    g_wp.PushFps(g_cfg.fpsCap);
    g_wp.PushLoop(g_cfg.durMode != 0);   // 只有"播完就换"才不循环
    g_wp.PushAudio(!g_cfg.mute, g_cfg.volume);
    SetDesktopIconsVisible(!g_cfg.hideIcons);
}

static void RefreshSettingsControls()
{
    if (!g_setWnd) return;
    EnumerateMons();
    auto C = [](int id) { return GetDlgItem(g_setWnd, id); };
    g_setPendDur = -1;          // 重开窗口时按配置重新摆，丢掉上次没确认的选中值
    g_setPendImg = -1;
    SetComboSel(C(ID_SET_DUR), g_cfg.durMode);
    SetComboSel(C(ID_SET_SEC), SecIndex(g_cfg.durSec));
    SetComboSel(C(ID_SET_IMG), ImgSecIndex(g_cfg.imgSec));
    SetComboSel(C(ID_SET_ORDER), g_cfg.orderMode);
    SetComboSel(C(ID_SET_FPS), g_cfg.fpsCap == 0 ? 0 : (g_cfg.fpsCap == 24 ? 1 : g_cfg.fpsCap == 30 ? 2 : g_cfg.fpsCap == 45 ? 3 : 4));
    SetComboSel(C(ID_SET_FILL), g_cfg.fill);
    SetComboSel(C(ID_SET_BOOT), g_cfg.bootDelay == 0 ? 0 : g_cfg.bootDelay == 10 ? 1 : g_cfg.bootDelay == 30 ? 2 : g_cfg.bootDelay == 60 ? 3 : 4);
    SetComboSel(C(ID_SET_THEME), g_cfg.theme);
    {
        int speedSel = 4;   // 默认 1.0x
        if (g_cfg.speed <= 30) speedSel = 0;
        else if (g_cfg.speed <= 60) speedSel = 1;
        else if (g_cfg.speed <= 85) speedSel = 2;
        else if (g_cfg.speed <= 115) speedSel = 3;
        else if (g_cfg.speed <= 140) speedSel = 4;
        else if (g_cfg.speed <= 175) speedSel = 5;
        else speedSel = 6;
        SetComboSel(C(ID_SET_SPEED), speedSel);
    }
    ChkSet(C(ID_SET_STAR), g_cfg.starOnly ? BST_CHECKED : BST_UNCHECKED);
    ChkSet(C(ID_SET_AUTOPAUSE), g_cfg.autoPause ? BST_CHECKED : BST_UNCHECKED);
    ChkSet(C(ID_SET_FULLSLOW), g_cfg.fullSlow ? BST_CHECKED : BST_UNCHECKED);
    ChkSet(C(ID_SET_POWER), g_cfg.powerSave ? BST_CHECKED : BST_UNCHECKED);
    ChkSet(C(ID_SET_NIGHT), g_cfg.nightPause ? BST_CHECKED : BST_UNCHECKED);
    ChkSet(C(ID_SET_LOCK), g_cfg.lockPause ? BST_CHECKED : BST_UNCHECKED);
    ChkSet(C(ID_SET_SLEEP), g_cfg.sleepPause ? BST_CHECKED : BST_UNCHECKED);
    ChkSet(C(ID_SET_AUTOFP), g_cfg.autoFps ? BST_CHECKED : BST_UNCHECKED);
    ChkSet(C(ID_SET_MUTE), g_cfg.mute ? BST_CHECKED : BST_UNCHECKED);
    SendMessageW(C(ID_SET_VOL), TBM_SETPOS, TRUE, g_cfg.volume);
    ChkSet(C(ID_SET_MINTRAY), g_cfg.minToTray ? BST_CHECKED : BST_UNCHECKED);
    ChkSet(C(ID_SET_HIDEICONS), g_cfg.hideIcons ? BST_CHECKED : BST_UNCHECKED);
    ChkSet(C(ID_SET_AUTOSTART), (CfgDword(L"autostart", 0) != 0) ? BST_CHECKED : BST_UNCHECKED);

    for (int i = 0; i < 4; ++i)
        SendMessageW(C(ID_SET_BR + i), TBM_SETPOS, TRUE, g_cfg.look[i] + 50);

    // 目标显示器
    HWND dir = C(ID_SET_DIR);
    SendMessageW(dir, CB_RESETCONTENT, 0, 0);
    SendMessageW(dir, CB_ADDSTRING, 0, (LPARAM)L"所有屏幕（同样一张）");
    for (size_t i = 0; i < g_monName.size(); ++i)
        SendMessageW(dir, CB_ADDSTRING, 0, (LPARAM)g_monName[i].c_str());
    SendMessageW(dir, CB_SETCURSEL, g_cfg.dirIndex < 0 ? 0 : (WPARAM)(g_cfg.dirIndex + 1), 0);
    {
        std::wstring cur = L"所有屏幕（同样一张）";
        if (g_cfg.dirIndex >= 0 && g_cfg.dirIndex < (int)g_monName.size()) cur = g_monName[g_cfg.dirIndex];
        if (HWND row = C(ID_SET_MONROW)) SetWindowTextW(row, cur.c_str());
    }

    // 每屏指定列表
    HWND ml = C(ID_SET_MONLIST);
    ListClear(ml);
    for (size_t i = 0; i < g_mons.size(); ++i)
    {
        std::wstring p = MonPathOf((int)i);
        std::wstring txt = p.empty() ? L"跟随全局" : BaseName(p);
        ListAdd(ml, g_monName[i], txt);
    }
}

static int g_setScroll = 0;      // 当前竖向滚动偏移
static int g_setViewH = 0;       // 可见内容高度
static int g_setContentH = 730;  // 内容总高

// 每个直接子控件的未滚动坐标，滚动只按基准重算，避免来回滚累积偏差
struct SetBasePos { HWND c; int x, y; };
static std::vector<SetBasePos> g_setBase;

static void SnapSetBase(HWND h)
{
    g_setBase.clear();
    for (HWND c = GetWindow(h, GW_CHILD); c; c = GetWindow(c, GW_HWNDNEXT))
    {
        RECT r;
        if (!GetWindowRect(c, &r)) continue;
        POINT p = { r.left, r.top };
        ScreenToClient(h, &p);
        g_setBase.push_back({ c, p.x, p.y });
    }
}

static void SetBaseY(HWND c, int y)
{
    for (auto& b : g_setBase)
        if (b.c == c) { b.y = y; return; }
}

// 按偏移整体摆放子控件，然后整页重画（只补缝的话旧位置的字会留下，来回滚就叠字）
static void ApplySetScroll(HWND h)
{
    for (auto& b : g_setBase)
        SetWindowPos(b.c, nullptr, b.x, b.y - g_setScroll, 0, 0,
                     SWP_NOSIZE | SWP_NOZORDER | SWP_NOACTIVATE);
    RedrawWindow(h, nullptr, nullptr,
                 RDW_INVALIDATE | RDW_ERASE | RDW_ALLCHILDREN | RDW_UPDATENOW);
}

static void SetScrollPosTo(HWND h, int pos)
{
    // 可见高度为 0 时不能拿内容高当上限，否则滚轮能把整页推出窗外
    int maxPos = g_setContentH - g_setViewH;
    if (maxPos < 0) maxPos = 0;
    if (pos < 0) pos = 0;
    if (pos > maxPos) pos = maxPos;
    if (pos != g_setScroll)
    {
        g_setScroll = pos;
        ApplySetScroll(h);
    }
    SetScrollPos(h, SB_VERT, g_setScroll, TRUE);
}

// 可见高度和滚动范围永远按当前窗口尺寸算一遍（窗口自己能不能装下也决定了要不要滚）
static void SyncSetScroll(HWND h)
{
    static bool inSync = false;
    if (inSync) return;

    RECT cr = {};
    GetClientRect(h, &cr);
    g_setViewH = (int)(cr.bottom - cr.top);
    int maxPos = g_setContentH - g_setViewH;
    bool need = maxPos > 0;

    inSync = true;
    // 只有真装不下才挂滚动条；装得下就摘掉，否则滚轮能把整页推出窗外
    LONG_PTR st = GetWindowLongPtrW(h, GWL_STYLE);
    bool has = (st & WS_VSCROLL) != 0;
    if (need != has)
    {
        SetWindowLongPtrW(h, GWL_STYLE, need ? (st | WS_VSCROLL) : (st & ~(LONG_PTR)WS_VSCROLL));
        RECT wr = {};
        GetWindowRect(h, &wr);
        int sw = GetSystemMetrics(SM_CXVSCROLL);
        SetWindowPos(h, nullptr, 0, 0, (wr.right - wr.left) + (need ? sw : -sw), wr.bottom - wr.top,
                     SWP_NOMOVE | SWP_NOZORDER | SWP_NOACTIVATE | SWP_FRAMECHANGED);
        GetClientRect(h, &cr);
        g_setViewH = (int)(cr.bottom - cr.top);
        maxPos = g_setContentH - g_setViewH;
        if (maxPos < 0) maxPos = 0;
    }
    inSync = false;

    SCROLLINFO si = {};
    si.cbSize = sizeof(si);
    si.fMask = SIF_RANGE | SIF_PAGE | SIF_POS;
    si.nMin = 0;
    si.nMax = g_setContentH > 0 ? g_setContentH - 1 : 0;
    si.nPage = (UINT)(g_setViewH > 0 ? g_setViewH : 1);
    si.nPos = g_setScroll > maxPos ? maxPos : (g_setScroll < 0 ? 0 : g_setScroll);
    SetScrollInfo(h, SB_VERT, &si, TRUE);
    if (g_setScroll > maxPos || g_setScroll < 0) SetScrollPosTo(h, si.nPos);
}

// 内容高换算成窗口外框高：标题栏和边框都算进去，别让最后一张卡片被裁掉
static int SetOuterHeight(HWND h, int contentH, int availH)
{
    RECT r = { 0, 0, 760, contentH };
    DWORD style = (DWORD)GetWindowLongPtrW(h, GWL_STYLE) & ~(DWORD)WS_VSCROLL;
    DWORD ex = (DWORD)GetWindowLongPtrW(h, GWL_EXSTYLE);
    AdjustWindowRectEx(&r, style, FALSE, ex);
    int outer = r.bottom - r.top;
    if (availH > 0 && outer > availH - 8) outer = availH - 8;
    if (outer < 260) outer = 260;
    return outer;
}

// 推入式：把"每屏指定"那一堆收进一行里，点开才露出来，窗口高度跟着变
static void SetMonOpen(HWND h, bool open)
{
    g_setMonOpen = open;
    const int ids[5] = { ID_SET_DIR, ID_SET_MONRES, ID_SET_MONLIST, ID_SET_MONPICK, ID_SET_MONCLR };
    for (int i = 0; i < 5; ++i)
        if (HWND c = GetDlgItem(h, ids[i])) ShowWindow(c, open ? SW_SHOW : SW_HIDE);
    if (HWND c = GetDlgItem(h, ID_SET_MONROW)) ShowWindow(c, open ? SW_HIDE : SW_SHOW);
    if (HWND c = GetDlgItem(h, ID_SET_DONE)) SetBaseY(c, open ? 728 : 664);
    // 关于卡片跟着整体下移，窗口再按它算总高（不再硬编码 749）
    const int AY = g_setAboutY ? g_setAboutY : 710;
    const int yOff = open ? 64 : 0;
    if (HWND c = GetDlgItem(h, ID_SET_ABOUT)) SetBaseY(c, AY + yOff);
    RECT wr = {};
    GetWindowRect(h, &wr);
    RECT wa = {};
    SystemParametersInfoW(SPI_GETWORKAREA, 0, &wa, 0);
    int baseH = AY + 174 + 58;
    int hh = baseH + yOff;
    g_setContentH = hh;
    int availH = wa.bottom - wa.top;
    int outer = SetOuterHeight(h, hh, availH);
    // 长高/缩回都重新夹住上下边，避免窗口下半截落到屏幕外面
    int ny = wr.top;
    if (ny + outer > wa.bottom) ny = wa.bottom - outer;
    if (ny < wa.top) ny = wa.top;
    SetWindowPos(h, nullptr, wr.left, ny, wr.right - wr.left, outer, SWP_NOZORDER | SWP_NOACTIVATE);
    SyncSetScroll(h);
    ApplySetScroll(h);
}

// 关于卡片右下角那颗"打开壁纸文件夹"链接的命中矩形（画和点共用同一份）
static RECT AboutLinkRect(const RECT& k)
{
    RECT r = { k.right - 168, k.top + 110, k.right - 18, k.top + 134 };
    return r;
}

// 下一行的「隐私政策与用户协议」链接
static RECT AboutLegalRect(const RECT& k)
{
    RECT r = { k.right - 168, k.top + 136, k.right - 18, k.top + 160 };
    return r;
}

// 在 07_agreement.h 里实现，设置页只读回看
extern void OpenAgreement(HWND owner);

// 「确定」按下后记一条反馈：显示在"完成"左边几秒（相当于 Android 端的 Toast）
static void TipSaved(HWND h, int ctl, const wchar_t* text)
{
    g_setTip = text ? text : L"";
    g_setTipOk = true;
    g_setTipLive = true;
    g_setTipUntil = GetTickCount64() + 4000;
    if (ctl) InvalidateRect(GetDlgItem(h, ctl), nullptr, TRUE);
    InvalidateRect(h, nullptr, FALSE);
    SetTimer(h, kSetTipTimer, 500, nullptr);
}

static LRESULT CALLBACK SettingsProc(HWND h, UINT m, WPARAM w, LPARAM l)
{
    switch (m)
    {
    case WM_TIMER:
        if (w == kSetTipTimer)
        {
            if (g_setTipLive && GetTickCount64() > g_setTipUntil)
            {
                g_setTipLive = false;
                KillTimer(h, kSetTipTimer);
                InvalidateRect(h, nullptr, FALSE);
            }
            return 0;
        }
        break;
    case WM_ERASEBKGND:
    {
        HDC dc = (HDC)w;
        RECT cr;
        GetClientRect(h, &cr);
        SFillRect(dc, cr, SetBgCol());
        return 1;
    }
    case WM_PAINT:
    {
        PAINTSTRUCT ps;
        HDC dc = BeginPaint(h, &ps);
        RECT cr;
        GetClientRect(h, &cr);
        SFillRect(dc, cr, SetBgCol());
        // 整窗就是一张大卡片
        RECT outer = { 10, 8, cr.right - 10, cr.bottom - 6 };
        SFillRound(dc, outer, 18, SetCardCol());
        SStrokeRound(dc, outer, 18, TH().border);
        // 分组框换成内嵌的小面板，标题写在面板上沿
        for (HWND g = GetWindow(h, GW_CHILD); g; g = GetWindow(g, GW_HWNDNEXT))
        {
            if (!IsGroupBoxCtrl(g)) continue;
            RECT k = SetCardRect(h, g);
            COLORREF panel = LGT() ? RGB(247, 248, 252) : RGB(20, 22, 28);
            SFillRound(dc, k, 12, panel);
            SStrokeRound(dc, k, 12, TH().border);
            wchar_t t[128] = {};
            GetWindowTextW(g, t, 128);
            std::wstring title = t;
            while (!title.empty() && title.front() == L' ') title.erase(title.begin());
            while (!title.empty() && title.back() == L' ') title.pop_back();
            RECT tr = { k.left + 16, k.top + 7, k.right - 12, k.top + 26 };
            STextTracked(dc, title.c_str(), tr.left, tr.top + 2,
                         LGT() ? TH().dim : SMix(TH().dim, RGB(255, 255, 255), 34, 100),
                         g_setFontT ? g_setFontT : g_setFontB, 2);
        }
        // 关于卡片的内容（卡片外框和标题已由上面的分组框循环画好）
        if (HWND gb = GetDlgItem(h, ID_SET_ABOUT))
        {
            RECT k = SetCardRect(h, gb);
            int lx = k.left + 18, rx = k.right - 18;
            SText(dc, L"VideoWall 动态壁纸", { lx, k.top + 32, rx - 120, k.top + 62 }, TH().ink, g_setFontH,
                  DT_LEFT | DT_SINGLELINE | DT_NOCLIP);
            std::wstring ver = std::wstring(L"v") + APP_VERSION;
            SText(dc, ver.c_str(), { rx - 140, k.top + 38, rx, k.top + 62 }, TH().dim, g_setFontS,
                  DT_RIGHT | DT_SINGLELINE | DT_NOCLIP);
            SText(dc, L"本地解码的 Windows 动态壁纸：视频、图片都能放上桌面，全程离线，不联网也不上传任何文件。",
                  { lx, k.top + 62, rx, k.top + 86 }, TH().dim, g_setFontS,
                  DT_LEFT | DT_SINGLELINE | DT_END_ELLIPSIS | DT_NOCLIP);
            SText(dc, L"Media Foundation + D3D11 + DirectComposition，内置 FFmpeg 软解兜底。",
                  { lx, k.top + 86, rx, k.top + 110 }, TH().dim, g_setFontS,
                  DT_LEFT | DT_SINGLELINE | DT_END_ELLIPSIS | DT_NOCLIP);
            RECT lk = AboutLinkRect(k);
            std::wstring lib = L"壁纸库：" + g_wallDir;
            SText(dc, lib.c_str(), { lx, k.top + 110, lk.left - 14, k.top + 134 }, TH().dim, g_setFontS,
                  DT_LEFT | DT_SINGLELINE | DT_END_ELLIPSIS | DT_NOCLIP);
            SText(dc, L"打开壁纸文件夹 ›", lk, TH().accent, g_setFontS,
                  DT_RIGHT | DT_VCENTER | DT_SINGLELINE | DT_NOCLIP);
            RECT lg = AboutLegalRect(k);
            SText(dc, L"隐私政策与用户协议", { lx, k.top + 136, lg.left - 14, k.top + 160 }, TH().dim,
                  g_setFontS, DT_LEFT | DT_SINGLELINE | DT_END_ELLIPSIS | DT_NOCLIP);
            SText(dc, L"查看 ›", lg, TH().accent, g_setFontS,
                  DT_RIGHT | DT_VCENTER | DT_SINGLELINE | DT_NOCLIP);
        }
        // 底部一行：平时提示"要按确定"，按下后变成绿色的已保存回执
        if (HWND done = GetDlgItem(h, ID_SET_DONE))
        {
            RECT dr = {};
            GetWindowRect(done, &dr);
            MapWindowPoints(nullptr, h, (POINT*)&dr, 2);
            RECT tr = { 22, dr.top, dr.left - 14, dr.bottom };
            if (g_setTipLive && GetTickCount64() <= g_setTipUntil && !g_setTip.empty())
            {
                SText(dc, (L"✓ " + g_setTip).c_str(), tr,
                      g_setTipOk ? TH().accent : RGB(210, 90, 80), g_setFontS,
                      DT_LEFT | DT_VCENTER | DT_SINGLELINE | DT_END_ELLIPSIS | DT_NOCLIP);
            }
            else
            {
                SText(dc, L"换片时机、图片停留：改完按这一行的「确定」才生效",
                      tr, TH().dim, g_setFontS,
                      DT_LEFT | DT_VCENTER | DT_SINGLELINE | DT_END_ELLIPSIS | DT_NOCLIP);
            }
        }
        EndPaint(h, &ps);
        return 0;
    }
    case WM_DRAWITEM:
    {
        DRAWITEMSTRUCT* di = (DRAWITEMSTRUCT*)l;
        if (!di || di->CtlType != ODT_BUTTON) break;
        HDC dc = di->hDC;
        RECT r = di->rcItem;
        bool press = (di->itemState & ODS_SELECTED) != 0;
        int rad = (r.bottom - r.top) / 2;
        wchar_t txt[128] = {};
        GetWindowTextW(di->hwndItem, txt, 128);
        bool isPush = (di->CtlID == ID_SET_RESET || di->CtlID == ID_SET_MONRES ||
                       di->CtlID == ID_SET_MONPICK || di->CtlID == ID_SET_MONCLR ||
                       di->CtlID == ID_SET_DONE ||
                       di->CtlID == ID_SET_SECOK || di->CtlID == ID_SET_IMGOK);
        if (di->CtlID == ID_SET_DONE)
        {
            SFillRoundGrad(dc, r, rad, TH().accent, TH().accent2);
            RECT tr = r;
            SText(dc, txt, tr, RGB(255, 255, 255), g_setFontS, DT_CENTER | DT_VCENTER | DT_SINGLELINE);
        }
        else if (di->CtlID == ID_SET_MONROW)
        {
            // 推入式行：左边标题在静态文字上，这里只画值 + 箭头，整行像一条可点的胶囊
            SFillRect(dc, r, SetCardCol());
            RECT box = r;
            SFillRound(dc, box, 9, LGT() ? RGB(247, 248, 252) : RGB(20, 22, 28));
            SStrokeRound(dc, box, 9, TH().border);
            RECT tr = { box.left + 14, box.top, box.right - 34, box.bottom };
            SText(dc, txt, tr, TH().ink, g_setFontS, DT_LEFT | DT_VCENTER | DT_SINGLELINE | DT_END_ELLIPSIS);
            // 箭头自己画两笔，字符太挑字体
            int cx = box.right - 18, cy = (box.top + box.bottom) / 2;
            HPEN pn = CreatePen(PS_SOLID, 2, TH().dim);
            HGDIOBJ op = SelectObject(dc, pn);
            if (g_setMonOpen)
            {
                MoveToEx(dc, cx - 4, cy + 1, nullptr);
                LineTo(dc, cx, cy - 3);
                LineTo(dc, cx + 4, cy + 1);
            }
            else
            {
                MoveToEx(dc, cx - 2, cy - 4, nullptr);
                LineTo(dc, cx + 2, cy);
                LineTo(dc, cx - 2, cy + 4);
            }
            SelectObject(dc, op);
            DeleteObject(pn);
        }
        else if (isPush)
        {
            COLORREF fill = SetCardCol();
            if (press) fill = SMix(fill, TH().ink, 1, 10);
            SFillRound(dc, r, 9, fill);
            // 下拉改了还没按「确定」时，按钮描边和字都换成强调色，暗示"这里待确认"
            bool pend = (di->CtlID == ID_SET_SECOK && g_setPendDur >= 0) ||
                        (di->CtlID == ID_SET_IMGOK && g_setPendImg >= 0);
            SStrokeRound(dc, r, 9, pend ? TH().accent : TH().border);
            RECT tr = r;
            SText(dc, txt, tr, pend ? TH().accent : TH().ink, g_setFontS, DT_CENTER | DT_VCENTER | DT_SINGLELINE);
        }
        else
        {
            // 复选框改成 iOS 风格开关：左边文字，右边开关
            SFillRect(dc, r, SetSurfCol(h, di->hwndItem));
            bool on = ChkGet(di->hwndItem) != 0;
            const int tw = 40, th = 22;
            int sx = r.right - tw - 6;
            int sy = r.top + (r.bottom - r.top - th) / 2;
            RECT br = { sx, sy, sx + tw, sy + th };
            if (on) SFillRoundGrad(dc, br, th / 2, TH().accent, TH().accent2);
            else    SFillRound(dc, br, th / 2, LGT() ? RGB(206, 210, 219) : RGB(58, 62, 76));
            int kd = th - 4;
            int kx = on ? (br.right - 2 - kd) : (br.left + 2);
            double kcx = kx + kd / 2.0, kcy = sy + 2 + kd / 2.0;
            AAFillCircle(dc, kcx, kcy + 1.0, kd / 2.0, RGB(0, 0, 0), LGT() ? 40 : 70);
            AAFillCircle(dc, kcx, kcy, kd / 2.0, RGB(255, 255, 255));
            RECT tr = { r.left + 2, r.top, sx - 8, r.bottom };
            SText(dc, txt, tr, TH().ink, g_setFontS, DT_LEFT | DT_VCENTER | DT_SINGLELINE | DT_END_ELLIPSIS);
        }
        if ((di->itemState & ODS_FOCUS) && (isPush || di->CtlID == ID_SET_MONROW))
        {
            RECT fr = r;
            InflateRect(&fr, -2, -2);
            SStrokeRound(dc, fr, 8, TH().accent);
        }
        return TRUE;
    }
    case WM_CTLCOLORSTATIC:
    case WM_CTLCOLORBTN:
    {
        HDC dc = (HDC)w;
        HWND c = (HWND)l;
        SetBkMode(dc, TRANSPARENT);
        COLORREF bg = (c && IsWindowVisible(c)) ? SetSurfCol(h, c) : SetBgCol();
        SetBkColor(dc, bg);
        SetTextColor(dc, TH().ink);
        return (LRESULT)SetBrushCached(bg);
    }
    case WM_CTLCOLOREDIT:
    case WM_CTLCOLORLISTBOX:
    {
        HDC dc = (HDC)w;
        SetBkMode(dc, OPAQUE);
        SetBkColor(dc, SetCardCol());
        SetTextColor(dc, TH().ink);
        return (LRESULT)SetBrushCached(SetCardCol());
    }
    case WM_HSCROLL:
    {
        HWND ctl = (HWND)l;
        int id = GetDlgCtrlID(ctl);
        if (id >= ID_SET_BR && id <= ID_SET_GAM && (HWND)l)
        {
            int pos = (int)SendMessageW(ctl, TBM_GETPOS, 0, 0);
            g_cfg.look[id - ID_SET_BR] = pos - 50;
            ApplySettingsLive();
        }
        else if (id == ID_SET_VOL && (HWND)l)
        {
            g_cfg.volume = (int)SendMessageW(ctl, TBM_GETPOS, 0, 0);
            ApplySettingsLive();
        }
        return 0;
    }
    case WM_LBUTTONUP:
    {
        // 关于卡片右下角的“打开壁纸文件夹”
        POINT p = { GET_X_LPARAM(l), GET_Y_LPARAM(l) };
        if (HWND gb = GetDlgItem(h, ID_SET_ABOUT))
        {
            RECT k = SetCardRect(h, gb);
            RECT lk = AboutLinkRect(k);
            if (PtInRect(&lk, p))
            {
                ShellExecuteW(nullptr, L"open", g_wallDir.c_str(), nullptr, nullptr, SW_SHOWNORMAL);
                return 0;
            }
            RECT lg = AboutLegalRect(k);
            if (PtInRect(&lg, p))
            {
                OpenAgreement(h);
                return 0;
            }
        }
        break;
    }
    case WM_COMMAND:
    {
        int id = LOWORD(w), code = HIWORD(w);
        // 自绘复选框不会自己翻状态，这里代劳
        if (code == BN_CLICKED && (HWND)l)
        {
            HWND b = (HWND)l;
            if ((GetWindowLongPtrW(b, GWL_STYLE) & 0xF) == BS_OWNERDRAW &&
                id != ID_SET_RESET && id != ID_SET_MONRES && id != ID_SET_MONPICK &&
                id != ID_SET_MONCLR && id != ID_SET_DONE && id != ID_SET_MONROW &&
                id != ID_SET_SECOK && id != ID_SET_IMGOK)
            {
                int st = ChkGet(b);
                ChkSet(b, st ? 0 : 1);
            }
        }
        switch (id)
        {
        case ID_SET_DUR:
            if (code == CBN_SELCHANGE)
            {
                g_cfg.durMode = (int)SendMessageW((HWND)l, CB_GETCURSEL, 0, 0);
                ApplySettingsLive();
            }
            break;
        case ID_SET_SEC:
            if (code == CBN_SELCHANGE)
            {
                // 只记下选中的值，等这一行的「确定」再落盘（以前这里用的是另一张短表，
                // 序号对不上，选到 10 分钟以后就全被丢掉，重开又跳回 30 秒）
                int i = (int)SendMessageW((HWND)l, CB_GETCURSEL, 0, 0);
                if (i >= 0 && i < (int)(sizeof(kSec) / sizeof(kSec[0]))) g_setPendDur = kSec[i];
                if (HWND b = GetDlgItem(h, ID_SET_SECOK)) InvalidateRect(b, nullptr, TRUE);
            }
            break;
        case ID_SET_SECOK:
            if (code == BN_CLICKED)
            {
                // 不依赖"有没有改过"：按下就按当前下拉里显示的那一档落盘，
                // 这样即使用户只是重新点一下也有反应
                HWND cb = GetDlgItem(h, ID_SET_SEC);
                int i = cb ? (int)SendMessageW(cb, CB_GETCURSEL, 0, 0) : -1;
                const int n = (int)(sizeof(kSec) / sizeof(kSec[0]));
                if (i >= 0 && i < n)
                {
                    g_cfg.durSec = kSec[i];
                    g_setPendDur = -1;
                    ApplySettingsLive();
                    wchar_t b[32];
                    FormatDur(g_cfg.durSec, b, 32);
                    std::wstring ok = std::wstring(L"已保存：每 ") + b + L"换一条，已生效";
                    TipSaved(h, ID_SET_SECOK, ok.c_str());
                }
            }
            break;
        case ID_SET_IMG:
            if (code == CBN_SELCHANGE)
            {
                int i = (int)SendMessageW((HWND)l, CB_GETCURSEL, 0, 0);
                if (i >= 0 && i < (int)(sizeof(kImgSec) / sizeof(kImgSec[0]))) g_setPendImg = kImgSec[i];
                if (HWND b = GetDlgItem(h, ID_SET_IMGOK)) InvalidateRect(b, nullptr, TRUE);
            }
            break;
        case ID_SET_IMGOK:
            if (code == BN_CLICKED)
            {
                HWND cb = GetDlgItem(h, ID_SET_IMG);
                int i = cb ? (int)SendMessageW(cb, CB_GETCURSEL, 0, 0) : -1;
                const int n = (int)(sizeof(kImgSec) / sizeof(kImgSec[0]));
                if (i >= 0 && i < n)
                {
                    g_cfg.imgSec = kImgSec[i];
                    g_setPendImg = -1;
                    ApplySettingsLive();
                    wchar_t b[32];
                    FormatDur(g_cfg.imgSec, b, 32);
                    std::wstring ok = std::wstring(L"已保存：图片停留 ") + b + L"，已生效";
                    TipSaved(h, ID_SET_IMGOK, ok.c_str());
                }
            }
            break;
        case ID_SET_ORDER:
            if (code == CBN_SELCHANGE)
            {
                g_cfg.orderMode = (int)SendMessageW((HWND)l, CB_GETCURSEL, 0, 0);
                ApplySettingsLive();
            }
            break;
        case ID_SET_SPEED:
            if (code == CBN_SELCHANGE)
            {
                static const int kSp[] = { 25, 50, 75, 100, 125, 150, 200 };
                int i = (int)SendMessageW((HWND)l, CB_GETCURSEL, 0, 0);
                if (i >= 0 && i < 7) g_cfg.speed = kSp[i];
                ApplySettingsLive();
            }
            break;
        case ID_SET_FPS:
            if (code == CBN_SELCHANGE)
            {
                static const int kFps[] = { 0, 24, 30, 45, 60 };
                int i = (int)SendMessageW((HWND)l, CB_GETCURSEL, 0, 0);
                if (i >= 0 && i < 5) g_cfg.fpsCap = kFps[i];
                ApplySettingsLive();
            }
            break;
        case ID_SET_FILL:
            if (code == CBN_SELCHANGE)
            {
                g_cfg.fill = (int)SendMessageW((HWND)l, CB_GETCURSEL, 0, 0);
                ApplySettingsLive();
            }
            break;
        case ID_SET_THEME:
            if (code == CBN_SELCHANGE)
            {
                g_cfg.theme = (int)SendMessageW((HWND)l, CB_GETCURSEL, 0, 0);
                ApplySettingsLive();
                if (HWND main = FindWindowW(L"VideoWallMain", nullptr))
                    InvalidateRect(main, nullptr, TRUE);
            }
            break;
        case ID_SET_BOOT:
            if (code == CBN_SELCHANGE)
            {
                static const int kDelay[] = { 0, 10, 30, 60, 120 };
                int i = (int)SendMessageW((HWND)l, CB_GETCURSEL, 0, 0);
                if (i >= 0 && i < 5) g_cfg.bootDelay = kDelay[i];
                ApplySettingsLive();
            }
            break;
        case ID_SET_DIR:
            if (code == CBN_SELCHANGE)
            {
                int i = (int)SendMessageW((HWND)l, CB_GETCURSEL, 0, 0);
                g_cfg.dirIndex = (i <= 0) ? -1 : (i - 1);
                ApplySettingsLive();
                if (!g_cfg.last.empty()) g_wp.Apply(g_cfg.last, g_cfg);
            }
            break;
        case ID_SET_STAR:
            g_cfg.starOnly = ChkGet(GetDlgItem(h, ID_SET_STAR)) != 0;
            ApplySettingsLive();
            break;
        case ID_SET_AUTOPAUSE:
            g_cfg.autoPause = ChkGet(GetDlgItem(h, ID_SET_AUTOPAUSE)) != 0;
            ApplySettingsLive();
            break;
        case ID_SET_FULLSLOW:
            g_cfg.fullSlow = ChkGet(GetDlgItem(h, ID_SET_FULLSLOW)) != 0;
            ApplySettingsLive();
            break;
        case ID_SET_POWER:
            g_cfg.powerSave = ChkGet(GetDlgItem(h, ID_SET_POWER)) != 0;
            ApplySettingsLive();
            break;
        case ID_SET_NIGHT:
            g_cfg.nightPause = ChkGet(GetDlgItem(h, ID_SET_NIGHT)) != 0;
            ApplySettingsLive();
            break;
        case ID_SET_LOCK:
            g_cfg.lockPause = ChkGet(GetDlgItem(h, ID_SET_LOCK)) != 0;
            ApplySettingsLive();
            break;
        case ID_SET_SLEEP:
            g_cfg.sleepPause = ChkGet(GetDlgItem(h, ID_SET_SLEEP)) != 0;
            ApplySettingsLive();
            break;
        case ID_SET_MUTE:
            g_cfg.mute = ChkGet(GetDlgItem(h, ID_SET_MUTE)) != 0;
            ApplySettingsLive();
            break;
        case ID_SET_AUTOFP:
            g_cfg.autoFps = ChkGet(GetDlgItem(h, ID_SET_AUTOFP)) != 0;
            ApplySettingsLive();
            break;
        case ID_SET_MINTRAY:
            g_cfg.minToTray = ChkGet(GetDlgItem(h, ID_SET_MINTRAY)) != 0;
            ApplySettingsLive();
            break;
        case ID_SET_HIDEICONS:
            g_cfg.hideIcons = ChkGet(GetDlgItem(h, ID_SET_HIDEICONS)) != 0;
            ApplySettingsLive();
            break;
        case ID_SET_AUTOSTART:
        {
            bool on = ChkGet(GetDlgItem(h, ID_SET_AUTOSTART)) != 0;
            CfgSetDword(L"autostart", on ? 1 : 0);
            extern void SetAutoStart(bool);          // 在 06_ui.h 里
            SetAutoStart(on);
            break;
        }
        case ID_SET_RESET:
            for (int i = 0; i < 4; ++i)
            {
                g_cfg.look[i] = 0;
                SendMessageW(GetDlgItem(h, ID_SET_BR + i), TBM_SETPOS, TRUE, 50);
            }
            ApplySettingsLive();
            break;
        case ID_SET_MONRES:
        {
            EnumerateMons();
            for (size_t i = 0; i < g_monPath.size();)
            {
                if (g_monPath[i].first < 0 || g_monPath[i].first >= (int)g_mons.size())
                    g_monPath.erase(g_monPath.begin() + i);
                else ++i;
            }
            if (g_cfg.dirIndex >= (int)g_mons.size()) g_cfg.dirIndex = -1;
            RefreshSettingsControls();
            if (!g_cfg.last.empty()) g_wp.Apply(g_cfg.last, g_cfg);
            LogLine("rescan monitors: %d 屏", (int)g_mons.size());
            break;
        }
        case ID_SET_MONPICK:
        {
            int sel = ListSel(GetDlgItem(h, ID_SET_MONLIST));
            if (sel < 0) { MessageBoxW(h, L"先在列表里选一块屏。", L"VideoWall", MB_ICONINFORMATION); break; }
            // 从壁纸库选一条
            extern bool PickWallpaperFile(HWND owner, std::wstring& out);
            std::wstring picked;
            if (PickWallpaperFile(h, picked))
            {
                std::wstring name = BaseName(picked);
                bool found = false;
                for (auto& p : g_monPath)
                    if (p.first == sel) { p.second = name; found = true; }
                if (!found) g_monPath.push_back({ sel, name });
                ApplySettingsLive();
                RefreshSettingsControls();
                if (!g_cfg.last.empty()) g_wp.Apply(g_cfg.last, g_cfg);
            }
            break;
        }
        case ID_SET_MONCLR:
        {
            int sel = ListSel(GetDlgItem(h, ID_SET_MONLIST));
            for (size_t i = 0; i < g_monPath.size(); ++i)
                if (g_monPath[i].first == sel) { g_monPath.erase(g_monPath.begin() + i); break; }
            ApplySettingsLive();
            RefreshSettingsControls();
            if (!g_cfg.last.empty()) g_wp.Apply(g_cfg.last, g_cfg);
            break;
        }
        case ID_SET_DONE:
            DestroyWindow(h);
            break;
        case ID_SET_MONROW:
            if (code == BN_CLICKED) SetMonOpen(h, !g_setMonOpen);
            break;
        }
        return 0;
    }
    case WM_VSCROLL:
    {
        SCROLLINFO si = {};
        si.fMask = SIF_ALL;
        GetScrollInfo(h, SB_VERT, &si);
        int pos = g_setScroll;
        switch (LOWORD(w))
        {
        case SB_LINEUP:      pos -= 24; break;
        case SB_LINEDOWN:    pos += 24; break;
        case SB_PAGEUP:      pos -= (int)si.nPage; break;
        case SB_PAGEDOWN:    pos += (int)si.nPage; break;
        case SB_THUMBTRACK:
        case SB_THUMBPOSITION: pos = si.nTrackPos; break;
        case SB_TOP:         pos = 0; break;
        case SB_BOTTOM:      pos = g_setContentH; break;
        }
        SetScrollPosTo(h, pos);
        return 0;
    }
    case WM_MOUSEWHEEL:
    {
        // 内容装得下就一点都不给滚：以前这里没判，滚轮能把整页推出窗外
        if (g_setContentH <= g_setViewH) return 0;
        int d = GET_WHEEL_DELTA_WPARAM(w);
        SetScrollPosTo(h, g_setScroll - (d / WHEEL_DELTA) * 48);
        return 0;
    }
    case WM_SIZE:
        SyncSetScroll(h);
        return 0;
    case WM_DISPLAYCHANGE:
        // 插拔显示器时自动重扫，列表和壁纸都跟着变，不用退出重进
        EnumerateMons();
        RefreshSettingsControls();
        if (!g_cfg.last.empty()) g_wp.Apply(g_cfg.last, g_cfg);
        return 0;
    case WM_CLOSE:
        DestroyWindow(h);
        return 0;
    case WM_KEYDOWN:
        if (w == VK_ESCAPE) { DestroyWindow(h); return 0; }
        break;
    case WM_DESTROY:
        g_setWnd = nullptr;
        return 0;
    }
    return DefWindowProcW(h, m, w, l);
}

static void OpenSettings(HWND owner)
{
    if (g_setWnd && IsWindow(g_setWnd))
    {
        ShowWindow(g_setWnd, SW_SHOWNORMAL);
        SetForegroundWindow(g_setWnd);
        return;
    }

    static bool clsReady = false;
    if (!clsReady)
    {
        WNDCLASSEXW wc = {};
        wc.cbSize = sizeof(wc);
        wc.lpfnWndProc = SettingsProc;
        wc.hInstance = GetModuleHandleW(nullptr);
        wc.hCursor = LoadCursorW(nullptr, IDC_ARROW);
        wc.hbrBackground = nullptr;   // 背景自己画，跟着深浅主题走
        wc.lpszClassName = kClsSettings;
        RegisterClassExW(&wc);
        clsReady = true;
    }
    EnsureSetCtlClasses();

    int W = 760, H = 749;
    g_setContentH = H;
    RECT wa = {};
    if (!SystemParametersInfoW(SPI_GETWORKAREA, 0, &wa, 0))
    {
        wa.left = 0; wa.top = 0;
        wa.right = GetSystemMetrics(SM_CXSCREEN);
        wa.bottom = GetSystemMetrics(SM_CYSCREEN);
    }
    int availW = wa.right - wa.left, availH = wa.bottom - wa.top;
    int winW = (W > availW - 8) ? availW - 8 : W;
    int winH = H;
    bool needScroll = false;
    if (winH > availH - 8) { winH = availH - 8; needScroll = true; }
    if (winH < 240) winH = 240;
    int wx = wa.left + (availW - winW) / 2;
    int wy = wa.top + (availH - winH) / 2;
    if (wy < wa.top) wy = wa.top;
    g_setWnd = CreateWindowExW(WS_EX_TOOLWINDOW, kClsSettings, L"VideoWall 设置",
                               WS_OVERLAPPED | WS_CAPTION | WS_SYSMENU | WS_CLIPCHILDREN |
                               (needScroll ? WS_VSCROLL : 0),
                               wx, wy, winW, winH,
                               owner, nullptr, GetModuleHandleW(nullptr), nullptr);
    if (!g_setWnd) return;

    HFONT font = (HFONT)SendMessageW(owner, WM_GETFONT, 0, 0);
    if (!font) font = (HFONT)GetStockObject(DEFAULT_GUI_FONT);
    MakeSetFonts(font);

    // 窗口边框和系统控件一起跟着深浅走
    {
        BOOL dark = LGT() ? FALSE : TRUE;
        ApplyAppThemeMode(!LGT());
        DwmSetWindowAttribute(g_setWnd, 20 /*DWMWA_USE_IMMERSIVE_DARK_MODE*/, &dark, sizeof(dark));
        SetWindowTheme(g_setWnd, LGT() ? L"" : L"DarkMode_Explorer", nullptr);
        // 标题栏颜色也钉死，免得失去焦点时又闪着变成白窗框
        if (!LGT())
        {
            COLORREF cap = SetBgCol();
            COLORREF tx = RGB(238, 241, 248);
            COLORREF bd = RGB(44, 47, 58);
            DwmSetWindowAttribute(g_setWnd, 35 /*CAPTION_COLOR*/, &cap, sizeof(cap));
            DwmSetWindowAttribute(g_setWnd, 36 /*TEXT_COLOR*/, &tx, sizeof(tx));
            DwmSetWindowAttribute(g_setWnd, 34 /*BORDER_COLOR*/, &bd, sizeof(bd));
        }
        else
        {
            COLORREF def = 0xFFFFFFFF;   // DWMWA_COLOR_DEFAULT
            DwmSetWindowAttribute(g_setWnd, 35, &def, sizeof(def));
            DwmSetWindowAttribute(g_setWnd, 36, &def, sizeof(def));
            DwmSetWindowAttribute(g_setWnd, 34, &def, sizeof(def));
        }
    }

    auto Label = [&](const wchar_t* t, int x, int y, int w = 120) {
        HWND c = MkCtl(L"STATIC", t, SS_LEFT, x, y + 4, w, 22, 0);
        SendMessageW(c, WM_SETFONT, (WPARAM)font, TRUE);
        return c;
    };

    int y = 14;
// 轮换播放
    Label(L"换片时机", 20, y);
    { HWND c = MakeCombo(140, y, 220, ID_SET_DUR);
      SendMessageW(c, CB_ADDSTRING, 0, (LPARAM)L"播完就换下一条");
      SendMessageW(c, CB_ADDSTRING, 0, (LPARAM)L"播 N 秒就换");
      SendMessageW(c, CB_ADDSTRING, 0, (LPARAM)L"一直循环这条"); }
    { HWND c = MakeCombo(372, y, 120, ID_SET_SEC);
      FillComboSec(c, g_cfg.durSec); }
    { HWND c = MkCtl(L"BUTTON", L"确定", BS_PUSHBUTTON, 500, y - 1, 58, 26, ID_SET_SECOK);
      SendMessageW(c, WM_SETFONT, (WPARAM)font, TRUE); }
    y += 30;
    Label(L"图片停留", 20, y);
    { HWND c = MakeCombo(140, y, 180, ID_SET_IMG);
      FillComboImg(c, g_cfg.imgSec); }
    { HWND c = MkCtl(L"BUTTON", L"确定", BS_PUSHBUTTON, 328, y - 1, 58, 26, ID_SET_IMGOK);
      SendMessageW(c, WM_SETFONT, (WPARAM)font, TRUE); }
    { HWND c = MkCtl(L"STATIC", L"视频按上一条，图片按这一条", SS_LEFT, 396, y + 4, 260, 22, 0);
      SendMessageW(c, WM_SETFONT, (WPARAM)font, TRUE); }
    y += 30;
    Label(L"换片顺序", 20, y);
    { HWND c = MakeCombo(140, y, 220, ID_SET_ORDER);
      SendMessageW(c, CB_ADDSTRING, 0, (LPARAM)L"顺序播放");
      SendMessageW(c, CB_ADDSTRING, 0, (LPARAM)L"随机播放"); }
    y += 30;
    Label(L"播放速度", 20, y);
    { HWND c = MakeCombo(140, y, 120, ID_SET_SPEED);
      const wchar_t* sp[] = { L"0.25x", L"0.50x", L"0.75x", L"1.00x", L"1.25x", L"1.50x", L"2.00x" };
      for (auto s : sp) SendMessageW(c, CB_ADDSTRING, 0, (LPARAM)s); }
    Label(L"帧率上限", 300, y);
    { HWND c = MakeCombo(400, y, 100, ID_SET_FPS);
      const wchar_t* fp[] = { L"不限", L"24 帧", L"30 帧", L"45 帧", L"60 帧" };
      for (auto s : fp) SendMessageW(c, CB_ADDSTRING, 0, (LPARAM)s); }
    y += 32;

// 画面
    Label(L"填充方式", 20, y);
    { HWND c = MakeCombo(140, y, 220, ID_SET_FILL);
      SendMessageW(c, CB_ADDSTRING, 0, (LPARAM)L"铺满（裁掉边缘）");
      SendMessageW(c, CB_ADDSTRING, 0, (LPARAM)L"适应（留黑边）");
      SendMessageW(c, CB_ADDSTRING, 0, (LPARAM)L"拉伸（拉变形）"); }
    y += 30;
    {
        const wchar_t* names[4] = { L"亮度", L"对比度", L"饱和度", L"伽马" };
        for (int i = 0; i < 4; ++i)
        {
            Label(names[i], 20, y, 70);
            HWND tb = MakeSlider(100, y, 520, 26, ID_SET_BR + i);
            SendMessageW(tb, TBM_SETPOS, TRUE, g_cfg.look[i] + 50);
            y += 26;
        }
        { HWND c = MkCtl(L"BUTTON", L"恢复原片", BS_PUSHBUTTON, 630, y - 104, 105, 24, ID_SET_RESET);
          SendMessageW(c, WM_SETFONT, (WPARAM)font, TRUE); }
    }
    y += 8;

// 播放时机（8 个开关，一行一个）
    const int PA = 250;
    { HWND g = MkCtl(L"BUTTON", L"播放时机", BS_GROUPBOX, 12, y, 350, PA, 0);
      SendMessageW(g, WM_SETFONT, (WPARAM)font, TRUE); }
    struct { int id; const wchar_t* t; } rows[8] = {
        { ID_SET_STAR,     L"只播星标" },
        { ID_SET_AUTOPAUSE, L"全屏应用时暂停" },
        { ID_SET_FULLSLOW, L"全屏时降速而非暂停" },
        { ID_SET_LOCK,     L"锁屏时暂停" },
        { ID_SET_SLEEP,    L"显示器休眠时暂停" },
        { ID_SET_POWER,    L"电池供电时暂停" },
        { ID_SET_NIGHT,    L"夜间 23-7 点暂停" },
        { ID_SET_AUTOFP,   L"高负载自动降到 30 帧" },
    };
    for (int i = 0; i < 8; ++i)
    {
        HWND c = MkCtl(L"BUTTON", rows[i].t, BS_AUTOCHECKBOX, 24, y + 26 + i * 28, 326, 26, rows[i].id);
        SendMessageW(c, WM_SETFONT, (WPARAM)font, TRUE);
    }
    y += PA + 12;

// 右栏：声音 + 系统
    const int RY = y - PA - 12;      // 与"播放时机"同顶
    { HWND g = MkCtl(L"BUTTON", L"声音", BS_GROUPBOX, 378, RY, 350, 124, 0);
      SendMessageW(g, WM_SETFONT, (WPARAM)font, TRUE); }
    { HWND c = MkCtl(L"BUTTON", L"静音（桌面壁纸默认不出声）", BS_AUTOCHECKBOX, 390, RY + 26, 326, 26, ID_SET_MUTE);
      SendMessageW(c, WM_SETFONT, (WPARAM)font, TRUE); }
    Label(L"音量", 390, RY + 58, 60);
    { HWND tb = MakeSlider(450, RY + 54, 240, 26, ID_SET_VOL);
      SendMessageW(tb, TBM_SETPOS, TRUE, g_cfg.volume); }
    { HWND c = MkCtl(L"STATIC", L"取消静音后，声音从默认扬声器放出", SS_LEFT, 390, RY + 86, 300, 22, 0);
      SendMessageW(c, WM_SETFONT, (WPARAM)font, TRUE); }

    const int SY = RY + 136;
    { HWND g = MkCtl(L"BUTTON", L"系统", BS_GROUPBOX, 378, SY, 350, 142, 0);
      SendMessageW(g, WM_SETFONT, (WPARAM)font, TRUE); }
    { HWND c = MkCtl(L"BUTTON", L"关闭窗口时收进托盘", BS_AUTOCHECKBOX, 390, SY + 26, 326, 26, ID_SET_MINTRAY);
      SendMessageW(c, WM_SETFONT, (WPARAM)font, TRUE); }
    { HWND c = MkCtl(L"BUTTON", L"隐藏桌面图标", BS_AUTOCHECKBOX, 390, SY + 54, 326, 26, ID_SET_HIDEICONS);
      SendMessageW(c, WM_SETFONT, (WPARAM)font, TRUE); }
    { HWND c = MkCtl(L"BUTTON", L"开机自动启动", BS_AUTOCHECKBOX, 390, SY + 82, 326, 26, ID_SET_AUTOSTART);
      SendMessageW(c, WM_SETFONT, (WPARAM)font, TRUE); }
    Label(L"开机延迟", 390, SY + 108, 70);
    { HWND c = MakeCombo(466, SY + 106, 110, ID_SET_BOOT);
      SendMessageW(c, CB_ADDSTRING, 0, (LPARAM)L"不延迟");
      SendMessageW(c, CB_ADDSTRING, 0, (LPARAM)L"10 秒");
      SendMessageW(c, CB_ADDSTRING, 0, (LPARAM)L"30 秒");
      SendMessageW(c, CB_ADDSTRING, 0, (LPARAM)L"60 秒");
      SendMessageW(c, CB_ADDSTRING, 0, (LPARAM)L"120 秒");
      SendMessageW(c, WM_SETFONT, (WPARAM)font, TRUE); }
    y = SY + 142 + 18;

// 外观 + 目标屏幕（推入式：平时只露一行）
    Label(L"主题外观", 20, y);
    { HWND c = MakeCombo(140, y, 150, ID_SET_THEME);
      SendMessageW(c, CB_ADDSTRING, 0, (LPARAM)L"星云（紫蓝）");
      SendMessageW(c, CB_ADDSTRING, 0, (LPARAM)L"极光（青绿）");
      SendMessageW(c, CB_ADDSTRING, 0, (LPARAM)L"熔岩（粉橙）");
      SendMessageW(c, CB_ADDSTRING, 0, (LPARAM)L"冰川（冰蓝）"); }
    const int MY = y + 40;
    Label(L"目标屏幕", 20, MY + 4);
    { HWND c = MkCtl(L"BUTTON", L"所有屏幕（同样一张）", BS_PUSHBUTTON, 140, MY, 560, 34, ID_SET_MONROW);
      SendMessageW(c, WM_SETFONT, (WPARAM)font, TRUE); }

    // 展开后才露面的一堆（默认藏起来，窗口高度也跟着收）
    { HWND c = MakeCombo(140, MY, 260, ID_SET_DIR);
      ShowWindow(c, SW_HIDE); }
    { HWND c = MkCtl(L"BUTTON", L"重新检测", BS_PUSHBUTTON, 412, MY - 1, 96, 26, ID_SET_MONRES);
      SendMessageW(c, WM_SETFONT, (WPARAM)font, TRUE);
      ShowWindow(c, SW_HIDE); }
    { HWND c = MakeList(140, MY + 38, 400, 96, ID_SET_MONLIST);
      ShowWindow(c, SW_HIDE); }
    { HWND c = MkCtl(L"BUTTON", L"为选中屏选壁纸", BS_PUSHBUTTON, 570, MY + 38, 130, 26, ID_SET_MONPICK);
      SendMessageW(c, WM_SETFONT, (WPARAM)font, TRUE);
      ShowWindow(c, SW_HIDE); }
    { HWND c = MkCtl(L"BUTTON", L"改回跟随", BS_PUSHBUTTON, 570, MY + 72, 130, 26, ID_SET_MONCLR);
      SendMessageW(c, WM_SETFONT, (WPARAM)font, TRUE);
      ShowWindow(c, SW_HIDE); }

    { HWND c = MkCtl(L"BUTTON", L"完成", BS_DEFPUSHBUTTON, 640, MY + 50, 88, 30, ID_SET_DONE);
      SendMessageW(c, WM_SETFONT, (WPARAM)font, TRUE); }

// 关于（一张只读卡片，文字和链接都在 WM_PAINT / WM_LBUTTONUP 里处理）
    {
        const int AY = MY + 96;
        g_setAboutY = AY;
        HWND g = MkCtl(L"BUTTON", L"关于", BS_GROUPBOX, 12, AY, 736, 174, ID_SET_ABOUT);
        SendMessageW(g, WM_SETFONT, (WPARAM)font, TRUE);
    }
    {
        // 卡片落地后窗口要跟着长高：先按内容算出目标高度，再一次性拉到位
        int wantH = g_setAboutY + 174 + 58;
        if (wantH != H)
        {
            int nh = SetOuterHeight(g_setWnd, wantH, availH);
            // 长高后要重新摆位：按新高度在工作区里居中，并夹住上下边，别让"关于"卡片掉到屏幕外
            int ny = wa.top + (availH - nh) / 2;
            if (ny < wa.top) ny = wa.top;
            if (ny + nh > wa.bottom) ny = wa.bottom - nh;
            if (ny < wa.top) ny = wa.top;
            SetWindowPos(g_setWnd, nullptr, wx, ny, winW, nh,
                         SWP_NOZORDER | SWP_NOACTIVATE);
            H = wantH;
            g_setContentH = wantH;
        }
    }

    // 统一收尾：分组框藏起来（改由 WM_PAINT 画成卡片），按钮改成自绘，控件跟着主题换肤色
    for (HWND c = GetWindow(g_setWnd, GW_CHILD); c; c = GetWindow(c, GW_HWNDNEXT))
    {
        wchar_t cls[64] = {};
        GetClassNameW(c, cls, 64);
        if (IsGroupBoxCtrl(c)) { ShowWindow(c, SW_HIDE); continue; }
        LONG_PTR st = GetWindowLongPtrW(c, GWL_STYLE);
        int id = GetDlgCtrlID(c);
        bool isChk = (st & 0xF) == BS_AUTOCHECKBOX;
        bool isPush = (id == ID_SET_RESET || id == ID_SET_MONRES || id == ID_SET_MONPICK ||
                       id == ID_SET_MONCLR || id == ID_SET_DONE || id == ID_SET_MONROW ||
                       id == ID_SET_SECOK || id == ID_SET_IMGOK);
        if (_wcsicmp(cls, L"Button") == 0 && (isChk || isPush))
        {
            st = (st & ~(LONG_PTR)0xF) | BS_OWNERDRAW;
            SetWindowLongPtrW(c, GWL_STYLE, st);
            InvalidateRect(c, nullptr, TRUE);
        }
        if (_wcsicmp(cls, L"ComboBox") == 0)
            SetWindowTheme(c, LGT() ? L"" : L"DarkMode_CFD", nullptr);
    }

    RefreshSettingsControls();
    // 记下每个控件的基准位置，之后滚动都按它算
    SnapSetBase(g_setWnd);
    // 可见高度按真实客户区算，滚动范围跟着内容走：装得下就没有滚动条、也滚不动
    SyncSetScroll(g_setWnd);
    ApplySetScroll(g_setWnd);
    LogLine("settings window %dx%d avail %dx%d view=%d content=%d", winW, winH, availW, availH,
            g_setViewH, g_setContentH);
    ShowWindow(g_setWnd, SW_SHOWNORMAL);
    UpdateWindow(g_setWnd);
}


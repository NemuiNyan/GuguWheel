#include "../setup.h"
#include "launcher_window.h"

#include <windowsx.h>
#include <objidl.h>
#include <gdiplus.h>
#include <dwmapi.h>

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <vector>

#pragma comment(lib, "gdiplus.lib")
#pragma comment(lib, "dwmapi.lib")

namespace gugu {

namespace {
inline void RenderDbg(const wchar_t*,...){}
double QpcSeconds() {
    static long long freq = 0;
    if (freq == 0) { LARGE_INTEGER li; QueryPerformanceFrequency(&li); freq = li.QuadPart; }
    LARGE_INTEGER li; QueryPerformanceCounter(&li);
    return (double)li.QuadPart / (double)freq;
}


float SmoothStep(float t) {
    if (t < 0.f) t = 0.f;
    if (t > 1.f) t = 1.f;
    return (3.0f - (t + t)) * t * t;
}


float HalfLifeStep(float v, float target, float dt, float halflife) {
    if (halflife <= 0.0001f) return target;
    return target + (v - target) * powf(0.5f, dt / halflife);
}



ULONG_PTR g_gdipToken = 0;

void GdipInitOnce() {
    if (g_gdipToken != 0) return;
    Gdiplus::GdiplusStartupInput input;
    Gdiplus::GdiplusStartup(&g_gdipToken, &input, nullptr);
}

Gdiplus::Bitmap* g_bg = nullptr;

Gdiplus::Bitmap* GetBgBitmap() {
    if (g_bg != nullptr) return g_bg;
    HRSRC res = FindResourceW(nullptr, MAKEINTRESOURCEW(205), RT_RCDATA);
    if (res == nullptr) return nullptr;
    HGLOBAL hg = LoadResource(nullptr, res);
    const void* data = LockResource(hg);
    const DWORD size = SizeofResource(nullptr, res);
    if (hg == nullptr || data == nullptr || size == 0) return nullptr;
    HGLOBAL copy = GlobalAlloc(GMEM_MOVEABLE, size);
    if (copy == nullptr) return nullptr;
    void* p = GlobalLock(copy);
    memcpy(p, data, size);
    GlobalUnlock(copy);
    IStream* stream = nullptr;
    if (CreateStreamOnHGlobal(copy, TRUE, &stream) != S_OK) {
        GlobalFree(copy);
        return nullptr;
    }
    auto* original = Gdiplus::Bitmap::FromStream(stream);
    if(original){g_bg=original->Clone(0,0,(int)original->GetWidth(),(int)original->GetHeight(),PixelFormat32bppPARGB);delete original;}
    stream->Release();
    if (g_bg && g_bg->GetLastStatus() != Gdiplus::Ok) {
        delete g_bg;
        g_bg = nullptr;
    }
    return g_bg;
}


Gdiplus::Bitmap* g_bg_scaled = nullptr;
int g_bg_scaled_w = 0, g_bg_scaled_h = 0;

Gdiplus::Bitmap* GetBgScaled(int w, int h) {
    if (g_bg_scaled != nullptr && g_bg_scaled_w == w && g_bg_scaled_h == h)
        return g_bg_scaled;
    if (g_bg_scaled != nullptr) { delete g_bg_scaled; g_bg_scaled = nullptr; }
    Gdiplus::Bitmap* bg = GetBgBitmap();
    if (bg == nullptr) return nullptr;
    g_bg_scaled = new Gdiplus::Bitmap((UINT)w, (UINT)h, PixelFormat32bppPARGB);
    if (g_bg_scaled->GetLastStatus() != Gdiplus::Ok) {
        delete g_bg_scaled; g_bg_scaled = nullptr;
        return nullptr;
    }
    {
        Gdiplus::Graphics g(g_bg_scaled);
        g.SetInterpolationMode(Gdiplus::InterpolationModeHighQualityBicubic);
        g.SetPixelOffsetMode(Gdiplus::PixelOffsetModeHalf);
        g.DrawImage(bg, Gdiplus::RectF(0, 0, (Gdiplus::REAL)w, (Gdiplus::REAL)h), 0, 0,
                    (Gdiplus::REAL)bg->GetWidth(), (Gdiplus::REAL)bg->GetHeight(),
                    Gdiplus::UnitPixel);
    }
    g_bg_scaled_w = w;
    g_bg_scaled_h = h;
    return g_bg_scaled;
}

bool GetPngClsid(CLSID* clsid) {
    UINT n = 0, size = 0;
    Gdiplus::GetImageEncodersSize(&n, &size);
    if (size == 0) return false;
    std::vector<BYTE> buf(size);
    auto* info = reinterpret_cast<Gdiplus::ImageCodecInfo*>(buf.data());
    Gdiplus::GetImageEncoders(n, size, info);
    for (UINT i = 0; i < n; ++i) {
        if (wcscmp(info[i].MimeType, L"image/png") == 0) {
            *clsid = info[i].Clsid;
            return true;
        }
    }
    return false;
}

bool SavePargbPng(const void* bits, int w, int h, const wchar_t* path) {
    if (bits == nullptr || w <= 0 || h <= 0) return false;
    Gdiplus::Bitmap bmp((UINT)w, (UINT)h, (UINT)(w * 4), PixelFormat32bppPARGB,
                        (BYTE*)bits);
    if (bmp.GetLastStatus() != Gdiplus::Ok) return false;
    CLSID png;
    if (!GetPngClsid(&png)) return false;
    return bmp.Save(path, &png, nullptr) == Gdiplus::Ok;
}



void AddRoundRect(Gdiplus::GraphicsPath* path, float x, float y, float w, float h,
                  float r) {
    const float d = r * 2.0f;
    path->AddArc(x, y, d, d, 180.0f, 90.0f);
    path->AddArc(x + w - d, y, d, d, 270.0f, 90.0f);
    path->AddArc(x + w - d, y + h - d, d, d, 0.0f, 90.0f);
    path->AddArc(x, y + h - d, d, d, 90.0f, 90.0f);
    path->CloseFigure();
}







bool InCloseBox(float x,float y){return x>=1344&&x<=1412&&y>=124&&y<=192;}
HANDLE CreateFrameTimer() {
    HANDLE timer = CreateWaitableTimerExW(nullptr, nullptr,
                                          CREATE_WAITABLE_TIMER_HIGH_RESOLUTION,
                                          0x1F0003 /* TIMER_ALL_ACCESS */);
    if (timer == nullptr || timer == INVALID_HANDLE_VALUE) {
        timer = CreateWaitableTimerExW(nullptr, nullptr, 0, 0x1F0003);
    }
    if (timer == nullptr || timer == INVALID_HANDLE_VALUE) return nullptr;
    LARGE_INTEGER due;
    due.QuadPart = -160000;  // 首帧 16ms 后;周期 16ms(60fps)
    if (!SetWaitableTimer(timer, &due, 16, nullptr, nullptr, FALSE)) {
        CloseHandle(timer);
        return nullptr;
    }
    return timer;
}


void DwmFlushIfCheap(double render_ms) {
    static int enabled = -1;          // -1 未知 / 0 否 / 1 是
    if (enabled < 0) {
        BOOL on = FALSE;
        enabled = (DwmIsCompositionEnabled(&on) == S_OK && on) ? 1 : 0;
    }
    if (enabled == 1 && render_ms < 8.0) DwmFlush();
}

}  // namespace



int LauncherWindow::HitTest(float x, float y) {
    if(InCloseBox(x,y))return 4;
    if(int h=app::extra(x,y))return h;
    if(app::singleButton()&& (x<561||x>975)) return 0;
    for (int i = 0; i < 3; ++i) {
        const ButtonRect& r = kButtons[i];
        if (x >= r.x && x < r.x + r.w && y >= r.y && y < r.y + r.h) {
            const float left = r.x + kBtnRadius;
            const float right = r.x + r.w - kBtnRadius;
            const float top = r.y + kBtnRadius;
            const float bottom = r.y + r.h - kBtnRadius;
            const float cx = std::min(std::max(x, left), right);
            const float cy = std::min(std::max(y, top), bottom);
            const float dx = x - cx, dy = y - cy;
            if (dx * dx + dy * dy <= kBtnRadiusSq) return i + 1;
        }
    }
    return 0;
}



bool LauncherWindow::AdvanceAnimations(double now_s) {
    if (last_frame_s_ < 0.0) last_frame_s_ = now_s;
    float dt = (float)(now_s - last_frame_s_);
    if (dt < 0.f) dt = 0.f;
    if (dt > 0.25f) dt = 0.25f;   // 挂起/断点恢复钳位
    last_frame_s_ = now_s;

    bool moving = false;

    for (int i = 0; i < 4; ++i) {
        const float target = (hover_ == i + 1) ? 1.f : 0.f;
        hov_a_[i] = HalfLifeStep(hov_a_[i], target, dt, kHoverHalfLife);
        if (std::fabs(hov_a_[i] - target) > 0.002f) moving = true;
        else hov_a_[i] = target;
    }

    for (int i = 0; i < 3; ++i) {
        const float target = (press_ == i + 1) ? 1.f : 0.f;
        prs_a_[i] = HalfLifeStep(prs_a_[i], target, dt, kPressHalfLife);
        if (std::fabs(prs_a_[i] - target) > 0.002f) moving = true;
        else prs_a_[i] = target;
    }



    if (status_t0_ >= 0.0 && (now_s - status_t0_) < (double)kStatusFadeSec) moving = true;
    return moving;
}

FrameAnim LauncherWindow::CurrentAnim() const {
    FrameAnim a;
    for (int i = 0; i < 3; ++i) { a.hover[i] = hov_a_[i]; a.press[i] = prs_a_[i]; }
    a.close = hov_a_[3];
    a.glow_x = glow_x_a_;
    if (status_t0_ >= 0.0) {
        const float t = (float)((QpcSeconds() - status_t0_) / (double)kStatusFadeSec);
        a.status_fade = (t >= 1.f) ? 1.f : SmoothStep(t);
    } else {
        a.status_fade = 1.f;
    }
    return a;
}



} // namespace gugu
#include "view.inl"
void LauncherWindow::DrawComposition(Gdiplus::Graphics* g, float scale,
                                     const FrameAnim& anim,
                                     const std::wstring& status,
                                     const std::wstring& status_prev) {
    g->SetSmoothingMode(Gdiplus::SmoothingModeAntiAlias);
    g->SetInterpolationMode(Gdiplus::InterpolationModeHighQualityBicubic);
    g->SetPixelOffsetMode(Gdiplus::PixelOffsetModeHalf);
    g->ScaleTransform(scale, scale);


    const int cw = (int)std::lround(kDesignW * scale);
    const int ch = (int)std::lround(kDesignH * scale);
    Gdiplus::Bitmap* bg_scaled = (scale == 1.0f) ? nullptr : GetBgScaled(cw, ch);
    if (bg_scaled != nullptr) {
        g->DrawImage(bg_scaled, Gdiplus::RectF(0, 0, kDesignW, kDesignH), 0, 0,
                     (Gdiplus::REAL)bg_scaled->GetWidth(),
                     (Gdiplus::REAL)bg_scaled->GetHeight(), Gdiplus::UnitPixel);
    } else {
        Gdiplus::Bitmap* bg = GetBgBitmap();
        if (bg != nullptr) {
            g->DrawImage(bg, Gdiplus::RectF(0, 0, kDesignW, kDesignH), 0, 0,
                         (Gdiplus::REAL)bg->GetWidth(), (Gdiplus::REAL)bg->GetHeight(),
                         Gdiplus::UnitPixel);
        }
    }

    PaintPage(g,anim);
}

bool LauncherWindow::RenderShot(const std::wstring& out_png,
                                const std::wstring& status, int hover, int press,
                                float mouse_x) {
    GdipInitOnce();
    Gdiplus::Bitmap bmp((UINT)kDesignW, (UINT)kDesignH, PixelFormat32bppPARGB);
    if (bmp.GetLastStatus() != Gdiplus::Ok) return false;
    FrameAnim anim;   // 静态单帧:终态量(hover/press 二值 → 0/1)
    for (int i = 0; i < 3; ++i) {
        anim.hover[i] = (hover == i + 1) ? 1.f : 0.f;
        anim.press[i] = (press == i + 1) ? 1.f : 0.f;
    }
    anim.close = (hover == 4) ? 1.f : 0.f;
    anim.glow_x = mouse_x;
    anim.status_fade = 1.f;
    {
        Gdiplus::Graphics g(&bmp);
        LauncherWindow::DrawComposition(&g, 1.0f, anim, status, L"");
    }
    CLSID png;
    if (!GetPngClsid(&png)) return false;
    return bmp.Save(out_png.c_str(), &png, nullptr) == Gdiplus::Ok;
}

LauncherWindow::LauncherWindow() { GdipInitOnce(); }
LauncherWindow::~LauncherWindow() {
    if (g_bg != nullptr) { delete g_bg; g_bg = nullptr; }
    if (g_bg_scaled != nullptr) { delete g_bg_scaled; g_bg_scaled = nullptr; }
    g_bg_scaled_w = g_bg_scaled_h = 0;
}

void LauncherWindow::SetStatus(const std::wstring& text) {
    {
        std::lock_guard<std::mutex> lock(status_mu_);
        status_ = text;
    }
    if (hwnd_ != nullptr) PostMessageW(hwnd_, kMsgStatus, 0, 0);
}

void LauncherWindow::NotifyFlowDone() {
    if (hwnd_ != nullptr) PostMessageW(hwnd_, kMsgFlowDone, 0, 0);
}

void LauncherWindow::RequestClose(int exit_code) {
    if (hwnd_ != nullptr) PostMessageW(hwnd_, kMsgAutoExit, (WPARAM)exit_code, 0);
}




void LauncherWindow::CreateMainWindow() {
    WNDCLASSEXW wc{};
    wc.cbSize = sizeof(wc);
    wc.style = CS_HREDRAW | CS_VREDRAW;
    wc.lpfnWndProc = &LauncherWindow::WndProc;
    wc.hInstance = GetModuleHandleW(nullptr);
    wc.hIcon = LoadIconW(wc.hInstance, MAKEINTRESOURCEW(101));
    wc.hCursor = LoadCursorW(nullptr, IDC_ARROW);
    wc.hbrBackground = nullptr;
    wc.lpszClassName = L"GuguWheel.Home";
    RegisterClassExW(&wc);

    HMONITOR mon = MonitorFromWindow(GetForegroundWindow(), MONITOR_DEFAULTTOPRIMARY);
    MONITORINFO mi{};
    mi.cbSize = sizeof(mi);
    GetMonitorInfoW(mon, &mi);
    const int mon_w = mi.rcMonitor.right - mi.rcMonitor.left;
    int w = (int)std::lround(mon_w * 0.40);
    w = std::min({std::clamp(w,900,1152),int(mi.rcWork.right-mi.rcWork.left),int((mi.rcWork.bottom-mi.rcWork.top)*1.48)});
    int h = (int)std::lround(w * (kDesignH / kDesignW));
    const int x = mi.rcWork.left + ((mi.rcWork.right - mi.rcWork.left) - w) / 2;
    const int y = mi.rcWork.top + ((mi.rcWork.bottom - mi.rcWork.top) - h) / 2;
    win_w_ = w;
    win_h_ = h;
    scale_ = w / kDesignW;

    hwnd_ = CreateWindowExW(WS_EX_LAYERED | WS_EX_APPWINDOW,
                            L"GuguWheel.Home", L"GuguWheel", WS_POPUP,
                            x, y, w, h, nullptr, nullptr, wc.hInstance, this);
    if (hwnd_ != nullptr) {


        SetTimer(hwnd_, 1, 200, nullptr);
        ShowWindow(hwnd_, SW_SHOW);
        SetForegroundWindow(hwnd_);
    }
}



void LauncherWindow::RenderToLayered() {
    if (hwnd_ == nullptr) return;
    const double t_begin = QpcSeconds();
    const FrameAnim anim = CurrentAnim();
    const bool dbg=false;
    if (dbg) {
        RenderDbg(L"[render] begin %dx%d scale=%.3f hover=%d press=%d "
                  L"hov_a=%.2f/%.2f/%.2f status=%s",
                  win_w_, win_h_, scale_, hover_, press_,
                  anim.hover[0], anim.hover[1], anim.hover[2], status_to_.c_str());
    }


    HDC screen = GetDC(nullptr);
    HDC mem = CreateCompatibleDC(screen);
    BITMAPINFO bmi{};
    bmi.bmiHeader.biSize = sizeof(BITMAPINFOHEADER);
    bmi.bmiHeader.biWidth = win_w_;
    bmi.bmiHeader.biHeight = -win_h_;   // top-down
    bmi.bmiHeader.biPlanes = 1;
    bmi.bmiHeader.biBitCount = 32;
    bmi.bmiHeader.biCompression = BI_RGB;
    void* bits = nullptr;
    HBITMAP dib = CreateDIBSection(screen, &bmi, DIB_RGB_COLORS, &bits, nullptr, 0);
    if (dib == nullptr || bits == nullptr) {
        if (dbg) RenderDbg(L"[render] CreateDIBSection failed err=%lu", GetLastError());
        if (mem) DeleteDC(mem);
        ReleaseDC(nullptr, screen);
        return;
    }
    HGDIOBJ old = SelectObject(mem, dib);
    {
        Gdiplus::Bitmap surface(win_w_,win_h_,win_w_*4,PixelFormat32bppPARGB,(BYTE*)bits);
        Gdiplus::Graphics g(&surface);
        g.Clear(Gdiplus::Color(0,0,0,0));
        DrawComposition(&g, scale_, anim, status_to_, status_from_);
        g.Flush();
    }

    if (!dump_path_.empty()) {
        SavePargbPng(bits, win_w_, win_h_, dump_path_.c_str());
        dump_path_.clear();
    }
    if (dbg) {
        const uint32_t* px = static_cast<const uint32_t*>(bits);
        RenderDbg(L"[render] dib center=0x%08x q=0x%08x", px[(win_h_ / 2) * win_w_ + win_w_ / 2],
                  px[(win_h_ / 4) * win_w_ + win_w_ / 4]);
    }
    POINT pt_src{ 0, 0 }, pt_dst{ 0, 0 };
    SIZE size{ win_w_, win_h_ };
    RECT wr{};
    GetWindowRect(hwnd_, &wr);
    pt_dst.x = wr.left;
    pt_dst.y = wr.top;
    BLENDFUNCTION blend{};
    blend.BlendOp = AC_SRC_OVER;
    blend.SourceConstantAlpha = 0xFF;
    blend.AlphaFormat = AC_SRC_ALPHA;
    BOOL ok = UpdateLayeredWindow(hwnd_, screen, &pt_dst, &size, mem, &pt_src, 0,
                                  &blend, ULW_ALPHA);
    if (dbg) RenderDbg(L"[render] UpdateLayeredWindow ok=%d err=%lu", ok, GetLastError());
    SelectObject(mem, old);
    DeleteObject(dib);
    DeleteDC(mem);
    ReleaseDC(nullptr, screen);

    const double render_ms = (QpcSeconds() - t_begin) * 1000.0;
    if (dbg) RenderDbg(L"[render] cost=%.2fms", render_ms);
    last_render_ms_ = render_ms;
}

void LauncherWindow::SaveFrame(const wchar_t* path) {
    dump_path_ = path;
    RenderToLayered();
}

LRESULT CALLBACK LauncherWindow::WndProc(HWND hwnd, UINT msg, WPARAM wp, LPARAM lp) {
    LauncherWindow* self = nullptr;
    if (msg == WM_NCCREATE) {
        auto* cs = reinterpret_cast<CREATESTRUCTW*>(lp);
        self = static_cast<LauncherWindow*>(cs->lpCreateParams);
        SetWindowLongPtrW(hwnd, GWLP_USERDATA, (LONG_PTR)self);
    } else {
        self = reinterpret_cast<LauncherWindow*>(GetWindowLongPtrW(hwnd, GWLP_USERDATA));
    }
    if (self != nullptr) {
        self->hwnd_ = hwnd;
        return self->HandleMessage(msg, wp, lp);
    }
    return DefWindowProcW(hwnd, msg, wp, lp);
}

LRESULT LauncherWindow::HandleMessage(UINT msg, WPARAM wp, LPARAM lp) {
    switch (msg) {
    case WM_NCHITTEST: {

        POINT pt{ GET_X_LPARAM(lp), GET_Y_LPARAM(lp) };
        ScreenToClient(hwnd_, &pt);
        const float dx = pt.x / scale_, dy = pt.y / scale_;
        return HTCLIENT;
    }
    case WM_SETCURSOR: {
        if (LOWORD(lp) == HTCLIENT && hover_ != 0) {
            SetCursor(LoadCursorW(nullptr, IDC_HAND));
            return TRUE;
        }
        break;
    }
    case WM_MOUSEMOVE: {
        const float dx = GET_X_LPARAM(lp) / scale_;
        const float dy = GET_Y_LPARAM(lp) / scale_;
        mouse_x_ = dx;
        int hit = HitTest(dx, dy);
        if (hit == 0 && InCloseBox(dx, dy)) hit = 4;  // 4 = 关闭热区




        const bool overlay_visible =
            hov_a_[0] > 0.002f || hov_a_[1] > 0.002f || hov_a_[2] > 0.002f ||
            hov_a_[3] > 0.002f || prs_a_[0] > 0.002f || prs_a_[1] > 0.002f ||
            prs_a_[2] > 0.002f;
        if (hit != hover_ || (hit != 0 && overlay_visible)) dirty_ = true;
        app::hover=hover_ = hit;
        if (!tracking_) {
            TRACKMOUSEEVENT tme{};
            tme.cbSize = sizeof(tme);
            tme.dwFlags = TME_LEAVE;
            tme.hwndTrack = hwnd_;
            if (TrackMouseEvent(&tme)) tracking_ = true;
        }
        if (dragging_) {
            POINT cur{ GET_X_LPARAM(lp), GET_Y_LPARAM(lp) };
            ClientToScreen(hwnd_, &cur);
            const int nx = win_start_.x + (cur.x - drag_start_.x);
            const int ny = win_start_.y + (cur.y - drag_start_.y);
            SetWindowPos(hwnd_, HWND_TOP, nx, ny, 0, 0,
                         SWP_NOSIZE | SWP_NOACTIVATE);
            dirty_ = true;
        }
        return 0;
    }
    case WM_MOUSELEAVE: {
        app::hover=0;tracking_ = false;
        hover_ = 0;
        dirty_ = true;
        return 0;
    }
    case WM_LBUTTONDOWN: {
        const float dx = GET_X_LPARAM(lp) / scale_;
        const float dy = GET_Y_LPARAM(lp) / scale_;
        press_ = HitTest(dx, dy);
        SetCapture(hwnd_);
        if (press_ == 0 && !InCloseBox(dx, dy)) {
            dragging_ = true;
            drag_start_.x = GET_X_LPARAM(lp);
            drag_start_.y = GET_Y_LPARAM(lp);
            ClientToScreen(hwnd_, &drag_start_);
            RECT wr{};
            GetWindowRect(hwnd_, &wr);
            win_start_.x = wr.left;
            win_start_.y = wr.top;
        }
        dirty_ = true;
        return 0;
    }
    case WM_LBUTTONUP: {
        const float dx = GET_X_LPARAM(lp) / scale_;
        const float dy = GET_Y_LPARAM(lp) / scale_;
        const int hit = HitTest(dx, dy);
        const int pressed = press_;
        press_ = 0;
        dragging_ = false;
        if (GetCapture() == hwnd_) ReleaseCapture();
        dirty_ = true;
        if (pressed && pressed==hit && !busy_) {
            busy_=true;app::click(hwnd_,pressed);busy_=false;
        }
        return 0;
    }
    case WM_MOUSEWHEEL:
        if(app::page==app::Licenses){
            app::scroll=std::clamp(app::scroll+(GET_WHEEL_DELTA_WPARAM(wp)>0?-3:3),0,std::max(0,int(app::lines.size())-10));dirty_=true;
        }
        if(app::page==app::Paths){
            app::cursor=std::clamp(app::cursor+(GET_WHEEL_DELTA_WPARAM(wp)>0?-1:1),0,std::max(0,int(app::roots.size())-4));
            dirty_=true;
        }
        return 0;
    case WM_KEYDOWN:
        if(app::page==app::Keys&&wp!=VK_ESCAPE&&!busy_){app::capture(wp);dirty_=true;return 0;}
        if(wp==VK_ESCAPE&&!busy_){app::click(hwnd_,4);dirty_=true;}
        return 0;
    case WM_CLOSE:
        if(!busy_)DestroyWindow(hwnd_);
        return 0;
    case WM_TIMER:
        if(wp==1 && app::waiting && !busy_){
            busy_=true;
            try{app::poll(hwnd_);}catch(...){app::waiting=false;app::note=L"请手动退出游戏后重试";}
            busy_=false;dirty_=true;
        }
        return 0;
    case WM_PAINT: {
        PAINTSTRUCT ps;
        BeginPaint(hwnd_, &ps);
        EndPaint(hwnd_, &ps);
        dirty_ = true;
        return 0;
    }
    case WM_ERASEBKGND:
        return 1;
    case kMsgStatus: {

        std::wstring s;
        {
            std::lock_guard<std::mutex> lock(status_mu_);
            s = status_;
        }
        if (s != status_to_) {
            status_from_ = status_to_;
            status_to_ = s;
            status_t0_ = QpcSeconds();
            if (status_from_.empty()) status_t0_ = QpcSeconds();  // 首条 = 纯淡入
        }
        dirty_ = true;
        return 0;
    }
    case kMsgFlowDone:
        busy_ = false;
        dirty_ = true;
        return 0;
    case kMsgAutoExit:

        result_.exit_code = (int)wp;
        DestroyWindow(hwnd_);
        return 0;
    case WM_DESTROY:
        hwnd_ = nullptr;
        PostQuitMessage(0);
        return 0;
    }
    return DefWindowProcW(hwnd_, msg, wp, lp);
}






LaunchWindowResult LauncherWindow::Run(ActionFn on_fix, ActionFn on_launch,
                                       ActionFn on_tutorial) {
    on_fix_ = std::move(on_fix);
    on_launch_ = std::move(on_launch);
    on_tutorial_ = std::move(on_tutorial);
    result_ = LaunchWindowResult{};

    CreateMainWindow();
    if (hwnd_ == nullptr) return result_;
    {   // 预 Run 期间的 SetStatus(hwnd 尚未建立)在此同步,避免首屏丢状态行
        std::lock_guard<std::mutex> lock(status_mu_);
        status_to_ = status_;
    }
    status_t0_ = -1.0;
    RenderToLayered();

    frame_timer_ = CreateFrameTimer();
    if (frame_timer_ == nullptr) {

        SetTimer(hwnd_, 2, (UINT)kFrameMs, nullptr);
    }

    bool quit = false;
    while (!quit) {
        MSG msg;
        while (PeekMessageW(&msg, nullptr, 0, 0, PM_REMOVE)) {
            if (msg.message == WM_QUIT) { quit = true; break; }
            TranslateMessage(&msg);
            DispatchMessageW(&msg);
        }
        if (quit) break;

        const double now = QpcSeconds();
        const bool animating = AdvanceAnimations(now);
        if (animating || dirty_) {
            RenderToLayered();
            dirty_ = false;
            if (animating) DwmFlushIfCheap(last_render_ms_);
        }

        if (frame_timer_ != nullptr) {
            HANDLE waits[1] = { frame_timer_ };
            MsgWaitForMultipleObjects(1, waits, FALSE, 250, QS_ALLINPUT);
        } else {
            MsgWaitForMultipleObjects(0, nullptr, FALSE, (DWORD)kFrameMs, QS_ALLINPUT);
        }
    }

    if (frame_timer_ != nullptr) {
        CancelWaitableTimer(frame_timer_);
        CloseHandle(frame_timer_);
        frame_timer_ = nullptr;
    }
    return result_;
}





} // namespace gugu
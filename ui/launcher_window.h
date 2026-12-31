// ============================================================================
// launcher_window.h —— 原版主界面复刻(WS_POPUP + LAYERED + TOPMOST)
//
// 【取证】docs\launcher_reverse.md §2.1 + 反编译(数值全部从
//   real_launcher.exe 常量区还原,非目测):
//   - 窗口:类 Strokora.Launcher.Home,WS_POPUP + WS_EX_LAYERED|WS_EX_APPWINDOW
//     |WS_EX_TOPMOST,标题「咕咕插件」;宽 = clamp(round(显示器宽 × 0.40),
//     1, 1024)(_DAT_1400784dc=0.40,上限 0x400),高 = 宽 × 1024/1536
//     (_DAT_140078514=1024/_DAT_140078518=1536),工作区居中
//     (FUN_14001f850);
//   - 绘制:GDI+ 把 RCDATA 205(1536×1024 PNG)按世界变换缩放绘制到 32bpp
//     位图,UpdateLayeredWindow 整窗合成(FUN_14001e3b0/1ca40);
//   - 按钮命中矩形(.data DAT_140098030/040/050,float {x,y,w,h} 设计坐标):
//       [1] 修复环境 {148, 735, 386, 120}
//       [2] 启动游戏 {561, 735, 414, 120}
//       [3] 使用教程 {1004, 735, 388, 120}
//     已按像素复核:PNG 边缘 x=148/534、561/975、1004/1392、y=735/855;
//   - 圆角命中(FUN_14001c620):矩形内 + 角部圆角半径 44(DAT_1400784f0,
//     r²=1936=DAT_14007851c);
//   - 悬停/按下反馈(FUN_14001c710):悬停=白色 0xAF 叠加 + 鼠标跟随径向
//     光斑(椭圆 210×140,中心 0x26FFFFFF→边缘 0xFFFFFF,常量
//     DAT_1400784fc=105/784f4=65/7850c=210/78500=140);按下=0x185982AF
//     蓝色叠加;描边 1.8px #73A3CE(悬停 α=0x91/按下 α=0x69,DAT_1400784e4);
//   - 悬停光标 IDC_HAND(0x7F89)+ TrackMouseEvent 离开复原;
//   - 背景按住拖动移动窗口;定时器 1(200ms)维持置顶(FUN_14001e370);
//   - 退出码:1=关闭(右上 × / Alt+F4 / WM_CLOSE)、2=ESC、3=Enter 或
//     「启动游戏」点击(主流程据此拉起游戏);
//   - 1:1 原版「启动游戏」完成语义:注入成功后状态行短暂展示「已注入…」,
//     随即 RequestClose(3) 销毁窗口,进程退出码 3(原版加载完插件后
//     启动器自己关掉;失败路径不自关,显示错误等待用户关闭)。
//
// 【帧驱动动画(卡顿修复;参数实证见 game_plugin_src\docs\anim_constants.md)】
//   旧实现刷新 = 事件驱动(WM_MOUSEMOVE 仅 hover 目标变化才重绘、光斑
//   跟随不连续、悬停/按下为二值瞬变)→ 「卡卡的」。新实现:
//   - 刷新驱动 = **16ms 高精度 WaitableTimer 帧循环**(60fps;与
//     startup_helper\src\startup_window.cpp 同款,原版 FUN_140002ea0 手法),
//     渲染后 DwmFlush 对齐合成;空闲帧不重绘(CPU≈0),动画期 ~60fps;
//   - 动画按**墙钟帧插值**(帧率无关闭式解):
//       悬停淡入 T½=0.08s、按下淡入 T½=0.055s(FUN_1800637c0
//       0x180063900/0x180063923 实证)、光斑跟随 T½=0.06s(0x19BAF0)、
//       平滑核 v += (t−v)·(1−pow(0.5, dt/T½))(FUN_18004eb00 实证);
//   - 进度行(状态行)切换 = 220ms smoothstep 交叉淡入 + 6px 滑入(同族
//     real_launcher FUN_140002850 整窗 220ms 淡入实证)。
//
// 【本地新增(原版无,状态行/× 为可读性增强)】
//   - 底部状态行(设计坐标 y≈890,Microsoft YaHei UI):任务要求的进度文案;
//   - 右上角悬停 ×(原图无可见 ×;提供关闭热区 + 悬停绘制)。
// ============================================================================
#pragma once

#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#include <windows.h>

#include <atomic>
#include <functional>
#include <mutex>
#include <string>

namespace Gdiplus { class Graphics; }

namespace gugu {

// 设计空间(RCDATA 205)
inline constexpr float kDesignW = 1536.0f;
inline constexpr float kDesignH = 1024.0f;

struct ButtonRect { float x, y, w, h; };

// DAT_140098030/040/050(1/2/3 = 修复环境/启动游戏/使用教程)
inline constexpr ButtonRect kButtons[3] = {
    {148.0f, 735.0f, 386.0f, 120.0f},
    {561.0f, 735.0f, 414.0f, 120.0f},
    {1004.0f, 735.0f, 388.0f, 120.0f},
};
inline constexpr float kBtnRadius   = 44.0f;   // DAT_1400784f0
inline constexpr float kBtnRadiusSq = 1936.0f; // DAT_14007851c

// —— 动画参数(实证;RVA/指令证据见 game_plugin_src\docs\anim_constants.md)——
// 平滑核 FUN_18004eb00:v += (target−v)·(1−pow(0.5, dt/T½))(闭式,墙钟)
inline constexpr float kHoverHalfLife  = 0.08f;   // 悬停淡入   @0x19F140(FUN_1800637c0 0x180063923)
inline constexpr float kPressHalfLife  = 0.055f;  // 按下淡入   FUN_1800637c0 0x180063900
inline constexpr float kGlowHalfLife   = 0.06f;   // 光斑跟随   @0x19BAF0(FUN_18004ab40)
inline constexpr float kStatusFadeSec  = 0.22f;   // 进度行交叉淡入(real_launcher FUN_140002850 220ms)
inline constexpr float kStatusSlidePx  = 6.0f;    // 进度行滑入距离
inline constexpr float kFrameMs        = 16.0f;   // 帧驱动周期(60fps;startup_helper FUN_140002ea0 同款)

// 每帧动画采样(插值结果;float 0..1 取代旧二值 hover/press)
struct FrameAnim {
    float hover[3] = {0.f, 0.f, 0.f};  // 每按钮悬停量
    float press[3] = {0.f, 0.f, 0.f};  // 每按钮按下量
    float close    = 0.f;              // 关闭钮悬停量
    float glow_x   = 0.f;              // 光斑 x(设计坐标;平滑跟随)
    float status_fade = 1.f;           // 状态行淡入 0..1(新文案)
};

struct LaunchWindowResult {
    int exit_code = 1;       // 1=关闭 2=ESC 3=Enter/启动游戏
    bool launch_requested = false;
};

class LauncherWindow {
 public:
    using ActionFn = std::function<void()>;

    LauncherWindow();
    ~LauncherWindow();

    // 显示主界面并进入消息循环(阻塞)。回调在 UI 线程触发。
    // [帧驱动] 消息循环由 16ms WaitableTimer 驱动(60fps),动画期逐帧插值渲染。
    LaunchWindowResult Run(ActionFn on_fix, ActionFn on_launch, ActionFn on_tutorial);

    // 线程安全:更新底部状态行(工作线程可调)。
    void SetStatus(const std::wstring& text);
    // 线程安全:流程结束(重新启用按钮)。
    void NotifyFlowDone();
    // 线程安全:请求关闭窗口并以指定退出码结束消息循环(1:1 原版
    // 「启动游戏」完成后启动器自关,退出码 3;工作线程可调)。
    void RequestClose(int exit_code);

    // 圆角矩形命中测试(FUN_14001c620 同款;pt 为设计坐标)
    static int HitTest(float x, float y);
    // 单帧渲染(与窗口同一绘制管线;供 --shot 截图与回归对照)。
    // hover/press ∈ {0,1,2,3},mouse_x 为设计坐标(光斑位置)。
    static bool RenderShot(const std::wstring& out_png, const std::wstring& status,
                           int hover, int press, float mouse_x);

    // 自检:帧驱动动画录制(悬停淡入 0→1,含光斑平滑)。
    // 连续帧截图 anim_smooth_after_XX.png(帧差可证插值连续)+ 帧间隔统计
    // anim_smooth_stats.txt(预期均值 ≈16ms)。返回 0 = 通过。
    static int SelftestAnim(const std::wstring& out_dir, double seconds = 1.2);

 private:
    static LRESULT CALLBACK WndProc(HWND, UINT, WPARAM, LPARAM);
    LRESULT HandleMessage(UINT msg, WPARAM wp, LPARAM lp);

    void CreateMainWindow();
    void RenderToLayered();
    // 动画步进(墙钟闭式解);返回 true = 仍在动(需继续逐帧渲染)
    bool AdvanceAnimations(double now_s);
    // 当前动画采样
    FrameAnim CurrentAnim() const;

    static void DrawComposition(Gdiplus::Graphics* g, float scale,
                                const FrameAnim& anim,
                                const std::wstring& status,
                                const std::wstring& status_prev);
    void SaveFrame(const wchar_t* path);   // 当前 DIB 存 PNG(自检/取证)

    HWND hwnd_ = nullptr;
    int win_w_ = 0, win_h_ = 0;
    float scale_ = 1.0f;

    int hover_ = 0;      // 目标 0..4(4=关闭钮);动画量见 hov_a_
    int press_ = 0;      // 目标 0..3
    float mouse_x_ = 0;  // 设计坐标(悬停光斑目标位置)
    bool tracking_ = false;

    // —— 帧插值动画状态(墙钟;帧率无关)——
    float hov_a_[4] = {0.f, 0.f, 0.f, 0.f};  // 0..3 = 按钮 1-3 + 关闭钮
    float prs_a_[3] = {0.f, 0.f, 0.f};
    float glow_x_a_ = 0.f;
    bool  glow_init_ = false;
    std::wstring status_from_, status_to_;   // 进度行交叉淡入
    double status_t0_ = -1.0;                // <0 = 无过渡
    double last_frame_s_ = -1.0;
    bool dirty_ = true;                      // 有未合成的变化
    HANDLE frame_timer_ = nullptr;           // 16ms 高精度 WaitableTimer
    std::wstring dump_path_;                 // 非空 = 本帧落盘 PNG(自检取证)
    double last_render_ms_ = 0.0;            // 上一帧渲染耗时(DwmFlush 预算)

    bool dragging_ = false;
    POINT drag_start_{};
    POINT win_start_{};

    bool busy_ = false;  // 流程执行中(按钮禁用)

    std::mutex status_mu_;
    std::wstring status_;

    ActionFn on_fix_, on_launch_, on_tutorial_;
    LaunchWindowResult result_;

    static constexpr UINT kMsgStatus   = WM_APP + 1;
    static constexpr UINT kMsgFlowDone = WM_APP + 2;
    static constexpr UINT kMsgAutoExit = WM_APP + 3;  // wParam = 退出码
};

}  // namespace gugu

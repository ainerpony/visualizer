#include "raylib.h"

#if defined(_WIN32)
    #ifndef WIN32_LEAN_AND_MEAN
        #define WIN32_LEAN_AND_MEAN
    #endif

    // 解决与 Raylib 命名冲突的 Win32 符号
    #define CloseWindow Win32CloseWindow
    #define ShowCursor  Win32ShowCursor
    #define Rectangle   Win32Rectangle

    #include <windows.h>
    #include <dwmapi.h>

    #undef CloseWindow
    #undef ShowCursor
    #undef Rectangle
    #undef LoadImage
    #undef DrawText

    #pragma comment(lib, "dwmapi.lib")

    // 保存 Raylib 自带的原生窗口过程函数指针
    WNDPROC raylib_wndproc = NULL;

    // 自定义窗口过程：在这里拦截 WM_NCCALCSIZE
    LRESULT CALLBACK CustomWndProc(HWND hwnd, UINT uMsg, WPARAM wParam, LPARAM lParam) {
        switch (uMsg) {
            case WM_NCCALCSIZE: {
                // 核心：当 wParam 为 TRUE 时，返回 0。
                // 这相当于告诉 Windows：我们不要系统自带的边框和标题栏，直接把客户区铺满整个窗口。
                // 这样能保留 WS_THICKFRAME 的阴影与圆角特征，同时去除标题栏
                if (wParam == TRUE) {
                    return 0; 
                }
                break;
            }
        }
        // 其他所有消息交还给 Raylib 默认的 wndproc 处理，确保游戏引擎行为正常
        return CallWindowProc(raylib_wndproc, hwnd, uMsg, wParam, lParam);
    }

    // 手动定义 Windows 11 SDK 的颜色属性宏（防止旧版本环境未定义）
    #ifndef DWMWA_CAPTION_COLOR
        #define DWMWA_CAPTION_COLOR 35
    #endif
    #ifndef DWMWA_TEXT_COLOR
        #define DWMWA_TEXT_COLOR 36
    #endif

    #pragma comment(lib, "dwmapi.lib")
#endif

void set_bar_color(COLORREF titlebarColor, COLORREF textColor)
{
#if defined(_WIN32)
    HWND hwnd = (HWND)GetWindowHandle();
    if (hwnd != NULL) {
        // 1. 设置标题栏背景颜色（使用 Win32 的 COLORREF，格式为 0x00BBGGRR）
        // 这里设置为暗灰色 0x002D2D2D（如果你想要纯灰色，可以用 0x00808080 等）
        // COLORREF titlebarColor = 0x002D2D2D; 
        DwmSetWindowAttribute(hwnd, DWMWA_CAPTION_COLOR, &titlebarColor, sizeof(titlebarColor));

        // 2. 设置标题栏文字颜色（比如改为纯白色 0x00FFFFFF，防止暗底黑字看不清）
        // COLORREF textColor = 0x00FFFFFF;
        DwmSetWindowAttribute(hwnd, DWMWA_TEXT_COLOR, &textColor, sizeof(textColor));
    }
#endif
}

void enable_rounded_corner()
{
#if defined(_WIN32)
    HWND hwnd = (HWND)GetWindowHandle();
    if (hwnd != NULL) {
        // 1. 劫持窗口过程 (Window Subclassing)
        // 把 Raylib 原本的 WndProc 保存下来，然后换成我们自定义的 CustomWndProc
        raylib_wndproc = (WNDPROC)GetWindowLongPtr(hwnd, GWLP_WNDPROC);
        SetWindowLongPtr(hwnd, GWLP_WNDPROC, (LONG_PTR)CustomWndProc);

        // 2. 调整窗口样式
        // 保留 WS_THICKFRAME（Windows 用它来计算圆角和阴影）和 WS_POPUP 保证无框效果
        ULONG style = GetWindowLongPtr(hwnd, GWL_STYLE);
        style |= WS_POPUP | WS_THICKFRAME;
        style &= ~WS_CAPTION; // 去除传统标题栏
        SetWindowLongPtr(hwnd, GWL_STYLE, style);

        // 3. 告诉 DWM 扩展帧（激活阴影魔法）
        MARGINS margins = { 1, 1, 1, 1 };
        DwmExtendFrameIntoClientArea(hwnd, &margins);

        // 4. 刷新窗口框架状态使设置立即生效
        SetWindowPos(hwnd, NULL, 0, 0, 0, 0, 
                     SWP_FRAMECHANGED | SWP_NOMOVE | SWP_NOSIZE | SWP_NOZORDER | SWP_NOACTIVATE);
    }
#endif
}
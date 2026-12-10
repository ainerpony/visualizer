#if defined(_WIN32)
    #define WIN32_LEAN_AND_MEAN
    #ifndef NOMINMAX
    #define NOMINMAX
    #endif

    // Rename Win32 functions/structs that conflict with raylib
    #define CloseWindow Win32CloseWindow
    #define ShowCursor  Win32ShowCursor
    #define Rectangle   Win32Rectangle

    #include <windows.h>
    #include <dwmapi.h>

    // Clean up Win32 macros
    #undef CloseWindow
    #undef ShowCursor
    #undef Rectangle
    #undef LoadImage
    #undef DrawText
    #undef DrawTextEx

    #pragma comment(lib, "dwmapi.lib")
#endif

#include "raylib.h"



void set_bar_color(COLORREF titlebarColor, COLORREF textColor)
{
#if defined(_WIN32)
    HWND hwnd = (HWND)GetWindowHandle();
    if (hwnd != NULL) {
        // Set titlebar color, format: 0x00BBGGRR
        DwmSetWindowAttribute(hwnd, DWMWA_CAPTION_COLOR, &titlebarColor, sizeof(titlebarColor));

        // Set text color
        DwmSetWindowAttribute(hwnd, DWMWA_TEXT_COLOR, &textColor, sizeof(textColor));
    }

#endif
}
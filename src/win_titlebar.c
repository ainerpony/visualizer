#if defined(_WIN32)
#include <windows.h>
#include <dwmapi.h>
#include <stdbool.h>

#pragma comment(lib, "dwmapi.lib")

void SetTitleBarDarkMode(void *windowHandle, bool enabled) {
    HWND hwnd = (HWND)windowHandle;
    if (hwnd == NULL) return;

    BOOL useDark = enabled ? TRUE : FALSE;
    if (FAILED(DwmSetWindowAttribute(hwnd, DWMWA_USE_IMMERSIVE_DARK_MODE, &useDark, sizeof(useDark)))) {
        const DWORD DWMWA_USE_IMMERSIVE_DARK_MODE_BEFORE_20H1 = 19;
        DwmSetWindowAttribute(hwnd, DWMWA_USE_IMMERSIVE_DARK_MODE_BEFORE_20H1, &useDark, sizeof(useDark));
    }
}

void set_bar_color(void *windowHandle, COLORREF titlebarColor, COLORREF textColor)
{
    HWND hwnd = (HWND)windowHandle;
    if (hwnd != NULL) {
        // Set titlebar color, format: 0x00BBGGRR
        DwmSetWindowAttribute(hwnd, DWMWA_CAPTION_COLOR, &titlebarColor, sizeof(titlebarColor));

        // Set text color
        DwmSetWindowAttribute(hwnd, DWMWA_TEXT_COLOR, &textColor, sizeof(textColor));
    }

}
#endif
#ifdef __cplusplus
extern "C" {
#endif

bool IsWindowsDarkMode(void);
void SetTitleBarDarkMode(void *windowHandle, bool enabled);
void set_bar_color(void *windowHandle, uint8_t titlebarColor, uint8_t textColor);

#ifdef __cplusplus
}
#endif
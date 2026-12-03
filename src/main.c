#include <stdint.h>

#include "launcher.h"

#define RENDER_WIDTH 640
#define RENDER_HEIGHT 400

#if defined(__linux__)

int32_t main(void) { return 0; }

#elif defined(_WIN32)

#define WIN32_LEAN_AND_MEAN

#include <windows.h>

#define KEY_EXIT 0x1B              // Esc
#define KEY_TOGGLE_FULLSCREEN 0x7A // F11

static struct Window {
    int32_t width;
    int32_t height;
    int32_t minimise_width;
    int32_t minimise_height;

    bool fullscreen;
    bool allow_toggle_fullscreen;

    WNDCLASSEXW class;
    MSG message;

    void* handle;
    void* device_context;

    bool running;
    bool should_resize;
} window = {0};

static uint32_t* renderer_new(BITMAPINFO* bitmap_info);
static void update_input(uint8_t* keyboard_state, float* mouse_x, float* mouse_y);
static void update_window(uint8_t* keyboard_state);
static void window_new(HINSTANCE handle);

int32_t WINAPI wWinMain(HINSTANCE handle, HINSTANCE previous, LPWSTR command_line,
                        int32_t command_show) {
    void* mutex = CreateMutexW(nullptr, FALSE, L"minigames");

    (void)previous;
    (void)command_line;
    (void)command_show;
    (void)mutex;

    if (GetLastError() == ERROR_ALREADY_EXISTS) {
        return EXIT_FAILURE;
    }

    window_new(handle);

    if (RegisterClassExW(&window.class) == 0) {
        return EXIT_FAILURE;
    }

    window.handle = CreateWindowExW(0, window.class.lpszClassName, L"minigames",
                                    WS_OVERLAPPEDWINDOW | WS_VISIBLE, CW_USEDEFAULT, CW_USEDEFAULT,
                                    window.width, window.height, nullptr, nullptr, handle, nullptr);

    if (window.handle == nullptr) {
        return EXIT_FAILURE;
    }

    BITMAPINFO bitmap_info = {0};
    uint32_t* bitmap_data = renderer_new(&bitmap_info);

    uint8_t keyboard_state[256] = {0};
    float mouse_x = 0.0;
    float mouse_y = 0.0;

    launcher_new(bitmap_data, bitmap_info.bmiHeader.biWidth, bitmap_info.bmiHeader.biHeight);

    while (window.running) {
        while (PeekMessageW(&window.message, window.handle, 0, 0, PM_REMOVE)) {
            DispatchMessageW(&window.message);
        }

        update_input(keyboard_state, &mouse_x, &mouse_y);
        mouse_x *= (float)bitmap_info.bmiHeader.biWidth;
        mouse_y *= (float)bitmap_info.bmiHeader.biHeight;

        update_window(keyboard_state);

        launcher_update(keyboard_state, mouse_x, mouse_y);

        window.device_context = GetDC(window.handle);
        StretchDIBits(window.device_context, 0, window.height, window.width, -window.height, 0, 0,
                      bitmap_info.bmiHeader.biWidth, bitmap_info.bmiHeader.biHeight, bitmap_data,
                      &bitmap_info, DIB_RGB_COLORS, SRCCOPY);
        ReleaseDC(window.handle, window.device_context);

        Sleep(1);
    }

    free(bitmap_data);

    return EXIT_SUCCESS;
}

LRESULT CALLBACK WindowProc(HWND handle, UINT message, WPARAM w_parameter, LPARAM l_parameter) {
    switch (message) {
    case WM_CLOSE:
        window.running = false;
        DestroyWindow(handle);
        return 0;

    case WM_DESTROY:
        PostQuitMessage(0);
        return 0;

    case WM_SIZE:
        window.should_resize = true;
        return 0;
    }

    return DefWindowProcW(handle, message, w_parameter, l_parameter);
}

static void window_new(HINSTANCE handle) {
    window.width = RENDER_WIDTH * 2;
    window.height = RENDER_HEIGHT * 2;
    window.minimise_width = window.width;
    window.minimise_height = window.height;

    window.fullscreen = false;
    window.allow_toggle_fullscreen = true;
    window.running = true;

    window.class.cbSize = sizeof(WNDCLASSEXW);
    window.class.style = 0;
    window.class.lpfnWndProc = WindowProc;
    window.class.cbClsExtra = 0;
    window.class.cbWndExtra = 0;
    window.class.hInstance = handle;
    window.class.hIcon = LoadIconW(nullptr, MAKEINTRESOURCEW(32512));
    window.class.hCursor = LoadCursorW(nullptr, MAKEINTRESOURCEW(32512));
    window.class.hbrBackground = CreateSolidBrush(RGB(0, 0, 0));
    window.class.lpszMenuName = L"minigames-menu-name";
    window.class.lpszClassName = L"minigames-class-name";
    window.class.hIconSm = LoadIcon(nullptr, IDI_APPLICATION);
}

static uint32_t* renderer_new(BITMAPINFO* bitmap_info) {
    bitmap_info->bmiHeader.biSize = sizeof(bitmap_info->bmiHeader);
    bitmap_info->bmiHeader.biWidth = RENDER_WIDTH;
    bitmap_info->bmiHeader.biHeight = RENDER_HEIGHT;
    bitmap_info->bmiHeader.biBitCount = 32;
    bitmap_info->bmiHeader.biCompression = BI_RGB;
    bitmap_info->bmiHeader.biPlanes = 1;

    return calloc((size_t)bitmap_info->bmiHeader.biWidth * (size_t)bitmap_info->bmiHeader.biHeight,
                  sizeof(uint32_t));
}

static void update_input(uint8_t* keyboard_state, float* mouse_x, float* mouse_y) {
    GetKeyboardState(keyboard_state);

    for (size_t i = 0; i < 256; i++) {
        keyboard_state[i] &= 0x80;
    }

    POINT mouse_screen_position;
    GetCursorPos(&mouse_screen_position);
    RECT client_rectangle;
    GetClientRect(window.handle, &client_rectangle);

    ScreenToClient(window.handle, &mouse_screen_position);
    *mouse_x = (float)mouse_screen_position.x / (float)client_rectangle.right;
    *mouse_y = (float)mouse_screen_position.y / (float)client_rectangle.bottom;
}

static void update_window(uint8_t* keyboard_state) {
    if (window.should_resize) {
        RECT window_rectangle;
        GetWindowRect(window.handle, &window_rectangle);

        window.width = window_rectangle.right - window_rectangle.left;
        window.height = window_rectangle.bottom - window_rectangle.top;
        window.should_resize = false;
    }

    if (keyboard_state[KEY_TOGGLE_FULLSCREEN] && window.allow_toggle_fullscreen) {
        MONITORINFO monitor_info;
        monitor_info.cbSize = sizeof(MONITORINFO);
        GetMonitorInfoW(MonitorFromWindow(window.handle, MONITOR_DEFAULTTOPRIMARY), &monitor_info);

        if (window.fullscreen) {
            window.width = window.minimise_width;
            window.height = window.minimise_height;
            SetWindowLongPtrW(window.handle, GWL_STYLE, WS_OVERLAPPEDWINDOW | WS_VISIBLE);
        } else {
            window.width = monitor_info.rcMonitor.right - monitor_info.rcMonitor.left;
            window.height = monitor_info.rcMonitor.bottom - monitor_info.rcMonitor.top;
            SetWindowLongPtrW(window.handle, GWL_STYLE, WS_VISIBLE);
        }

        SetWindowPos(window.handle, HWND_TOP, monitor_info.rcMonitor.left,
                     monitor_info.rcMonitor.top, window.width, window.height, SWP_SHOWWINDOW);
        window.fullscreen = !window.fullscreen;
    }

    window.allow_toggle_fullscreen = !keyboard_state[KEY_TOGGLE_FULLSCREEN];

    if (keyboard_state[KEY_EXIT]) {
        PostMessage(window.handle, WM_CLOSE, 0, 0);
    }
}

#endif

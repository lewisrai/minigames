#include <stdint.h>

#include "launcher.h"

#define INTERNAL_WIDTH 640
#define INTERNAL_HEIGHT 400

#if defined(__linux__)

int32_t main(void) { return 0; }

#elif defined(_WIN32)

#define WIN32_LEAN_AND_MEAN

#include <windows.h>

static struct Window {
    int32_t window_width;
    int32_t window_height;
    int32_t client_width;
    int32_t client_height;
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
static void update_input(Input* input, int32_t bitmap_width, int32_t bitmap_height);
static void update_window(Input* input);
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
                                    window.window_width, window.window_height, nullptr, nullptr,
                                    handle, nullptr);

    if (window.handle == nullptr) {
        return EXIT_FAILURE;
    }

    BITMAPINFO bitmap_info = {0};
    uint32_t* bitmap_data = renderer_new(&bitmap_info);

    Input input = {0};

    launcher_new(bitmap_data, bitmap_info.bmiHeader.biWidth, bitmap_info.bmiHeader.biHeight);

    while (window.running) {
        while (PeekMessageW(&window.message, window.handle, 0, 0, PM_REMOVE)) {
            DispatchMessageW(&window.message);
        }

        update_input(&input, bitmap_info.bmiHeader.biWidth, bitmap_info.bmiHeader.biHeight);

        update_window(&input);

        launcher_update(&input);

        window.device_context = GetDC(window.handle);
        StretchDIBits(window.device_context, 0, window.client_height, window.client_width,
                      -window.client_height, 0, 0, bitmap_info.bmiHeader.biWidth,
                      bitmap_info.bmiHeader.biHeight, bitmap_data, &bitmap_info, DIB_RGB_COLORS,
                      SRCCOPY);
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
    window.window_width = INTERNAL_WIDTH * 2;
    window.window_height = INTERNAL_HEIGHT * 2;
    window.minimise_width = window.window_width;
    window.minimise_height = window.window_height;

    window.fullscreen = false;
    window.allow_toggle_fullscreen = true;
    window.running = true;
    window.should_resize = true;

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
    bitmap_info->bmiHeader.biWidth = INTERNAL_WIDTH;
    bitmap_info->bmiHeader.biHeight = INTERNAL_HEIGHT;
    bitmap_info->bmiHeader.biBitCount = 32;
    bitmap_info->bmiHeader.biCompression = BI_RGB;
    bitmap_info->bmiHeader.biPlanes = 1;

    return calloc((size_t)bitmap_info->bmiHeader.biWidth * (size_t)bitmap_info->bmiHeader.biHeight,
                  sizeof(uint32_t));
}

static void update_input(Input* input, int32_t bitmap_width, int32_t bitmap_height) {
    uint8_t keyboard_state[256] = {0};
    GetKeyboardState(keyboard_state);

    input->key_escape_down = (keyboard_state[VK_ESCAPE] & 0x80U) != 0;
    input->key_f11_down = (keyboard_state[VK_F11] & 0x80U) != 0;

    input->key_d_down = (keyboard_state['D'] & 0x80U) != 0;
    input->key_e_down = (keyboard_state['E'] & 0x80U) != 0;
    input->key_q_down = (keyboard_state['Q'] & 0x80U) != 0;
    input->key_r_down = (keyboard_state['R'] & 0x80U) != 0;
    input->key_s_down = (keyboard_state['S'] & 0x80U) != 0;

    input->left_mouse_button = (keyboard_state[VK_LBUTTON] & 0x80U) != 0;
    input->right_mouse_button = (keyboard_state[VK_RBUTTON] & 0x80U) != 0;

    POINT mouse_position = {0};
    GetCursorPos(&mouse_position);
    ScreenToClient(window.handle, &mouse_position);

    if (window.client_width > 0 && window.client_height > 0) {
        input->mouse_x = (float)(mouse_position.x * bitmap_width) / (float)window.client_width;
        input->mouse_y = (float)(mouse_position.y * bitmap_height) / (float)window.client_height;
    } else {
        input->mouse_x = -1.0f;
        input->mouse_y = -1.0f;
    }
}

static void update_window(Input* input) {
    if (window.should_resize) {
        RECT window_rectangle = {0};
        GetWindowRect(window.handle, &window_rectangle);
        window.window_width = window_rectangle.right - window_rectangle.left;
        window.window_height = window_rectangle.bottom - window_rectangle.top;

        RECT client_rectangle = {0};
        GetClientRect(window.handle, &client_rectangle);
        window.client_width = client_rectangle.right - client_rectangle.left;
        window.client_height = client_rectangle.bottom - client_rectangle.top;

        window.should_resize = false;
    }

    if (input->key_f11_down && window.allow_toggle_fullscreen) {
        MONITORINFO monitor_info = {0};
        monitor_info.cbSize = sizeof(MONITORINFO);
        GetMonitorInfoW(MonitorFromWindow(window.handle, MONITOR_DEFAULTTOPRIMARY), &monitor_info);

        if (window.fullscreen) {
            window.window_width = window.minimise_width;
            window.window_height = window.minimise_height;
            SetWindowLongPtrW(window.handle, GWL_STYLE, WS_OVERLAPPEDWINDOW | WS_VISIBLE);
        } else {
            window.window_width = monitor_info.rcMonitor.right - monitor_info.rcMonitor.left;
            window.window_height = monitor_info.rcMonitor.bottom - monitor_info.rcMonitor.top;
            SetWindowLongPtrW(window.handle, GWL_STYLE, WS_VISIBLE);
        }

        SetWindowPos(window.handle, HWND_TOP, monitor_info.rcMonitor.left,
                     monitor_info.rcMonitor.top, window.window_width, window.window_height,
                     SWP_SHOWWINDOW);
        window.fullscreen = !window.fullscreen;
    }

    window.allow_toggle_fullscreen = !input->key_f11_down;

    if (input->key_escape_down) {
        PostMessage(window.handle, WM_CLOSE, 0, 0);
    }
}

#endif

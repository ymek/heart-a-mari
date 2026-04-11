#define WIN32_LEAN_AND_MEAN
#define NOMINMAX
#define APPNAME TEXT("heart-a-mari")
#define LONGNAME TEXT("heart-a-mari")

#include <windows.h>
#include <commdlg.h>
#include <commctrl.h>
#include <scrnsave.h>
#include <GL/gl.h>

#include <chrono>
#include <memory>
#include <string>
#include <vector>

#include "heart_a_mari/config.hpp"
#include "heart_a_mari/engine.hpp"
#include "resource.h"

namespace {

using heart_a_mari::Color;
using heart_a_mari::ColorMode;
using heart_a_mari::HeartAMariEngine;
using heart_a_mari::HeartConfig;
using heart_a_mari::MotionMode;

constexpr wchar_t kRegistryPath[] = L"Software\\heart-a-mari";
constexpr wchar_t kConfigValue[] = L"ConfigText";

struct SaverState {
    HDC device_context = nullptr;
    HGLRC render_context = nullptr;
    std::unique_ptr<HeartAMariEngine> engine;
    std::chrono::steady_clock::time_point last_tick = std::chrono::steady_clock::now();
    float elapsed = 0.0f;
};

COLORREF gSolidColor = RGB(255, 123, 172);
COLORREF gBackgroundColor = RGB(10, 5, 13);

std::wstring Utf8ToWide(const std::string& text) {
    if (text.empty()) {
        return {};
    }
    const int length = MultiByteToWideChar(CP_UTF8, 0, text.c_str(), -1, nullptr, 0);
    std::wstring output(length, L'\0');
    MultiByteToWideChar(CP_UTF8, 0, text.c_str(), -1, output.data(), length);
    output.pop_back();
    return output;
}

std::string WideToUtf8(const std::wstring& text) {
    if (text.empty()) {
        return {};
    }
    const int length = WideCharToMultiByte(CP_UTF8, 0, text.c_str(), -1, nullptr, 0, nullptr, nullptr);
    std::string output(length, '\0');
    WideCharToMultiByte(CP_UTF8, 0, text.c_str(), -1, output.data(), length, nullptr, nullptr);
    output.pop_back();
    return output;
}

COLORREF ToColorRef(Color color) {
    return RGB(static_cast<int>(color.r * 255.0f), static_cast<int>(color.g * 255.0f), static_cast<int>(color.b * 255.0f));
}

Color FromColorRef(COLORREF color) {
    return {
        GetRValue(color) / 255.0f,
        GetGValue(color) / 255.0f,
        GetBValue(color) / 255.0f,
        1.0f,
    };
}

HeartConfig LoadConfig() {
    HeartConfig config;
    DWORD bytes = 0;
    if (RegGetValueW(HKEY_CURRENT_USER, kRegistryPath, kConfigValue, RRF_RT_REG_SZ, nullptr, nullptr, &bytes) == ERROR_SUCCESS && bytes > sizeof(wchar_t)) {
        std::vector<wchar_t> buffer(bytes / sizeof(wchar_t), L'\0');
        if (RegGetValueW(HKEY_CURRENT_USER, kRegistryPath, kConfigValue, RRF_RT_REG_SZ, nullptr, buffer.data(), &bytes) == ERROR_SUCCESS) {
            config = heart_a_mari::merge_config_text(config, WideToUtf8(std::wstring(buffer.data())));
        }
    }
    gSolidColor = ToColorRef(config.solid_color);
    gBackgroundColor = ToColorRef(config.background_color);
    return config;
}

void SaveConfig(const HeartConfig& config) {
    HKEY key = nullptr;
    if (RegCreateKeyExW(HKEY_CURRENT_USER, kRegistryPath, 0, nullptr, 0, KEY_WRITE, nullptr, &key, nullptr) != ERROR_SUCCESS) {
        return;
    }
    const std::wstring text = Utf8ToWide(heart_a_mari::serialize_config(config));
    RegSetValueExW(key, kConfigValue, 0, REG_SZ, reinterpret_cast<const BYTE*>(text.c_str()), static_cast<DWORD>((text.size() + 1) * sizeof(wchar_t)));
    RegCloseKey(key);
}

void PopulateCombo(HWND dialog, int control_id, const std::vector<const wchar_t*>& items, int selected_index) {
    HWND combo = GetDlgItem(dialog, control_id);
    for (const wchar_t* item : items) {
        SendMessageW(combo, CB_ADDSTRING, 0, reinterpret_cast<LPARAM>(item));
    }
    SendMessageW(combo, CB_SETCURSEL, selected_index, 0);
}

void UpdateColorLabel(HWND dialog, int control_id, COLORREF color) {
    wchar_t buffer[16] {};
    wsprintfW(buffer, L"#%02X%02X%02X", GetRValue(color), GetGValue(color), GetBValue(color));
    SetDlgItemTextW(dialog, control_id, buffer);
}

void ChooseColorFor(HWND dialog, COLORREF* target_color) {
    CHOOSECOLORW chooser {};
    COLORREF custom_colors[16] {};
    chooser.lStructSize = sizeof(chooser);
    chooser.hwndOwner = dialog;
    chooser.Flags = CC_FULLOPEN | CC_RGBINIT;
    chooser.lpCustColors = custom_colors;
    chooser.rgbResult = *target_color;
    if (ChooseColorW(&chooser)) {
        *target_color = chooser.rgbResult;
    }
}

void SetupPixelFormat(HDC dc) {
    PIXELFORMATDESCRIPTOR descriptor {};
    descriptor.nSize = sizeof(descriptor);
    descriptor.nVersion = 1;
    descriptor.dwFlags = PFD_DRAW_TO_WINDOW | PFD_SUPPORT_OPENGL | PFD_DOUBLEBUFFER;
    descriptor.iPixelType = PFD_TYPE_RGBA;
    descriptor.cColorBits = 24;
    descriptor.cDepthBits = 16;
    descriptor.iLayerType = PFD_MAIN_PLANE;
    const int pixel_format = ChoosePixelFormat(dc, &descriptor);
    SetPixelFormat(dc, pixel_format, &descriptor);
}

SaverState* GetState(HWND window) {
    return reinterpret_cast<SaverState*>(GetWindowLongPtrW(window, GWLP_USERDATA));
}

int ColorModeIndex(ColorMode mode) {
    switch (mode) {
        case ColorMode::Rainbow:
            return 0;
        case ColorMode::BlackWhite:
            return 1;
        case ColorMode::Solid:
            return 2;
    }
    return 0;
}

ColorMode ColorModeFromIndex(int index) {
    switch (index) {
        case 1:
            return ColorMode::BlackWhite;
        case 2:
            return ColorMode::Solid;
        default:
            return ColorMode::Rainbow;
    }
}

int MotionModeIndex(MotionMode mode) {
    return mode == MotionMode::Fade ? 1 : 0;
}

MotionMode MotionModeFromIndex(int index) {
    return index == 1 ? MotionMode::Fade : MotionMode::Rain;
}

}  // namespace

LRESULT WINAPI ScreenSaverProc(HWND window, UINT message, WPARAM w_param, LPARAM l_param) {
    switch (message) {
        case WM_CREATE: {
            auto* state = new SaverState();
            state->device_context = GetDC(window);
            SetupPixelFormat(state->device_context);
            state->render_context = wglCreateContext(state->device_context);
            wglMakeCurrent(state->device_context, state->render_context);
            state->engine = std::make_unique<HeartAMariEngine>();
            state->engine->set_config(LoadConfig());
            RECT bounds {};
            GetClientRect(window, &bounds);
            state->engine->resize(bounds.right - bounds.left, bounds.bottom - bounds.top);
            SetWindowLongPtrW(window, GWLP_USERDATA, reinterpret_cast<LONG_PTR>(state));
            SetTimer(window, 1, 16, nullptr);
            return 0;
        }
        case WM_SIZE: {
            if (SaverState* state = GetState(window)) {
                state->engine->resize(LOWORD(l_param), HIWORD(l_param));
            }
            return 0;
        }
        case WM_TIMER: {
            if (SaverState* state = GetState(window)) {
                const auto now = std::chrono::steady_clock::now();
                const std::chrono::duration<float> delta = now - state->last_tick;
                state->last_tick = now;
                state->elapsed += delta.count();
                state->engine->update(delta.count());
                InvalidateRect(window, nullptr, FALSE);
            }
            return 0;
        }
        case WM_PAINT: {
            PAINTSTRUCT paint {};
            BeginPaint(window, &paint);
            if (SaverState* state = GetState(window)) {
                wglMakeCurrent(state->device_context, state->render_context);
                state->engine->render(state->elapsed);
                SwapBuffers(state->device_context);
            }
            EndPaint(window, &paint);
            return 0;
        }
        case WM_DESTROY: {
            KillTimer(window, 1);
            if (SaverState* state = GetState(window)) {
                wglMakeCurrent(nullptr, nullptr);
                if (state->render_context != nullptr) {
                    wglDeleteContext(state->render_context);
                }
                if (state->device_context != nullptr) {
                    ReleaseDC(window, state->device_context);
                }
                delete state;
                SetWindowLongPtrW(window, GWLP_USERDATA, 0);
            }
            return 0;
        }
        default:
            return DefScreenSaverProc(window, message, w_param, l_param);
    }
}

BOOL WINAPI ScreenSaverConfigureDialog(HWND dialog, UINT message, WPARAM w_param, LPARAM l_param) {
    (void)l_param;

    switch (message) {
        case WM_INITDIALOG: {
            const HeartConfig config = LoadConfig();
            PopulateCombo(dialog, IDC_COLOR_MODE, {L"Rainbow", L"Black & White", L"Solid Color"}, ColorModeIndex(config.color_mode));
            PopulateCombo(dialog, IDC_MOTION_MODE, {L"Rain", L"Fade"}, MotionModeIndex(config.motion_mode));
            UpdateColorLabel(dialog, IDC_SOLID_COLOR_HEX, gSolidColor);
            UpdateColorLabel(dialog, IDC_BACKGROUND_COLOR_HEX, gBackgroundColor);
            SendDlgItemMessageW(dialog, IDC_ROTATE_HEARTS, BM_SETCHECK, config.rotate_hearts ? BST_CHECKED : BST_UNCHECKED, 0);
            SetDlgItemInt(dialog, IDC_MAX_HEARTS_EDIT, static_cast<UINT>(config.max_hearts), FALSE);
            const HeartConfig defaults {};
            wchar_t placeholder[16] {};
            wsprintfW(placeholder, L"%d", defaults.max_hearts);
            SendDlgItemMessageW(dialog, IDC_MAX_HEARTS_EDIT, EM_SETCUEBANNER, static_cast<WPARAM>(TRUE), reinterpret_cast<LPARAM>(placeholder));
            return TRUE;
        }
        case WM_COMMAND: {
            switch (LOWORD(w_param)) {
                case IDC_SOLID_COLOR_BUTTON: {
                    ChooseColorFor(dialog, &gSolidColor);
                    UpdateColorLabel(dialog, IDC_SOLID_COLOR_HEX, gSolidColor);
                    return TRUE;
                }
                case IDC_BACKGROUND_COLOR_BUTTON: {
                    ChooseColorFor(dialog, &gBackgroundColor);
                    UpdateColorLabel(dialog, IDC_BACKGROUND_COLOR_HEX, gBackgroundColor);
                    return TRUE;
                }
                case IDOK: {
                    HeartConfig config;
                    config.color_mode = ColorModeFromIndex(static_cast<int>(SendDlgItemMessageW(dialog, IDC_COLOR_MODE, CB_GETCURSEL, 0, 0)));
                    config.motion_mode = MotionModeFromIndex(static_cast<int>(SendDlgItemMessageW(dialog, IDC_MOTION_MODE, CB_GETCURSEL, 0, 0)));
                    config.solid_color = FromColorRef(gSolidColor);
                    config.background_color = FromColorRef(gBackgroundColor);
                    config.rotate_hearts = SendDlgItemMessageW(dialog, IDC_ROTATE_HEARTS, BM_GETCHECK, 0, 0) == BST_CHECKED;
                    BOOL translated = FALSE;
                    const UINT maxHearts = GetDlgItemInt(dialog, IDC_MAX_HEARTS_EDIT, &translated, FALSE);
                    config.max_hearts = (translated != FALSE && maxHearts > 0) ? static_cast<int>(maxHearts) : HeartConfig {}.max_hearts;
                    SaveConfig(config);
                    EndDialog(dialog, IDOK);
                    return TRUE;
                }
                case IDCANCEL:
                    EndDialog(dialog, IDCANCEL);
                    return TRUE;
                default:
                    return FALSE;
            }
        }
        default:
            return FALSE;
    }
}

BOOL WINAPI RegisterDialogClasses(HANDLE) {
    return TRUE;
}

// ==WindhawkMod==
// @id              translucent-titlebar
// @name            Translucent Titlebar
// @description     Applies a translucent dark Windows 11 DWM backdrop strictly to window title bars.
// @version         1.1.0
// @author          EVA 01
// @include         *
// @exclude         dwm.exe
// @exclude         csrss.exe
// @exclude         winlogon.exe
// @exclude         wininit.exe
// @exclude         services.exe
// @exclude         lsass.exe
// @exclude         smss.exe
// @exclude         SearchHost.exe
// @exclude         StartMenuExperienceHost.exe
// @exclude         ShellExperienceHost.exe
// @exclude         LockApp.exe
// @architecture    x86
// @architecture    x86-64
// @compilerOptions -ldwmapi -luser32
// ==/WindhawkMod==

// ==WindhawkModReadme==
/*
# Translucent Titlebar
Aplica Acrylic/Mica nativo de Windows 11 o un color sólido únicamente a la barra de título de las ventanas (sin oscurecer el contenido ni romper la animación al minimizar).

*(Nota: las aplicaciones que dibujan su propia barra de título personalizada, como Chrome o apps Electron, pueden ignorar DWM; usa la lista de exclusión en Settings si alguna ventana lo necesita.)*
*/
// ==/WindhawkModReadme==

// ==WindhawkModSettings==
/*
- backdropMode: dwm_acrylic
  $name: Modo de efecto
  $options:
  - dwm_acrylic: Acrylic nativo de Windows 11 (solo barra de título)
  - dwm_mica: Mica nativo de Windows 11 (solo barra de título)
  - dwm_mica_alt: Mica Alt nativo de Windows 11 (solo barra de título)
  - solid_color: Color sólido personalizado
- captionColor: "181818"
  $name: Color sólido (hex RRGGBB, solo en modo Color sólido)
  $description: Formato RRGGBB (ej. 181818 = gris oscuro). DWM solo permite transparencia en Acrylic/Mica nativo.
- darkModeTitlebar: true
  $name: Barra de título en modo oscuro (texto/botones blancos)
- excludedProcesses: [""]
  $name: Procesos excluidos (ej. chrome.exe)
*/
// ==/WindhawkModSettings==

#include <windhawk_utils.h>
#include <dwmapi.h>
#include <windows.h>

#include <atomic>
#include <cwctype>
#include <string>

#ifndef DWMWA_USE_IMMERSIVE_DARK_MODE
#define DWMWA_USE_IMMERSIVE_DARK_MODE 20
#endif
#ifndef DWMWA_CAPTION_COLOR
#define DWMWA_CAPTION_COLOR 35
#endif
#ifndef DWMWA_SYSTEMBACKDROP_TYPE
#define DWMWA_SYSTEMBACKDROP_TYPE 38
#endif
#ifndef DWMWA_COLOR_DEFAULT
#define DWMWA_COLOR_DEFAULT 0xFFFFFFFFu
#endif

namespace {

enum class BackdropMode {
    DwmAcrylic,
    DwmMica,
    DwmMicaAlt,
    SolidColor,
};

static struct {
    BackdropMode mode = BackdropMode::DwmAcrylic;
    COLORREF captionColorRef = 0x00181818;
    bool darkMode = true;
    bool processExcluded = false;
} g_settings;

static std::atomic<bool> g_unloading{false};

static std::wstring ToLower(std::wstring s) {
    for (auto& ch : s) ch = static_cast<wchar_t>(towlower(ch));
    return s;
}

static std::wstring GetCurrentProcessBaseNameLower() {
    WCHAR path[MAX_PATH]{};
    DWORD len = GetModuleFileNameW(nullptr, path, ARRAYSIZE(path));
    if (len == 0 || len >= ARRAYSIZE(path)) return L"";
    const WCHAR* slash = wcsrchr(path, L'\\');
    return ToLower(slash ? slash + 1 : path);
}

static COLORREF ParseRgbToColorRef(PCWSTR hexStr) {
    if (!hexStr) return 0x00181818;
    while (*hexStr == L'#' || *hexStr == L' ') ++hexStr;
    WCHAR* end = nullptr;
    unsigned long v = wcstoul(hexStr, &end, 16);
    if (end == hexStr) return 0x00181818;

    DWORD r = (v >> 16) & 0xFF;
    DWORD g = (v >> 8) & 0xFF;
    DWORD b = v & 0xFF;
    return RGB(r, g, b);
}

static void LoadSettings() {
    PCWSTR modeStr = Wh_GetStringSetting(L"backdropMode");
    g_settings.mode = BackdropMode::DwmAcrylic;
    if (wcscmp(modeStr, L"dwm_mica") == 0) {
        g_settings.mode = BackdropMode::DwmMica;
    } else if (wcscmp(modeStr, L"dwm_mica_alt") == 0) {
        g_settings.mode = BackdropMode::DwmMicaAlt;
    } else if (wcscmp(modeStr, L"solid_color") == 0) {
        g_settings.mode = BackdropMode::SolidColor;
    }
    Wh_FreeStringSetting(modeStr);

    PCWSTR colorStr = Wh_GetStringSetting(L"captionColor");
    g_settings.captionColorRef = ParseRgbToColorRef(colorStr);
    Wh_FreeStringSetting(colorStr);

    g_settings.darkMode = Wh_GetIntSetting(L"darkModeTitlebar") != 0;

    std::wstring selfName = GetCurrentProcessBaseNameLower();
    g_settings.processExcluded = false;
    for (int i = 0;; ++i) {
        PCWSTR ex = Wh_GetStringSetting(L"excludedProcesses[%d]", i);
        bool empty = (!ex || !*ex);
        if (!empty && ToLower(ex) == selfName) {
            g_settings.processExcluded = true;
        }
        Wh_FreeStringSetting(ex);
        if (empty) break;
    }
}

static bool IsEligibleWindow(HWND hWnd) {
    if (!hWnd || !IsWindow(hWnd) || GetAncestor(hWnd, GA_ROOT) != hWnd) return false;

    LONG_PTR style = GetWindowLongPtrW(hWnd, GWL_STYLE);
    if ((style & WS_CHILD) || (style & WS_CAPTION) != WS_CAPTION) return false;

    LONG_PTR exStyle = GetWindowLongPtrW(hWnd, GWL_EXSTYLE);
    if (exStyle & WS_EX_TOOLWINDOW) return false;

    WCHAR cls[64]{};
    if (GetClassNameW(hWnd, cls, ARRAYSIZE(cls))) {
        if (_wcsicmp(cls, L"Shell_TrayWnd") == 0 ||
            _wcsicmp(cls, L"Shell_SecondaryTrayWnd") == 0 ||
            _wcsicmp(cls, L"Progman") == 0 ||
            _wcsicmp(cls, L"WorkerW") == 0 ||
            _wcsicmp(cls, L"XamlExplorerHostIslandWindow") == 0 ||
            _wcsicmp(cls, L"TaskListThumbnailWnd") == 0 ||
            _wcsicmp(cls, L"PhotoWidgetIosCardWnd") == 0) {
            return false;
        }
    }
    return true;
}

static void ApplyTitlebarEffect(HWND hWnd, bool restore) {
    if (!IsEligibleWindow(hWnd)) return;

    if (restore) {
        int backdropAuto = 0;  // DWMSBT_AUTO
        DwmSetWindowAttribute(hWnd, DWMWA_SYSTEMBACKDROP_TYPE, &backdropAuto, sizeof(backdropAuto));
        COLORREF defaultColor = DWMWA_COLOR_DEFAULT;
        DwmSetWindowAttribute(hWnd, DWMWA_CAPTION_COLOR, &defaultColor, sizeof(defaultColor));
        return;
    }

    BOOL dark = g_settings.darkMode ? TRUE : FALSE;
    DwmSetWindowAttribute(hWnd, DWMWA_USE_IMMERSIVE_DARK_MODE, &dark, sizeof(dark));

    if (g_settings.mode == BackdropMode::SolidColor) {
        int backdropNone = 1;  // DWMSBT_NONE
        DwmSetWindowAttribute(hWnd, DWMWA_SYSTEMBACKDROP_TYPE, &backdropNone, sizeof(backdropNone));
        DwmSetWindowAttribute(hWnd, DWMWA_CAPTION_COLOR, &g_settings.captionColorRef,
                              sizeof(g_settings.captionColorRef));
    } else {
        COLORREF defaultColor = DWMWA_COLOR_DEFAULT;
        DwmSetWindowAttribute(hWnd, DWMWA_CAPTION_COLOR, &defaultColor, sizeof(defaultColor));
        int backdrop = 3;  // DWMSBT_TRANSIENTWINDOW (Acrylic)
        if (g_settings.mode == BackdropMode::DwmMica) backdrop = 2;       // DWMSBT_MAINWINDOW
        else if (g_settings.mode == BackdropMode::DwmMicaAlt) backdrop = 4; // DWMSBT_TABBEDWINDOW
        DwmSetWindowAttribute(hWnd, DWMWA_SYSTEMBACKDROP_TYPE, &backdrop, sizeof(backdrop));
    }
}

struct EnumCtx {
    DWORD pid;
    bool restore;
};

static BOOL CALLBACK EnumApplyProc(HWND hWnd, LPARAM lp) {
    auto* c = reinterpret_cast<EnumCtx*>(lp);
    DWORD pid = 0;
    if (GetWindowThreadProcessId(hWnd, &pid) && pid == c->pid) {
        if (c->restore || IsWindowVisible(hWnd)) {
            ApplyTitlebarEffect(hWnd, c->restore);
        }
    }
    return TRUE;
}

static void ApplyToExistingProcessWindows(bool restore) {
    EnumCtx ctx{GetCurrentProcessId(), restore};
    EnumWindows(EnumApplyProc, reinterpret_cast<LPARAM>(&ctx));
}

using CreateWindowExW_t = decltype(&CreateWindowExW);
static CreateWindowExW_t CreateWindowExW_Original = nullptr;
static HWND WINAPI CreateWindowExW_Hook(
    DWORD dwExStyle, LPCWSTR lpClassName, LPCWSTR lpWindowName, DWORD dwStyle,
    int X, int Y, int nWidth, int nHeight, HWND hWndParent, HMENU hMenu,
    HINSTANCE hInstance, PVOID lpParam) {
    HWND hWnd = CreateWindowExW_Original(dwExStyle, lpClassName, lpWindowName, dwStyle,
                                         X, Y, nWidth, nHeight, hWndParent, hMenu,
                                         hInstance, lpParam);
    if (hWnd && !g_unloading && !g_settings.processExcluded) {
        ApplyTitlebarEffect(hWnd, false);
    }
    return hWnd;
}

using ShowWindow_t = decltype(&ShowWindow);
static ShowWindow_t ShowWindow_Original = nullptr;
static BOOL WINAPI ShowWindow_Hook(HWND hWnd, int nCmdShow) {
    if (nCmdShow != SW_HIDE && !g_unloading && !g_settings.processExcluded) {
        ApplyTitlebarEffect(hWnd, false);
    }
    return ShowWindow_Original(hWnd, nCmdShow);
}

}  // namespace

BOOL Wh_ModInit() {
    LoadSettings();
    if (g_settings.processExcluded) return TRUE;

    WindhawkUtils::SetFunctionHook(CreateWindowExW, CreateWindowExW_Hook,
                                   &CreateWindowExW_Original);
    WindhawkUtils::SetFunctionHook(ShowWindow, ShowWindow_Hook,
                                   &ShowWindow_Original);
    return TRUE;
}

void Wh_ModAfterInit() {
    if (!g_settings.processExcluded) {
        ApplyToExistingProcessWindows(false);
    }
}

void Wh_ModUninit() {
    g_unloading = true;
    ApplyToExistingProcessWindows(true);
}

void Wh_ModSettingsChanged() {
    LoadSettings();
    ApplyToExistingProcessWindows(g_settings.processExcluded);
}

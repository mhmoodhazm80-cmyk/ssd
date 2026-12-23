/*
 * Genius SSD Lab — Native Windows Win32 GUI
 * Auto-detects plugged-in SSDs every 2 seconds, opens with typewriter credit splash.
 */
#define _WIN32_WINNT 0x0601
#define UNICODE
#define _UNICODE

#include <windows.h>
#include <commctrl.h>
#include <stdio.h>
#include <wchar.h>
#include "../core/genius_core.h"

#define ID_COMBO_DRIVES  101
#define ID_BTN_REFRESH   102
#define ID_BTN_ANALYZE   103
#define ID_BTN_REPAIR    104
#define ID_BTN_REWRITE   105
#define ID_BTN_PARTITION 106
#define ID_EDIT_LOG      107
#define ID_PROGRESS      108
#define TIMER_SPLASH     201
#define TIMER_HOTPLUG    202

static HWND g_combo, g_log, g_prog, g_status;
static GeniusDriveInfo g_drives[GENIUS_MAX_DRIVES];
static int g_drive_count = 0;
static int g_splash_active = 1;
static int g_splash_chars = 0;
static const wchar_t *CREDIT_TEXT = L"\u062A\u0645 \u0635\u0646\u0639 \u0647\u0630\u0647 \u0645\u0646 \u0645\u062D\u0645\u0648\u062F \u062D\u0627\u0632\u0645";

static void append_log_w(const char *utf8) {
    if (!g_log || !utf8) return;
    wchar_t wbuf[1024];
    MultiByteToWideChar(CP_UTF8, 0, utf8, -1, wbuf, 1018);
    wbuf[1018] = L'\0';
    wcsncat(wbuf, L"\r\n", 1023 - wcslen(wbuf));
    int len = GetWindowTextLengthW(g_log);
    SendMessageW(g_log, EM_SETSEL, len, len);
    SendMessageW(g_log, EM_REPLACESEL, FALSE, (LPARAM)wbuf);
}

static void gui_log_cb(const char *line, void *ud) {
    (void)ud;
    append_log_w(line);
}

static void gui_prog_cb(int pct, const char *status, void *ud) {
    (void)ud;
    if (g_prog) SendMessageW(g_prog, PBM_SETPOS, pct, 0);
    if (g_status && status) {
        wchar_t w[256];
        MultiByteToWideChar(CP_UTF8, 0, status, -1, w, 255);
        SetWindowTextW(g_status, w);
    }
}

static void refresh_drives(int announce_new) {
    int prev = g_drive_count;
    g_drive_count = genius_enumerate_drives(g_drives, GENIUS_MAX_DRIVES);
    if (announce_new && g_drive_count == prev) return;
    SendMessageW(g_combo, CB_RESETCONTENT, 0, 0);
    for (int i = 0; i < g_drive_count; i++) {
        char line[320];
        snprintf(line, sizeof(line), "Disk %d | %s | %.1f GB | %s%s",
                 g_drives[i].index, g_drives[i].model,
                 (double)g_drives[i].size_bytes / (1024.0 * 1024.0 * 1024.0),
                 g_drives[i].bus, g_drives[i].is_os_disk ? " [OS PROTECTED]" : "");
        wchar_t wline[320];
        MultiByteToWideChar(CP_UTF8, 0, line, -1, wline, 319);
        SendMessageW(g_combo, CB_ADDSTRING, 0, (LPARAM)wline);
    }
    if (g_drive_count > 1) SendMessageW(g_combo, CB_SETCURSEL, 1, 0);
    else if (g_drive_count > 0) SendMessageW(g_combo, CB_SETCURSEL, 0, 0);

    if (announce_new && g_drive_count > prev) {
        append_log_w("[HOT-PLUG] New SSD detected! Click Analyze or Auto Repair.");
    }
}

static GeniusDriveInfo *selected_drive(void) {
    int sel = (int)SendMessageW(g_combo, CB_GETCURSEL, 0, 0);
    if (sel < 0 || sel >= g_drive_count) return NULL;
    return &g_drives[sel];
}

static void show_main_controls(int show) {
    int cmd = show ? SW_SHOW : SW_HIDE;
    ShowWindow(g_combo, cmd);
    ShowWindow(g_log, cmd);
    ShowWindow(g_prog, cmd);
    ShowWindow(g_status, cmd);
    for (int id = ID_BTN_REFRESH; id <= ID_BTN_PARTITION; id++) {
        HWND h = GetDlgItem(GetParent(g_combo), id);
        if (h) ShowWindow(h, cmd);
    }
}

static LRESULT CALLBACK WndProc(HWND hwnd, UINT msg, WPARAM wp, LPARAM lp) {
    switch (msg) {
    case WM_CREATE: {
        INITCOMMONCONTROLSEX ic = { sizeof(ic), ICC_PROGRESS_CLASS };
        InitCommonControlsEx(&ic);

        g_combo = CreateWindowW(L"COMBOBOX", NULL, WS_CHILD | CBS_DROPDOWNLIST | WS_VSCROLL,
                                20, 20, 620, 220, hwnd, (HMENU)ID_COMBO_DRIVES, NULL, NULL);
        CreateWindowW(L"BUTTON", L"Refresh Drives", WS_CHILD | BS_PUSHBUTTON,
                      655, 18, 125, 28, hwnd, (HMENU)ID_BTN_REFRESH, NULL, NULL);
        CreateWindowW(L"BUTTON", L"Deep Analyze", WS_CHILD | BS_PUSHBUTTON,
                      20, 60, 175, 34, hwnd, (HMENU)ID_BTN_ANALYZE, NULL, NULL);
        CreateWindowW(L"BUTTON", L"Auto Repair (54)", WS_CHILD | BS_PUSHBUTTON,
                      205, 60, 185, 34, hwnd, (HMENU)ID_BTN_REPAIR, NULL, NULL);
        CreateWindowW(L"BUTTON", L"Full Zero Rewrite", WS_CHILD | BS_PUSHBUTTON,
                      400, 60, 185, 34, hwnd, (HMENU)ID_BTN_REWRITE, NULL, NULL);
        CreateWindowW(L"BUTTON", L"Force GPT", WS_CHILD | BS_PUSHBUTTON,
                      595, 60, 185, 34, hwnd, (HMENU)ID_BTN_PARTITION, NULL, NULL);
        g_prog = CreateWindowW(PROGRESS_CLASSW, NULL, WS_CHILD | PBS_SMOOTH,
                               20, 106, 760, 22, hwnd, (HMENU)ID_PROGRESS, NULL, NULL);
        g_status = CreateWindowW(L"STATIC", L"Connect an SSD to begin...", WS_CHILD,
                                 20, 136, 760, 22, hwnd, NULL, NULL, NULL);
        g_log = CreateWindowW(L"EDIT", L"", WS_CHILD | WS_BORDER | WS_VSCROLL | ES_MULTILINE | ES_READONLY | ES_AUTOVSCROLL,
                              20, 166, 760, 310, hwnd, (HMENU)ID_EDIT_LOG, NULL, NULL);

        show_main_controls(0);
        SetTimer(hwnd, TIMER_SPLASH, 95, NULL);
        return 0;
    }
    case WM_TIMER:
        if (wp == TIMER_SPLASH && g_splash_active) {
            int total = (int)wcslen(CREDIT_TEXT);
            if (g_splash_chars < total) {
                g_splash_chars++;
                InvalidateRect(hwnd, NULL, TRUE);
            } else {
                KillTimer(hwnd, TIMER_SPLASH);
                g_splash_active = 0;
                show_main_controls(1);
                InvalidateRect(hwnd, NULL, TRUE);
                refresh_drives(0);
                append_log_w("Genius SSD Lab ready. Hot-plug monitor active.");
                SetTimer(hwnd, TIMER_HOTPLUG, 2000, NULL);
            }
        } else if (wp == TIMER_HOTPLUG) {
            refresh_drives(1);
        }
        return 0;

    case WM_PAINT: {
        PAINTSTRUCT ps;
        HDC hdc = BeginPaint(hwnd, &ps);
        RECT rc;
        GetClientRect(hwnd, &rc);
        if (g_splash_active) {
            HBRUSH bg = CreateSolidBrush(RGB(13, 17, 23));
            FillRect(hdc, &rc, bg);
            DeleteObject(bg);
            SetBkMode(hdc, TRANSPARENT);
            SetTextColor(hdc, RGB(96, 165, 250));
            HFONT f = CreateFontW(30, 0, 0, 0, FW_BOLD, FALSE, FALSE, FALSE,
                                  ARABIC_CHARSET, OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS,
                                  CLEARTYPE_QUALITY, DEFAULT_PITCH, L"Segoe UI");
            SelectObject(hdc, f);
            wchar_t shown[256] = {0};
            int ncopy = g_splash_chars < 254 ? g_splash_chars : 254;
            wcsncpy(shown, CREDIT_TEXT, (size_t)ncopy);
            shown[ncopy] = L'\0';
            DrawTextW(hdc, shown, -1, &rc, DT_CENTER | DT_VCENTER | DT_SINGLELINE | DT_RTLREADING);
            DeleteObject(f);
        }
        EndPaint(hwnd, &ps);
        return 0;
    }

    case WM_COMMAND: {
        GeniusDriveInfo *d = selected_drive();
        switch (LOWORD(wp)) {
        case ID_BTN_REFRESH:
            refresh_drives(0);
            break;
        case ID_BTN_ANALYZE:
            if (d) genius_analyze_drive(d, gui_log_cb, NULL);
            break;
        case ID_BTN_REPAIR:
            if (d && !d->is_os_disk) {
                if (MessageBoxW(hwnd, L"This will erase all data on the selected SSD. Continue?",
                                L"Genius SSD Lab", MB_YESNO | MB_ICONWARNING) == IDYES) {
                    genius_auto_repair_drive(d, "scripts", 0, gui_log_cb, gui_prog_cb, NULL);
                }
            }
            break;
        case ID_BTN_REWRITE:
            if (d && !d->is_os_disk) {
                if (MessageBoxW(hwnd, L"Full unbuffered 0x00 rewrite of the ENTIRE drive. Continue?",
                                L"Genius SSD Lab", MB_YESNO | MB_ICONWARNING) == IDYES) {
                    genius_full_rewrite(d, 0x00, 0, 64, gui_log_cb, gui_prog_cb, NULL);
                }
            }
            break;
        case ID_BTN_PARTITION:
            if (d && !d->is_os_disk) {
                genius_force_partition(d, 1, gui_log_cb, NULL);
            }
            break;
        }
        return 0;
    }
    case WM_DESTROY:
        PostQuitMessage(0);
        return 0;
    }
    return DefWindowProcW(hwnd, msg, wp, lp);
}

int WINAPI wWinMain(HINSTANCE hInst, HINSTANCE hPrev, LPWSTR cmdLine, int show) {
    (void)hPrev; (void)cmdLine;
    WNDCLASSW wc = {0};
    wc.lpfnWndProc = WndProc;
    wc.hInstance = hInst;
    wc.lpszClassName = L"GeniusSSDLabWin";
    wc.hbrBackground = (HBRUSH)(COLOR_WINDOW + 1);
    wc.hCursor = LoadCursor(NULL, IDC_ARROW);
    RegisterClassW(&wc);

    HWND hwnd = CreateWindowW(wc.lpszClassName, L"Genius SSD Lab",
                              WS_OVERLAPPEDWINDOW & ~WS_MAXIMIZEBOX,
                              CW_USEDEFAULT, CW_USEDEFAULT, 815, 535,
                              NULL, NULL, hInst, NULL);
    ShowWindow(hwnd, show);
    UpdateWindow(hwnd);

    MSG msg;
    while (GetMessageW(&msg, NULL, 0, 0)) {
        TranslateMessage(&msg);
        DispatchMessageW(&msg);
    }
    return 0;
}

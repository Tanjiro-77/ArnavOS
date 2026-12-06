/*
 * PROJECT:     ArnavSnap
 * LICENSE:     LGPL-2.1-or-later (https://spdx.org/licenses/LGPL-2.1-or-later)
 * PURPOSE:     Windows 11 Snap Layouts & Workspace Tiler for ArnavOS
 * COPYRIGHT:   Copyright 2026 Arnav Khari
 */

#include <windows.h>

#define IDC_SNAP_5050    101
#define IDC_SNAP_7030    102
#define IDC_SNAP_3COL    103
#define IDC_SNAP_1P2     104
#define IDC_SNAP_GRID4   105
#define IDC_SNAP_CASCADE 106
#define IDC_SNAP_MINALL  107

static HWND g_SelfHwnd = NULL;
static HFONT g_hFont = NULL;
static HFONT g_hTitleFont = NULL;
static HWND g_Wins[32];
static int g_WinCount = 0;

static BOOL CALLBACK CollectWinsProc(HWND hwnd, LPARAM lParam)
{
    if (hwnd == g_SelfHwnd) return TRUE;
    if (!IsWindowVisible(hwnd) || IsIconic(hwnd)) return TRUE;
    if (GetWindowLongW(hwnd, GWL_EXSTYLE) & WS_EX_TOOLWINDOW) return TRUE;
    WCHAR title[64];
    if (GetWindowTextW(hwnd, title, _countof(title)) <= 0) return TRUE;
    if (g_WinCount < 32)
        g_Wins[g_WinCount++] = hwnd;
    return TRUE;
}

static void GatherWindows(void)
{
    g_WinCount = 0;
    EnumWindows(CollectWinsProc, 0);
}

static void Snap5050(void)
{
    GatherWindows();
    if (g_WinCount == 0) return;
    RECT wa;
    SystemParametersInfoW(SPI_GETWORKAREA, 0, &wa, 0);
    int W = wa.right - wa.left;
    int H = wa.bottom - wa.top;
    int n = (g_WinCount > 2) ? 2 : g_WinCount;
    int w = W / n;
    for (int i = 0; i < n; ++i)
        SetWindowPos(g_Wins[i], NULL, wa.left + i * w, wa.top, w, H, SWP_NOZORDER | SWP_NOACTIVATE);
}

static void Snap7030(void)
{
    GatherWindows();
    if (g_WinCount == 0) return;
    RECT wa;
    SystemParametersInfoW(SPI_GETWORKAREA, 0, &wa, 0);
    int W = wa.right - wa.left;
    int H = wa.bottom - wa.top;
    int w1 = (g_WinCount == 1) ? W : (W * 7) / 10;
    SetWindowPos(g_Wins[0], NULL, wa.left, wa.top, w1, H, SWP_NOZORDER | SWP_NOACTIVATE);
    if (g_WinCount >= 2)
        SetWindowPos(g_Wins[1], NULL, wa.left + w1, wa.top, W - w1, H, SWP_NOZORDER | SWP_NOACTIVATE);
}

static void Snap3Col(void)
{
    GatherWindows();
    if (g_WinCount == 0) return;
    RECT wa;
    SystemParametersInfoW(SPI_GETWORKAREA, 0, &wa, 0);
    int W = wa.right - wa.left;
    int H = wa.bottom - wa.top;
    int n = (g_WinCount > 3) ? 3 : g_WinCount;
    int w = W / n;
    for (int i = 0; i < n; ++i)
        SetWindowPos(g_Wins[i], NULL, wa.left + i * w, wa.top, w, H, SWP_NOZORDER | SWP_NOACTIVATE);
}

static void Snap1Plus2(void)
{
    GatherWindows();
    if (g_WinCount == 0) return;
    RECT wa;
    SystemParametersInfoW(SPI_GETWORKAREA, 0, &wa, 0);
    int W = wa.right - wa.left;
    int H = wa.bottom - wa.top;
    int wLeft = (g_WinCount == 1) ? W : (W / 2);
    SetWindowPos(g_Wins[0], NULL, wa.left, wa.top, wLeft, H, SWP_NOZORDER | SWP_NOACTIVATE);
    if (g_WinCount == 2)
    {
        SetWindowPos(g_Wins[1], NULL, wa.left + wLeft, wa.top, W - wLeft, H, SWP_NOZORDER | SWP_NOACTIVATE);
    }
    else if (g_WinCount >= 3)
    {
        SetWindowPos(g_Wins[1], NULL, wa.left + wLeft, wa.top, W - wLeft, H / 2, SWP_NOZORDER | SWP_NOACTIVATE);
        SetWindowPos(g_Wins[2], NULL, wa.left + wLeft, wa.top + H / 2, W - wLeft, H - H / 2, SWP_NOZORDER | SWP_NOACTIVATE);
    }
}

static void SnapGrid4(void)
{
    GatherWindows();
    if (g_WinCount == 0) return;
    RECT wa;
    SystemParametersInfoW(SPI_GETWORKAREA, 0, &wa, 0);
    int W = wa.right - wa.left;
    int H = wa.bottom - wa.top;
    int n = (g_WinCount > 4) ? 4 : g_WinCount;
    int cw = (n >= 2) ? (W / 2) : W;
    int ch = (n >= 3) ? (H / 2) : H;
    for (int i = 0; i < n; ++i)
        SetWindowPos(g_Wins[i], NULL, wa.left + (i % 2) * cw, wa.top + (i / 2) * ch, cw, ch, SWP_NOZORDER | SWP_NOACTIVATE);
}

static void CascadeAll(void)
{
    GatherWindows();
    RECT wa;
    SystemParametersInfoW(SPI_GETWORKAREA, 0, &wa, 0);
    int w = (wa.right - wa.left) * 2 / 3;
    int h = (wa.bottom - wa.top) * 2 / 3;
    for (int i = 0; i < g_WinCount; ++i)
        SetWindowPos(g_Wins[i], NULL, wa.left + (i % 6) * 28, wa.top + (i % 6) * 28, w, h, SWP_NOZORDER | SWP_NOACTIVATE);
}

static void MinimizeAllWindows(void)
{
    GatherWindows();
    for (int i = 0; i < g_WinCount; ++i)
        ShowWindow(g_Wins[i], SW_MINIMIZE);
}

LRESULT CALLBACK WndProc(HWND hwnd, UINT msg, WPARAM wParam, LPARAM lParam)
{
    switch (msg)
    {
        case WM_CREATE:
            g_SelfHwnd = hwnd;
            g_hTitleFont = CreateFontW(15, 0, 0, 0, FW_SEMIBOLD, FALSE, FALSE, FALSE,
                                       DEFAULT_CHARSET, OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS,
                                       CLEARTYPE_QUALITY, DEFAULT_PITCH | FF_SWISS, L"Segoe UI");
            g_hFont = CreateFontW(13, 0, 0, 0, FW_NORMAL, FALSE, FALSE, FALSE,
                                  DEFAULT_CHARSET, OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS,
                                  CLEARTYPE_QUALITY, DEFAULT_PITCH | FF_SWISS, L"Segoe UI");
            {
                HWND hHdr = CreateWindowW(L"STATIC", L"Windows 11 Snap Layouts",
                                          WS_CHILD | WS_VISIBLE, 14, 10, 320, 22, hwnd, NULL, NULL, NULL);
                SendMessageW(hHdr, WM_SETFONT, (WPARAM)g_hTitleFont, TRUE);

                LPCWSTR labels[7] = {
                    L"50 / 50 Split", L"70 / 30 Focus", L"3 Columns",
                    L"1 Left + 2 Right", L"4-Window Grid", L"Cascade All",
                    L"Minimize All"
                };
                for (int i = 0; i < 6; ++i)
                {
                    int col = i % 2;
                    int row = i / 2;
                    HWND b = CreateWindowW(L"BUTTON", labels[i], WS_CHILD | WS_VISIBLE | BS_PUSHBUTTON,
                                           14 + col * 164, 38 + row * 40, 154, 32,
                                           hwnd, (HMENU)(INT_PTR)(IDC_SNAP_5050 + i), NULL, NULL);
                    SendMessageW(b, WM_SETFONT, (WPARAM)g_hFont, TRUE);
                }
                HWND bMin = CreateWindowW(L"BUTTON", labels[6], WS_CHILD | WS_VISIBLE | BS_PUSHBUTTON,
                                          14, 160, 318, 30, hwnd, (HMENU)IDC_SNAP_MINALL, NULL, NULL);
                SendMessageW(bMin, WM_SETFONT, (WPARAM)g_hFont, TRUE);
            }
            break;
        case WM_COMMAND:
            if (LOWORD(wParam) == IDC_SNAP_5050) Snap5050();
            else if (LOWORD(wParam) == IDC_SNAP_7030) Snap7030();
            else if (LOWORD(wParam) == IDC_SNAP_3COL) Snap3Col();
            else if (LOWORD(wParam) == IDC_SNAP_1P2) Snap1Plus2();
            else if (LOWORD(wParam) == IDC_SNAP_GRID4) SnapGrid4();
            else if (LOWORD(wParam) == IDC_SNAP_CASCADE) CascadeAll();
            else if (LOWORD(wParam) == IDC_SNAP_MINALL) MinimizeAllWindows();
            break;
        case WM_DESTROY:
            if (g_hTitleFont) DeleteObject(g_hTitleFont);
            if (g_hFont) DeleteObject(g_hFont);
            PostQuitMessage(0);
            break;
        default:
            return DefWindowProcW(hwnd, msg, wParam, lParam);
    }
    return 0;
}

int WINAPI wWinMain(HINSTANCE hInstance, HINSTANCE hPrevInstance, LPWSTR lpCmdLine, int nCmdShow)
{
    WNDCLASSW wc = {0};
    wc.lpfnWndProc = WndProc;
    wc.hInstance = hInstance;
    wc.hCursor = LoadCursor(NULL, IDC_ARROW);
    wc.hbrBackground = (HBRUSH)(COLOR_WINDOW + 1);
    wc.lpszClassName = L"ArnavSnapClass";
    RegisterClassW(&wc);

    HWND hwnd = CreateWindowExW(WS_EX_TOPMOST | WS_EX_TOOLWINDOW, L"ArnavSnapClass",
                                L"ArnavSnap - Windows 11 Snap Layouts",
                                WS_OVERLAPPED | WS_CAPTION | WS_SYSMENU | WS_VISIBLE,
                                100, 100, 362, 232, NULL, NULL, hInstance, NULL);
    ShowWindow(hwnd, nCmdShow);
    UpdateWindow(hwnd);

    MSG msg;
    while (GetMessageW(&msg, NULL, 0, 0))
    {
        TranslateMessage(&msg);
        DispatchMessageW(&msg);
    }
    return (int)msg.wParam;
}

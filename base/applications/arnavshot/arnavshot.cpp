/*
 * PROJECT:     ArnavShot
 * LICENSE:     LGPL-2.1-or-later (https://spdx.org/licenses/LGPL-2.1-or-later)
 * PURPOSE:     Windows 11 Snipping Tool + macOS Screenshot Utility
 * COPYRIGHT:   Copyright 2026 Arnav Khari
 */

#include <windows.h>
#include <stdio.h>

#define IDC_BTN_FULL    101
#define IDC_BTN_DELAY3  102
#define IDC_BTN_ACTIVE  103
#define IDC_BTN_OPEN    104
#define IDC_STATUS_TXT  105
#define IDT_DELAY_CAP   1

static HWND g_Self = NULL;
static HWND g_hStatus = NULL;
static HFONT g_hFont = NULL;
static WCHAR g_LastFile[MAX_PATH] = L"";

static BOOL SaveBitmapToFile(HBITMAP hBmp, int w, int h, LPCWSTR path)
{
    BITMAPINFO bi;
    ZeroMemory(&bi, sizeof(bi));
    bi.bmiHeader.biSize = sizeof(BITMAPINFOHEADER);
    bi.bmiHeader.biWidth = w;
    bi.bmiHeader.biHeight = h;
    bi.bmiHeader.biPlanes = 1;
    bi.bmiHeader.biBitCount = 24;
    bi.bmiHeader.biCompression = BI_RGB;

    DWORD stride = ((w * 3 + 3) / 4) * 4;
    DWORD imgSize = stride * h;
    BYTE* pixels = (BYTE*)HeapAlloc(GetProcessHeap(), 0, imgSize);
    if (!pixels) return FALSE;

    HDC hdc = GetDC(NULL);
    BOOL ok = GetDIBits(hdc, hBmp, 0, h, pixels, &bi, DIB_RGB_COLORS) != 0;
    ReleaseDC(NULL, hdc);

    if (ok)
    {
        HANDLE hf = CreateFileW(path, GENERIC_WRITE, 0, NULL, CREATE_ALWAYS, FILE_ATTRIBUTE_NORMAL, NULL);
        if (hf != INVALID_HANDLE_VALUE)
        {
            BITMAPFILEHEADER bfh;
            DWORD wr = 0;
            ZeroMemory(&bfh, sizeof(bfh));
            bfh.bfType = 0x4D42;
            bfh.bfOffBits = sizeof(BITMAPFILEHEADER) + sizeof(BITMAPINFOHEADER);
            bfh.bfSize = bfh.bfOffBits + imgSize;
            WriteFile(hf, &bfh, sizeof(bfh), &wr, NULL);
            WriteFile(hf, &bi.bmiHeader, sizeof(BITMAPINFOHEADER), &wr, NULL);
            WriteFile(hf, pixels, imgSize, &wr, NULL);
            CloseHandle(hf);
        }
        else ok = FALSE;
    }
    HeapFree(GetProcessHeap(), 0, pixels);
    return ok;
}

static void CaptureRectToDesktopAndClip(int x, int y, int w, int h)
{
    HDC hScreen = GetDC(NULL);
    HDC hMem = CreateCompatibleDC(hScreen);
    HBITMAP hBmp = CreateCompatibleBitmap(hScreen, w, h);
    HBITMAP hOld = (HBITMAP)SelectObject(hMem, hBmp);
    BitBlt(hMem, 0, 0, w, h, hScreen, x, y, SRCCOPY);
    SelectObject(hMem, hOld);
    DeleteDC(hMem);
    ReleaseDC(NULL, hScreen);

    SYSTEMTIME st;
    WCHAR desktop[MAX_PATH], msg[MAX_PATH + 64];
    GetLocalTime(&st);
    ExpandEnvironmentStringsW(L"%USERPROFILE%\\Desktop", desktop, _countof(desktop));
    _snwprintf(g_LastFile, _countof(g_LastFile) - 1,
               L"%s\\ArnavShot_%04u%02u%02u_%02u%02u%02u.bmp",
               desktop, st.wYear, st.wMonth, st.wDay, st.wHour, st.wMinute, st.wSecond);
    g_LastFile[_countof(g_LastFile) - 1] = L'\0';

    BOOL saved = SaveBitmapToFile(hBmp, w, h, g_LastFile);
    if (OpenClipboard(g_Self))
    {
        EmptyClipboard();
        SetClipboardData(CF_BITMAP, hBmp);
        CloseClipboard();
    }
    else
    {
        DeleteObject(hBmp);
    }

    _snwprintf(msg, _countof(msg) - 1,
               saved ? L"Captured (%dx%d) -> Clipboard & %s" : L"Copied to Clipboard (file save failed)",
               w, h, g_LastFile);
    msg[_countof(msg) - 1] = L'\0';
    SetWindowTextW(g_hStatus, msg);
}

static void DoFullCapture(void)
{
    ShowWindow(g_Self, SW_HIDE);
    Sleep(180);
    CaptureRectToDesktopAndClip(0, 0, GetSystemMetrics(SM_CXSCREEN), GetSystemMetrics(SM_CYSCREEN));
    ShowWindow(g_Self, SW_SHOW);
}

LRESULT CALLBACK WndProc(HWND hwnd, UINT msg, WPARAM wParam, LPARAM lParam)
{
    switch (msg)
    {
        case WM_CREATE:
            g_Self = hwnd;
            g_hFont = CreateFontW(14, 0, 0, 0, FW_NORMAL, FALSE, FALSE, FALSE,
                                  DEFAULT_CHARSET, OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS,
                                  CLEARTYPE_QUALITY, DEFAULT_PITCH | FF_SWISS, L"Segoe UI");
            {
                HWND b1 = CreateWindowW(L"BUTTON", L"Full Screen Snip", WS_CHILD | WS_VISIBLE | BS_DEFPUSHBUTTON,
                                        14, 14, 150, 34, hwnd, (HMENU)IDC_BTN_FULL, NULL, NULL);
                HWND b2 = CreateWindowW(L"BUTTON", L"3s Delay Snip", WS_CHILD | WS_VISIBLE | BS_PUSHBUTTON,
                                        172, 14, 140, 34, hwnd, (HMENU)IDC_BTN_DELAY3, NULL, NULL);
                HWND b3 = CreateWindowW(L"BUTTON", L"Foreground Win", WS_CHILD | WS_VISIBLE | BS_PUSHBUTTON,
                                        320, 14, 140, 34, hwnd, (HMENU)IDC_BTN_ACTIVE, NULL, NULL);
                HWND b4 = CreateWindowW(L"BUTTON", L"Open Last BMP", WS_CHILD | WS_VISIBLE | BS_PUSHBUTTON,
                                        468, 14, 120, 34, hwnd, (HMENU)IDC_BTN_OPEN, NULL, NULL);
                g_hStatus = CreateWindowW(L"STATIC", L"Ready - Snips copy to Clipboard and save to Desktop.",
                                          WS_CHILD | WS_VISIBLE, 14, 58, 574, 36, hwnd, (HMENU)IDC_STATUS_TXT, NULL, NULL);
                HWND ctrls[] = { b1, b2, b3, b4, g_hStatus };
                for (int i = 0; i < 5; ++i)
                    SendMessageW(ctrls[i], WM_SETFONT, (WPARAM)g_hFont, TRUE);
            }
            break;
        case WM_TIMER:
            if (wParam == IDT_DELAY_CAP)
            {
                KillTimer(hwnd, IDT_DELAY_CAP);
                DoFullCapture();
            }
            break;
        case WM_COMMAND:
            if (LOWORD(wParam) == IDC_BTN_FULL)
                DoFullCapture();
            else if (LOWORD(wParam) == IDC_BTN_DELAY3)
            {
                SetWindowTextW(g_hStatus, L"Capturing full screen in 3 seconds...");
                SetTimer(hwnd, IDT_DELAY_CAP, 3000, NULL);
            }
            else if (LOWORD(wParam) == IDC_BTN_ACTIVE)
            {
                ShowWindow(hwnd, SW_HIDE);
                Sleep(220);
                HWND fg = GetForegroundWindow();
                RECT rc;
                if (fg && GetWindowRect(fg, &rc) && (rc.right - rc.left) > 40)
                    CaptureRectToDesktopAndClip(rc.left, rc.top, rc.right - rc.left, rc.bottom - rc.top);
                else
                    CaptureRectToDesktopAndClip(0, 0, GetSystemMetrics(SM_CXSCREEN), GetSystemMetrics(SM_CYSCREEN));
                ShowWindow(hwnd, SW_SHOW);
            }
            else if (LOWORD(wParam) == IDC_BTN_OPEN && g_LastFile[0])
            {
                ShellExecuteW(hwnd, L"open", g_LastFile, NULL, NULL, SW_SHOWNORMAL);
            }
            break;
        case WM_DESTROY:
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
    wc.lpszClassName = L"ArnavShotClass";
    RegisterClassW(&wc);

    HWND hwnd = CreateWindowExW(WS_EX_TOOLWINDOW, L"ArnavShotClass",
                                L"ArnavShot - Snipping Tool & Screenshot",
                                WS_OVERLAPPED | WS_CAPTION | WS_SYSMENU | WS_VISIBLE,
                                120, 120, 616, 138, NULL, NULL, hInstance, NULL);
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

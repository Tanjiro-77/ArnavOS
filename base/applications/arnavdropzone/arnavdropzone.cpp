/*
 * PROJECT:     ArnavOS Dropzone
 * LICENSE:     LGPL-2.1-or-later (https://spdx.org/licenses/LGPL-2.1-or-later)
 * PURPOSE:     Drag-and-Drop File Shelf Utility
 * COPYRIGHT:   Copyright 2026 Arnav Khari
 */

#include <windows.h>
#include <shellapi.h>

#define IDC_FILE_LIST   101
#define IDC_CLEAR_BTN   102

static HWND g_hList = NULL;
static HFONT g_hFont = NULL;

LRESULT CALLBACK WndProc(HWND hwnd, UINT msg, WPARAM wParam, LPARAM lParam)
{
    switch (msg)
    {
        case WM_CREATE:
            DragAcceptFiles(hwnd, TRUE);
            g_hFont = CreateFontW(14, 0, 0, 0, FW_NORMAL, FALSE, FALSE, FALSE,
                                  DEFAULT_CHARSET, OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS,
                                  CLEARTYPE_QUALITY, DEFAULT_PITCH | FF_SWISS, L"Tahoma");
            {
                HWND hLbl = CreateWindowW(L"STATIC", L"Drop files here to hold them:",
                                          WS_CHILD | WS_VISIBLE,
                                          12, 10, 310, 20, hwnd, NULL, NULL, NULL);
                g_hList = CreateWindowExW(WS_EX_CLIENTEDGE, L"LISTBOX", NULL,
                                          WS_CHILD | WS_VISIBLE | WS_VSCROLL | LBS_NOINTEGRALHEIGHT,
                                          12, 34, 316, 150, hwnd, (HMENU)IDC_FILE_LIST, NULL, NULL);
                HWND hClr = CreateWindowW(L"BUTTON", L"Clear Shelf",
                                          WS_CHILD | WS_VISIBLE | BS_PUSHBUTTON,
                                          12, 192, 120, 28, hwnd, (HMENU)IDC_CLEAR_BTN, NULL, NULL);
                SendMessageW(hLbl, WM_SETFONT, (WPARAM)g_hFont, TRUE);
                SendMessageW(g_hList, WM_SETFONT, (WPARAM)g_hFont, TRUE);
                SendMessageW(hClr, WM_SETFONT, (WPARAM)g_hFont, TRUE);
            }
            break;
        case WM_DROPFILES:
        {
            HDROP hDrop = (HDROP)wParam;
            UINT count = DragQueryFileW(hDrop, 0xFFFFFFFF, NULL, 0);
            for (UINT i = 0; i < count; ++i)
            {
                WCHAR path[MAX_PATH];
                if (DragQueryFileW(hDrop, i, path, _countof(path)))
                    SendMessageW(g_hList, LB_ADDSTRING, 0, (LPARAM)path);
            }
            DragFinish(hDrop);
            break;
        }
        case WM_COMMAND:
            if (LOWORD(wParam) == IDC_CLEAR_BTN)
                SendMessageW(g_hList, LB_RESETCONTENT, 0, 0);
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
    wc.lpszClassName = L"ArnavDropzoneClass";

    RegisterClassW(&wc);

    HWND hwnd = CreateWindowExW(
        WS_EX_TOOLWINDOW | WS_EX_TOPMOST,
        L"ArnavDropzoneClass",
        L"ArnavOS Dropzone",
        WS_OVERLAPPED | WS_CAPTION | WS_SYSMENU | WS_VISIBLE,
        24, 270, 356, 266,
        NULL, NULL, hInstance, NULL);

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

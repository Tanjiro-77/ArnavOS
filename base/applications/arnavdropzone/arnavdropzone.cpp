/*
 * PROJECT:     ArnavOS Dropzone
 * LICENSE:     LGPL-2.1-or-later (https://spdx.org/licenses/LGPL-2.1-or-later)
 * PURPOSE:     Drag-and-Drop File Shelf with Open, Copy, and Clear actions
 * COPYRIGHT:   Copyright 2026 Arnav Khari
 */

#include <windows.h>
#include <shellapi.h>
#include <stdio.h>

#define IDC_FILE_LIST   101
#define IDC_OPEN_BTN    102
#define IDC_COPY_BTN    103
#define IDC_AI_BTN      104
#define IDC_CLEAR_BTN   105

typedef LPCWSTR (*PFN_AIQUERY)(LPCWSTR lpPrompt);

static HWND g_hList = NULL;
static HFONT g_hFont = NULL;

static BOOL GetSelectedPath(WCHAR* path, DWORD cch)
{
    LRESULT idx = SendMessageW(g_hList, LB_GETCURSEL, 0, 0);
    if (idx == LB_ERR) return FALSE;
    LRESULT len = SendMessageW(g_hList, LB_GETTEXTLEN, idx, 0);
    if (len <= 0 || (DWORD)len >= cch) return FALSE;
    SendMessageW(g_hList, LB_GETTEXT, idx, (LPARAM)path);
    return TRUE;
}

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
                HWND hLbl = CreateWindowW(L"STATIC", L"Drop files here to hold, open, or copy paths:",
                                          WS_CHILD | WS_VISIBLE,
                                          12, 10, 324, 20, hwnd, NULL, NULL, NULL);
                g_hList = CreateWindowExW(WS_EX_CLIENTEDGE, L"LISTBOX", NULL,
                                          WS_CHILD | WS_VISIBLE | WS_VSCROLL | LBS_NOTIFY | LBS_NOINTEGRALHEIGHT,
                                          12, 34, 324, 150, hwnd, (HMENU)IDC_FILE_LIST, NULL, NULL);
                HWND hOpen = CreateWindowW(L"BUTTON", L"Open",
                                           WS_CHILD | WS_VISIBLE | BS_PUSHBUTTON,
                                           12, 192, 74, 28, hwnd, (HMENU)IDC_OPEN_BTN, NULL, NULL);
                HWND hCopy = CreateWindowW(L"BUTTON", L"Copy",
                                           WS_CHILD | WS_VISIBLE | BS_PUSHBUTTON,
                                           92, 192, 74, 28, hwnd, (HMENU)IDC_COPY_BTN, NULL, NULL);
                HWND hAi = CreateWindowW(L"BUTTON", L"Ask AI",
                                         WS_CHILD | WS_VISIBLE | BS_PUSHBUTTON,
                                         172, 192, 86, 28, hwnd, (HMENU)IDC_AI_BTN, NULL, NULL);
                HWND hClr = CreateWindowW(L"BUTTON", L"Clear",
                                          WS_CHILD | WS_VISIBLE | BS_PUSHBUTTON,
                                          264, 192, 72, 28, hwnd, (HMENU)IDC_CLEAR_BTN, NULL, NULL);

                HWND ctrls[] = { hLbl, g_hList, hOpen, hCopy, hAi, hClr };
                for (int i = 0; i < 6; ++i)
                    SendMessageW(ctrls[i], WM_SETFONT, (WPARAM)g_hFont, TRUE);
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
        {
            WCHAR path[MAX_PATH];
            if (LOWORD(wParam) == IDC_CLEAR_BTN)
            {
                SendMessageW(g_hList, LB_RESETCONTENT, 0, 0);
            }
            else if (LOWORD(wParam) == IDC_OPEN_BTN && GetSelectedPath(path, _countof(path)))
            {
                WCHAR args[MAX_PATH + 16];
                _snwprintf(args, _countof(args) - 1, L"/select,\"%s\"", path);
                args[_countof(args) - 1] = L'\0';
                ShellExecuteW(hwnd, L"open", L"filebrowser.exe", args, NULL, SW_SHOWNORMAL);
            }
            else if (LOWORD(wParam) == IDC_AI_BTN && GetSelectedPath(path, _countof(path)))
            {
                WCHAR prompt[640];
                _snwprintf(prompt, _countof(prompt) - 1, L"Explain what this file is and how to use it: %s", path);
                prompt[_countof(prompt) - 1] = L'\0';
                HMODULE hAi = LoadLibraryW(L"aiapi.dll");
                if (hAi)
                {
                    PFN_AIQUERY pfn = (PFN_AIQUERY)GetProcAddress(hAi, "AiQuery");
                    LPCWSTR ans = pfn ? pfn(prompt) : NULL;
                    MessageBoxW(hwnd, ans ? ans : L"No response from ArnavAI.", L"ArnavDropzone AI", MB_OK | MB_ICONINFORMATION);
                    FreeLibrary(hAi);
                }
            }
            else if (LOWORD(wParam) == IDC_COPY_BTN && GetSelectedPath(path, _countof(path)))
            {
                SIZE_T bytes = (wcslen(path) + 1) * sizeof(WCHAR);
                HGLOBAL hMem = GlobalAlloc(GMEM_MOVEABLE, bytes);
                if (hMem)
                {
                    LPWSTR pMem = (LPWSTR)GlobalLock(hMem);
                    if (pMem)
                    {
                        memcpy(pMem, path, bytes);
                        GlobalUnlock(hMem);
                        if (OpenClipboard(hwnd))
                        {
                            EmptyClipboard();
                            SetClipboardData(CF_UNICODETEXT, hMem);
                            CloseClipboard();
                            break;
                        }
                    }
                    GlobalFree(hMem);
                }
            }
            break;
        }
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
        20, 260, 364, 266,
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

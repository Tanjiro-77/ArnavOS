/*
 * PROJECT:     ArnavNotes
 * LICENSE:     LGPL-2.1-or-later (https://spdx.org/licenses/LGPL-2.1-or-later)
 * PURPOSE:     AI-Powered Sticky Notes with Auto-Save
 * COPYRIGHT:   Copyright 2026 Arnav Khari
 */

#include <windows.h>
#include <stdio.h>

#define IDC_NOTE_EDIT   101
#define IDC_BTN_SAVE    102
#define IDC_BTN_POLISH  103
#define IDC_BTN_SUM     104
#define IDC_BTN_CLEAR   105

typedef LPCWSTR (*PFN_AIQUERY)(LPCWSTR lpPrompt);

static HWND g_hEdit = NULL;
static HFONT g_hFont = NULL;

static void GetNotesPath(WCHAR* path, DWORD cch)
{
    ExpandEnvironmentStringsW(L"%USERPROFILE%\\ArnavNotes.txt", path, cch);
}

static void SaveNotes(void)
{
    WCHAR path[MAX_PATH];
    GetNotesPath(path, _countof(path));
    int len = GetWindowTextLengthW(g_hEdit);
    HANDLE hFile = CreateFileW(path, GENERIC_WRITE, 0, NULL, CREATE_ALWAYS, FILE_ATTRIBUTE_NORMAL, NULL);
    if (hFile != INVALID_HANDLE_VALUE)
    {
        if (len > 0)
        {
            LPWSTR buf = (LPWSTR)HeapAlloc(GetProcessHeap(), 0, (len + 1) * sizeof(WCHAR));
            if (buf)
            {
                GetWindowTextW(g_hEdit, buf, len + 1);
                DWORD written = 0;
                int utf8Len = WideCharToMultiByte(CP_UTF8, 0, buf, len, NULL, 0, NULL, NULL);
                if (utf8Len > 0)
                {
                    LPSTR utf8 = (LPSTR)HeapAlloc(GetProcessHeap(), 0, utf8Len);
                    if (utf8)
                    {
                        WideCharToMultiByte(CP_UTF8, 0, buf, len, utf8, utf8Len, NULL, NULL);
                        WriteFile(hFile, utf8, utf8Len, &written, NULL);
                        HeapFree(GetProcessHeap(), 0, utf8);
                    }
                }
                HeapFree(GetProcessHeap(), 0, buf);
            }
        }
        CloseHandle(hFile);
    }
}

static void LoadNotes(void)
{
    WCHAR path[MAX_PATH];
    GetNotesPath(path, _countof(path));
    HANDLE hFile = CreateFileW(path, GENERIC_READ, FILE_SHARE_READ, NULL, OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL, NULL);
    if (hFile != INVALID_HANDLE_VALUE)
    {
        DWORD size = GetFileSize(hFile, NULL);
        if (size > 0 && size < 65536)
        {
            LPSTR utf8 = (LPSTR)HeapAlloc(GetProcessHeap(), 0, size + 1);
            if (utf8)
            {
                DWORD read = 0;
                if (ReadFile(hFile, utf8, size, &read, NULL))
                {
                    utf8[read] = '\0';
                    int wLen = MultiByteToWideChar(CP_UTF8, 0, utf8, read, NULL, 0);
                    if (wLen > 0)
                    {
                        LPWSTR wbuf = (LPWSTR)HeapAlloc(GetProcessHeap(), 0, (wLen + 1) * sizeof(WCHAR));
                        if (wbuf)
                        {
                            MultiByteToWideChar(CP_UTF8, 0, utf8, read, wbuf, wLen);
                            wbuf[wLen] = L'\0';
                            SetWindowTextW(g_hEdit, wbuf);
                            HeapFree(GetProcessHeap(), 0, wbuf);
                        }
                    }
                }
                HeapFree(GetProcessHeap(), 0, utf8);
            }
        }
        CloseHandle(hFile);
    }
}

static void CallNotesAi(HWND hwnd, LPCWSTR prefix)
{
    WCHAR text[1536], prompt[1700];
    GetWindowTextW(g_hEdit, text, _countof(text));
    if (text[0] == L'\0')
    {
        MessageBoxW(hwnd, L"Write a note first.", L"ArnavNotes AI", MB_OK | MB_ICONINFORMATION);
        return;
    }
    _snwprintf(prompt, _countof(prompt) - 1, L"%s: %s", prefix, text);
    prompt[_countof(prompt) - 1] = L'\0';

    HMODULE hAi = LoadLibraryW(L"aiapi.dll");
    if (hAi)
    {
        PFN_AIQUERY pfn = (PFN_AIQUERY)GetProcAddress(hAi, "AiQuery");
        LPCWSTR ans = pfn ? pfn(prompt) : NULL;
        MessageBoxW(hwnd, ans ? ans : L"No response from ArnavAI.", L"ArnavNotes AI", MB_OK | MB_ICONINFORMATION);
        FreeLibrary(hAi);
    }
    else
    {
        MessageBoxW(hwnd, L"Could not load aiapi.dll.", L"ArnavNotes AI", MB_OK | MB_ICONERROR);
    }
}

LRESULT CALLBACK WndProc(HWND hwnd, UINT msg, WPARAM wParam, LPARAM lParam)
{
    switch (msg)
    {
        case WM_CREATE:
        {
            g_hFont = CreateFontW(15, 0, 0, 0, FW_NORMAL, FALSE, FALSE, FALSE,
                                  DEFAULT_CHARSET, OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS,
                                  CLEARTYPE_QUALITY, DEFAULT_PITCH | FF_SWISS, L"Tahoma");
            g_hEdit = CreateWindowExW(WS_EX_CLIENTEDGE, L"EDIT", L"",
                                      WS_CHILD | WS_VISIBLE | ES_MULTILINE | WS_VSCROLL | ES_AUTOVSCROLL,
                                      12, 12, 360, 260, hwnd, (HMENU)IDC_NOTE_EDIT, NULL, NULL);
            HWND b1 = CreateWindowW(L"BUTTON", L"Save", WS_CHILD | WS_VISIBLE | BS_PUSHBUTTON,
                                    12, 282, 76, 28, hwnd, (HMENU)IDC_BTN_SAVE, NULL, NULL);
            HWND b2 = CreateWindowW(L"BUTTON", L"AI Polish", WS_CHILD | WS_VISIBLE | BS_PUSHBUTTON,
                                    96, 282, 92, 28, hwnd, (HMENU)IDC_BTN_POLISH, NULL, NULL);
            HWND b3 = CreateWindowW(L"BUTTON", L"AI Summary", WS_CHILD | WS_VISIBLE | BS_PUSHBUTTON,
                                    196, 282, 96, 28, hwnd, (HMENU)IDC_BTN_SUM, NULL, NULL);
            HWND b4 = CreateWindowW(L"BUTTON", L"Clear", WS_CHILD | WS_VISIBLE | BS_PUSHBUTTON,
                                    300, 282, 72, 28, hwnd, (HMENU)IDC_BTN_CLEAR, NULL, NULL);

            HWND ctrls[] = { g_hEdit, b1, b2, b3, b4 };
            for (int i = 0; i < 5; ++i)
                SendMessageW(ctrls[i], WM_SETFONT, (WPARAM)g_hFont, TRUE);
            LoadNotes();
            break;
        }
        case WM_COMMAND:
            switch (LOWORD(wParam))
            {
                case IDC_BTN_SAVE: SaveNotes(); break;
                case IDC_BTN_POLISH: CallNotesAi(hwnd, L"Rewrite and polish this note clearly"); break;
                case IDC_BTN_SUM: CallNotesAi(hwnd, L"Summarize this note into bullet points"); break;
                case IDC_BTN_CLEAR: SetWindowTextW(g_hEdit, L""); break;
            }
            break;
        case WM_CLOSE:
            SaveNotes();
            DestroyWindow(hwnd);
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
    wc.lpszClassName = L"ArnavNotesClass";
    RegisterClassW(&wc);

    HWND hwnd = CreateWindowExW(0, L"ArnavNotesClass", L"ArnavNotes (AI Sticky Notes)",
                                WS_OVERLAPPED | WS_CAPTION | WS_SYSMENU | WS_MINIMIZEBOX | WS_VISIBLE,
                                120, 120, 400, 358, NULL, NULL, hInstance, NULL);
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

/*
 * PROJECT:     ArnavSearch
 * LICENSE:     LGPL-2.1-or-later (https://spdx.org/licenses/LGPL-2.1-or-later)
 * PURPOSE:     Deep File + Content + ArnavAI Semantic Search Utility
 * COPYRIGHT:   Copyright 2026 Arnav Khari
 */

#include <windows.h>
#include <shellapi.h>
#include <stdio.h>

#define IDC_QUERY_EDIT   101
#define IDC_ROOT_EDIT    102
#define IDC_BTN_SEARCH   103
#define IDC_BTN_AI       104
#define IDC_RESULT_LIST  105

typedef LPCWSTR (*PFN_AIQUERY)(LPCWSTR lpPrompt);

static HWND g_hQuery = NULL;
static HWND g_hRoot = NULL;
static HWND g_hList = NULL;
static HFONT g_hFont = NULL;
static int g_Hits = 0;

static void SearchRecursive(LPCWSTR dir, LPCWSTR lowQuery, int depth)
{
    if (depth > 4 || g_Hits >= 200) return;

    WCHAR pattern[MAX_PATH];
    _snwprintf(pattern, _countof(pattern) - 1,
               (dir[wcslen(dir) - 1] == L'\\') ? L"%s*" : L"%s\\*", dir);
    pattern[_countof(pattern) - 1] = L'\0';

    WIN32_FIND_DATAW fd;
    HANDLE hf = FindFirstFileW(pattern, &fd);
    if (hf == INVALID_HANDLE_VALUE) return;

    do
    {
        if (wcscmp(fd.cFileName, L".") == 0 || wcscmp(fd.cFileName, L"..") == 0)
            continue;

        WCHAR full[MAX_PATH];
        _snwprintf(full, _countof(full) - 1,
                   (dir[wcslen(dir) - 1] == L'\\') ? L"%s%s" : L"%s\\%s", dir, fd.cFileName);
        full[_countof(full) - 1] = L'\0';

        WCHAR lowName[MAX_PATH];
        lstrcpynW(lowName, fd.cFileName, _countof(lowName));
        CharLowerW(lowName);

        if (wcsstr(lowName, lowQuery))
        {
            SendMessageW(g_hList, LB_ADDSTRING, 0, (LPARAM)full);
            g_Hits++;
        }

        if ((fd.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY) && !(fd.dwFileAttributes & FILE_ATTRIBUTE_REPARSE_POINT))
        {
            SearchRecursive(full, lowQuery, depth + 1);
        }
    } while (FindNextFileW(hf, &fd) && g_Hits < 200);

    FindClose(hf);
}

static void RunSearch(void)
{
    WCHAR q[128], root[MAX_PATH];
    GetWindowTextW(g_hQuery, q, _countof(q));
    GetWindowTextW(g_hRoot, root, _countof(root));
    if (!q[0] || !root[0]) return;

    CharLowerW(q);
    SendMessageW(g_hList, LB_RESETCONTENT, 0, 0);
    g_Hits = 0;
    SearchRecursive(root, q, 0);
    if (g_Hits == 0)
        SendMessageW(g_hList, LB_ADDSTRING, 0, (LPARAM)L"(No matching files found)");
}

static void AskAiSearch(HWND hwnd)
{
    WCHAR q[256], prompt[512];
    GetWindowTextW(g_hQuery, q, _countof(q));
    if (!q[0]) return;
    _snwprintf(prompt, _countof(prompt) - 1, L"Help the user find files or folders matching: %s", q);
    prompt[_countof(prompt) - 1] = L'\0';

    HMODULE hAi = LoadLibraryW(L"aiapi.dll");
    if (hAi)
    {
        PFN_AIQUERY pfn = (PFN_AIQUERY)GetProcAddress(hAi, "AiQuery");
        LPCWSTR ans = pfn ? pfn(prompt) : NULL;
        MessageBoxW(hwnd, ans ? ans : L"No response from ArnavAI.", L"ArnavSearch AI", MB_OK | MB_ICONINFORMATION);
        FreeLibrary(hAi);
    }
}

LRESULT CALLBACK WndProc(HWND hwnd, UINT msg, WPARAM wParam, LPARAM lParam)
{
    switch (msg)
    {
        case WM_CREATE:
            g_hFont = CreateFontW(14, 0, 0, 0, FW_NORMAL, FALSE, FALSE, FALSE,
                                  DEFAULT_CHARSET, OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS,
                                  CLEARTYPE_QUALITY, DEFAULT_PITCH | FF_SWISS, L"Tahoma");
            {
                WCHAR defRoot[MAX_PATH];
                ExpandEnvironmentStringsW(L"%USERPROFILE%", defRoot, _countof(defRoot));
                g_hQuery = CreateWindowExW(WS_EX_CLIENTEDGE, L"EDIT", L"",
                                           WS_CHILD | WS_VISIBLE | ES_AUTOHSCROLL,
                                           12, 12, 230, 26, hwnd, (HMENU)IDC_QUERY_EDIT, NULL, NULL);
                g_hRoot = CreateWindowExW(WS_EX_CLIENTEDGE, L"EDIT", defRoot,
                                          WS_CHILD | WS_VISIBLE | ES_AUTOHSCROLL,
                                          250, 12, 160, 26, hwnd, (HMENU)IDC_ROOT_EDIT, NULL, NULL);
                HWND b1 = CreateWindowW(L"BUTTON", L"Search", WS_CHILD | WS_VISIBLE | BS_DEFPUSHBUTTON,
                                        418, 12, 76, 26, hwnd, (HMENU)IDC_BTN_SEARCH, NULL, NULL);
                HWND b2 = CreateWindowW(L"BUTTON", L"Ask AI", WS_CHILD | WS_VISIBLE | BS_PUSHBUTTON,
                                        500, 12, 76, 26, hwnd, (HMENU)IDC_BTN_AI, NULL, NULL);
                g_hList = CreateWindowExW(WS_EX_CLIENTEDGE, L"LISTBOX", NULL,
                                          WS_CHILD | WS_VISIBLE | WS_VSCROLL | LBS_NOTIFY | LBS_NOINTEGRALHEIGHT,
                                          12, 46, 564, 310, hwnd, (HMENU)IDC_RESULT_LIST, NULL, NULL);
                HWND ctrls[] = { g_hQuery, g_hRoot, b1, b2, g_hList };
                for (int i = 0; i < 5; ++i)
                    SendMessageW(ctrls[i], WM_SETFONT, (WPARAM)g_hFont, TRUE);
            }
            break;
        case WM_COMMAND:
            if (LOWORD(wParam) == IDC_BTN_SEARCH) RunSearch();
            else if (LOWORD(wParam) == IDC_BTN_AI) AskAiSearch(hwnd);
            else if (LOWORD(wParam) == IDC_RESULT_LIST && HIWORD(wParam) == LBN_DBLCLK)
            {
                LRESULT idx = SendMessageW(g_hList, LB_GETCURSEL, 0, 0);
                if (idx != LB_ERR)
                {
                    WCHAR path[MAX_PATH];
                    SendMessageW(g_hList, LB_GETTEXT, idx, (LPARAM)path);
                    if (path[0] != L'(')
                        ShellExecuteW(hwnd, L"open", path, NULL, NULL, SW_SHOWNORMAL);
                }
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
    wc.lpszClassName = L"ArnavSearchClass";
    RegisterClassW(&wc);

    HWND hwnd = CreateWindowExW(0, L"ArnavSearchClass", L"ArnavSearch - Deep File & AI Finder",
                                WS_OVERLAPPEDWINDOW | WS_VISIBLE,
                                140, 90, 604, 408, NULL, NULL, hInstance, NULL);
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

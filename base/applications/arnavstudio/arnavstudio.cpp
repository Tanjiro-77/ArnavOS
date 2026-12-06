/*
 * PROJECT:     ArnavStudio
 * LICENSE:     LGPL-2.1-or-later (https://spdx.org/licenses/LGPL-2.1-or-later)
 * PURPOSE:     Built-in AI Code & Batch Script Studio for ArnavOS
 * COPYRIGHT:   Copyright 2026 Arnav Khari
 */

#include <windows.h>
#include <stdio.h>

#define IDC_CODE_EDIT    101
#define IDC_OUT_EDIT     102
#define IDC_BTN_RUN      103
#define IDC_BTN_EXPLAIN  104
#define IDC_BTN_FIX      105

typedef LPCWSTR (*PFN_AIQUERY)(LPCWSTR lpPrompt);

static HWND g_hCode = NULL;
static HWND g_hOut = NULL;
static HFONT g_hFont = NULL;

static void CallStudioAi(LPCWSTR prefix)
{
    WCHAR code[1536], prompt[1700];
    GetWindowTextW(g_hCode, code, _countof(code));
    if (!code[0]) return;

    _snwprintf(prompt, _countof(prompt) - 1, L"%s:\n%s", prefix, code);
    prompt[_countof(prompt) - 1] = L'\0';

    HMODULE hAi = LoadLibraryW(L"aiapi.dll");
    if (hAi)
    {
        PFN_AIQUERY pfn = (PFN_AIQUERY)GetProcAddress(hAi, "AiQuery");
        LPCWSTR ans = pfn ? pfn(prompt) : NULL;
        SetWindowTextW(g_hOut, ans ? ans : L"(No response from ArnavAI)");
        FreeLibrary(hAi);
    }
}

static void RunBatchScript(void)
{
    WCHAR tempPath[MAX_PATH], scriptPath[MAX_PATH], cmdLine[MAX_PATH + 32];
    GetTempPathW(_countof(tempPath), tempPath);
    _snwprintf(scriptPath, _countof(scriptPath) - 1, L"%sarnavstudio_run.cmd", tempPath);
    scriptPath[_countof(scriptPath) - 1] = L'\0';

    int len = GetWindowTextLengthW(g_hCode);
    if (len <= 0) return;
    LPWSTR wbuf = (LPWSTR)HeapAlloc(GetProcessHeap(), 0, (len + 1) * sizeof(WCHAR));
    if (!wbuf) return;
    GetWindowTextW(g_hCode, wbuf, len + 1);

    HANDLE hf = CreateFileW(scriptPath, GENERIC_WRITE, 0, NULL, CREATE_ALWAYS, FILE_ATTRIBUTE_NORMAL, NULL);
    if (hf != INVALID_HANDLE_VALUE)
    {
        int aLen = WideCharToMultiByte(CP_ACP, 0, wbuf, len, NULL, 0, NULL, NULL);
        if (aLen > 0)
        {
            LPSTR abuf = (LPSTR)HeapAlloc(GetProcessHeap(), 0, aLen);
            if (abuf)
            {
                DWORD wr = 0;
                WideCharToMultiByte(CP_ACP, 0, wbuf, len, abuf, aLen, NULL, NULL);
                WriteFile(hf, abuf, aLen, &wr, NULL);
                HeapFree(GetProcessHeap(), 0, abuf);
            }
        }
        CloseHandle(hf);
    }
    HeapFree(GetProcessHeap(), 0, wbuf);

    _snwprintf(cmdLine, _countof(cmdLine) - 1, L"cmd.exe /c \"%s\" 2>&1", scriptPath);
    cmdLine[_countof(cmdLine) - 1] = L'\0';
    SetWindowTextW(g_hOut, L"");

    FILE* fp = _wpopen(cmdLine, L"rt");
    if (fp)
    {
        char line[512];
        WCHAR wline[512];
        while (fgets(line, sizeof(line), fp))
        {
            MultiByteToWideChar(CP_ACP, 0, line, -1, wline, _countof(wline));
            int cur = GetWindowTextLengthW(g_hOut);
            SendMessageW(g_hOut, EM_SETSEL, cur, cur);
            SendMessageW(g_hOut, EM_REPLACESEL, FALSE, (LPARAM)wline);
        }
        _pclose(fp);
    }
}

LRESULT CALLBACK WndProc(HWND hwnd, UINT msg, WPARAM wParam, LPARAM lParam)
{
    switch (msg)
    {
        case WM_CREATE:
            g_hFont = CreateFontW(14, 0, 0, 0, FW_NORMAL, FALSE, FALSE, FALSE,
                                  DEFAULT_CHARSET, OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS,
                                  CLEARTYPE_QUALITY, FIXED_PITCH | FF_MODERN, L"Consolas");
            g_hCode = CreateWindowExW(WS_EX_CLIENTEDGE, L"EDIT",
                                      L"@echo off\r\necho Hello from ArnavStudio!\r\nsysteminfo | findstr /B \"OS\"",
                                      WS_CHILD | WS_VISIBLE | ES_MULTILINE | WS_VSCROLL | ES_AUTOVSCROLL,
                                      12, 12, 600, 190, hwnd, (HMENU)IDC_CODE_EDIT, NULL, NULL);
            {
                HWND b1 = CreateWindowW(L"BUTTON", L"Run Script", WS_CHILD | WS_VISIBLE | BS_DEFPUSHBUTTON,
                                        12, 210, 140, 28, hwnd, (HMENU)IDC_BTN_RUN, NULL, NULL);
                HWND b2 = CreateWindowW(L"BUTTON", L"AI Explain", WS_CHILD | WS_VISIBLE | BS_PUSHBUTTON,
                                        160, 210, 140, 28, hwnd, (HMENU)IDC_BTN_EXPLAIN, NULL, NULL);
                HWND b3 = CreateWindowW(L"BUTTON", L"AI Fix / Improve", WS_CHILD | WS_VISIBLE | BS_PUSHBUTTON,
                                        308, 210, 160, 28, hwnd, (HMENU)IDC_BTN_FIX, NULL, NULL);
                g_hOut = CreateWindowExW(WS_EX_CLIENTEDGE, L"EDIT", L"Output / ArnavAI response appears here...",
                                         WS_CHILD | WS_VISIBLE | ES_MULTILINE | ES_READONLY | WS_VSCROLL | ES_AUTOVSCROLL,
                                         12, 246, 600, 180, hwnd, (HMENU)IDC_OUT_EDIT, NULL, NULL);
                HWND ctrls[] = { g_hCode, b1, b2, b3, g_hOut };
                for (int i = 0; i < 5; ++i)
                    SendMessageW(ctrls[i], WM_SETFONT, (WPARAM)g_hFont, TRUE);
            }
            break;
        case WM_COMMAND:
            if (LOWORD(wParam) == IDC_BTN_RUN) RunBatchScript();
            else if (LOWORD(wParam) == IDC_BTN_EXPLAIN) CallStudioAi(L"Explain this script line by line");
            else if (LOWORD(wParam) == IDC_BTN_FIX) CallStudioAi(L"Improve and find bugs in this script");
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
    wc.lpszClassName = L"ArnavStudioClass";
    RegisterClassW(&wc);

    HWND hwnd = CreateWindowExW(0, L"ArnavStudioClass", L"ArnavStudio - AI Script & Code IDE",
                                WS_OVERLAPPEDWINDOW | WS_VISIBLE,
                                110, 80, 640, 480, NULL, NULL, hInstance, NULL);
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

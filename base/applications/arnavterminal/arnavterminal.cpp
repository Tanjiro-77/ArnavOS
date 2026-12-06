/*
 * PROJECT:     ArnavTerminal
 * LICENSE:     LGPL-2.1-or-later (https://spdx.org/licenses/LGPL-2.1-or-later)
 * PURPOSE:     Modern GUI AI Terminal for ArnavOS
 * COPYRIGHT:   Copyright 2026 Arnav Khari
 */

#include <windows.h>
#include <stdio.h>

#define IDC_CMD_EDIT   101
#define IDC_RUN_BTN    102
#define IDC_AI_BTN     103
#define IDC_OUT_EDIT   104
#define IDC_CLS_BTN    105
#define IDC_SYS_BTN    106
#define IDC_NET_BTN    107

typedef LPCWSTR (*PFN_AIQUERY)(LPCWSTR lpPrompt);

static HWND g_hCmd = NULL;
static HWND g_hOut = NULL;
static HFONT g_hFont = NULL;

static void AppendOutput(LPCWSTR text)
{
    int len = GetWindowTextLengthW(g_hOut);
    SendMessageW(g_hOut, EM_SETSEL, len, len);
    SendMessageW(g_hOut, EM_REPLACESEL, FALSE, (LPARAM)text);
}

static void RunShellCommand(void)
{
    WCHAR cmd[512], fullCmd[600];
    GetWindowTextW(g_hCmd, cmd, _countof(cmd));
    if (!cmd[0]) return;

    AppendOutput(L"\r\n> ");
    AppendOutput(cmd);
    AppendOutput(L"\r\n");

    _snwprintf(fullCmd, _countof(fullCmd) - 1, L"cmd.exe /c %s 2>&1", cmd);
    fullCmd[_countof(fullCmd) - 1] = L'\0';

    FILE* fp = _wpopen(fullCmd, L"rt");
    if (fp)
    {
        char line[512];
        WCHAR wline[512];
        while (fgets(line, sizeof(line), fp))
        {
            MultiByteToWideChar(CP_ACP, 0, line, -1, wline, _countof(wline));
            AppendOutput(wline);
        }
        _pclose(fp);
    }
    else
    {
        AppendOutput(L"[Error running command]\r\n");
    }
}

static void AskAiTerminal(void)
{
    WCHAR cmd[512], prompt[640];
    GetWindowTextW(g_hCmd, cmd, _countof(cmd));
    if (!cmd[0]) return;

    _snwprintf(prompt, _countof(prompt) - 1, L"Windows/ArnavOS CMD command or explanation for: %s", cmd);
    prompt[_countof(prompt) - 1] = L'\0';

    HMODULE hAi = LoadLibraryW(L"aiapi.dll");
    if (hAi)
    {
        PFN_AIQUERY pfn = (PFN_AIQUERY)GetProcAddress(hAi, "AiQuery");
        LPCWSTR ans = pfn ? pfn(prompt) : NULL;
        AppendOutput(L"\r\n[ArnavAI] ");
        AppendOutput(ans ? ans : L"(No response)");
        AppendOutput(L"\r\n");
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
                                  DEFAULT_QUALITY, FIXED_PITCH | FF_MODERN, L"Consolas");
            g_hCmd = CreateWindowExW(WS_EX_CLIENTEDGE, L"EDIT", L"",
                                     WS_CHILD | WS_VISIBLE | ES_AUTOHSCROLL,
                                     12, 12, 410, 26, hwnd, (HMENU)IDC_CMD_EDIT, NULL, NULL);
            {
                HWND bRun = CreateWindowW(L"BUTTON", L"Run", WS_CHILD | WS_VISIBLE | BS_DEFPUSHBUTTON,
                                          428, 12, 72, 26, hwnd, (HMENU)IDC_RUN_BTN, NULL, NULL);
                HWND bAi = CreateWindowW(L"BUTTON", L"Ask AI", WS_CHILD | WS_VISIBLE | BS_PUSHBUTTON,
                                         506, 12, 82, 26, hwnd, (HMENU)IDC_AI_BTN, NULL, NULL);
                g_hOut = CreateWindowExW(WS_EX_CLIENTEDGE, L"EDIT",
                                         L"ArnavTerminal 1.0.0 - Type any CMD command or ask ArnavAI.\r\n",
                                         WS_CHILD | WS_VISIBLE | ES_MULTILINE | ES_READONLY | WS_VSCROLL | ES_AUTOVSCROLL,
                                         12, 46, 576, 300, hwnd, (HMENU)IDC_OUT_EDIT, NULL, NULL);
                HWND bCls = CreateWindowW(L"BUTTON", L"Clear Output", WS_CHILD | WS_VISIBLE | BS_PUSHBUTTON,
                                          12, 354, 110, 26, hwnd, (HMENU)IDC_CLS_BTN, NULL, NULL);
                HWND bSys = CreateWindowW(L"BUTTON", L"System Info", WS_CHILD | WS_VISIBLE | BS_PUSHBUTTON,
                                          130, 354, 110, 26, hwnd, (HMENU)IDC_SYS_BTN, NULL, NULL);
                HWND bNet = CreateWindowW(L"BUTTON", L"Network (ipconfig)", WS_CHILD | WS_VISIBLE | BS_PUSHBUTTON,
                                          248, 354, 140, 26, hwnd, (HMENU)IDC_NET_BTN, NULL, NULL);
                HWND ctrls[] = { g_hCmd, bRun, bAi, g_hOut, bCls, bSys, bNet };
                for (int i = 0; i < 7; ++i)
                    SendMessageW(ctrls[i], WM_SETFONT, (WPARAM)g_hFont, TRUE);
            }
            break;
        case WM_COMMAND:
            if (LOWORD(wParam) == IDC_RUN_BTN) RunShellCommand();
            else if (LOWORD(wParam) == IDC_AI_BTN) AskAiTerminal();
            else if (LOWORD(wParam) == IDC_CLS_BTN) SetWindowTextW(g_hOut, L"");
            else if (LOWORD(wParam) == IDC_SYS_BTN) { SetWindowTextW(g_hCmd, L"systeminfo"); RunShellCommand(); }
            else if (LOWORD(wParam) == IDC_NET_BTN) { SetWindowTextW(g_hCmd, L"ipconfig /all"); RunShellCommand(); }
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
    wc.lpszClassName = L"ArnavTerminalClass";
    RegisterClassW(&wc);

    HWND hwnd = CreateWindowExW(0, L"ArnavTerminalClass", L"ArnavTerminal (GUI + AI)",
                                WS_OVERLAPPEDWINDOW | WS_VISIBLE,
                                130, 100, 616, 428, NULL, NULL, hInstance, NULL);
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

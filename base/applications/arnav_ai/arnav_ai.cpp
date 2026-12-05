/*
 * PROJECT:     ArnavAI Copilot Overlay
 * LICENSE:     LGPL-2.1-or-later (https://spdx.org/licenses/LGPL-2.1-or-later)
 * PURPOSE:     System-wide AI Copilot UI with Win+Space hotkey
 * COPYRIGHT:   Copyright 2026 Arnav Khari
 */

#include <windows.h>

#define IDC_PROMPT_EDIT   101
#define IDC_ASK_BTN       102
#define IDC_RESP_EDIT     103
#define IDC_HOTKEY_COPILOT 1

typedef LPCWSTR (*PFN_AIQUERY)(LPCWSTR lpPrompt);

static HWND g_hPrompt = NULL;
static HWND g_hResp = NULL;
static HFONT g_hFont = NULL;

static void RunAiPrompt(HWND hwnd)
{
    WCHAR prompt[1024];
    GetWindowTextW(g_hPrompt, prompt, _countof(prompt));
    if (prompt[0] == L'\0')
    {
        SetWindowTextW(g_hResp, L"Type a question or OS command above, then click Ask ArnavAI.");
        return;
    }

    HMODULE hAi = LoadLibraryW(L"aiapi.dll");
    if (hAi)
    {
        PFN_AIQUERY pfnAiQuery = (PFN_AIQUERY)GetProcAddress(hAi, "AiQuery");
        if (pfnAiQuery)
        {
            LPCWSTR ans = pfnAiQuery(prompt);
            SetWindowTextW(g_hResp, ans ? ans : L"(Empty response from ArnavAI)");
        }
        else
        {
            SetWindowTextW(g_hResp, L"aiapi.dll loaded, but AiQuery export was not found.");
        }
        FreeLibrary(hAi);
    }
    else
    {
        SetWindowTextW(g_hResp, L"Could not load aiapi.dll. Ensure aisvc and Ollama are installed.");
    }
}

LRESULT CALLBACK WndProc(HWND hwnd, UINT msg, WPARAM wParam, LPARAM lParam)
{
    switch (msg)
    {
        case WM_CREATE:
        {
            RegisterHotKey(hwnd, IDC_HOTKEY_COPILOT, MOD_WIN, VK_SPACE);
            g_hFont = CreateFontW(15, 0, 0, 0, FW_NORMAL, FALSE, FALSE, FALSE,
                                  DEFAULT_CHARSET, OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS,
                                  CLEARTYPE_QUALITY, DEFAULT_PITCH | FF_SWISS, L"Tahoma");

            HWND hHeader = CreateWindowW(L"STATIC", L"ArnavAI Copilot (Win+Space to toggle)",
                                         WS_CHILD | WS_VISIBLE,
                                         16, 14, 380, 22, hwnd, NULL, NULL, NULL);
            g_hPrompt = CreateWindowExW(WS_EX_CLIENTEDGE, L"EDIT", L"",
                                        WS_CHILD | WS_VISIBLE | ES_AUTOHSCROLL,
                                        16, 44, 286, 26, hwnd, (HMENU)IDC_PROMPT_EDIT, NULL, NULL);
            HWND hBtn = CreateWindowW(L"BUTTON", L"Ask", WS_CHILD | WS_VISIBLE | BS_DEFPUSHBUTTON,
                                      310, 44, 94, 26, hwnd, (HMENU)IDC_ASK_BTN, NULL, NULL);
            g_hResp = CreateWindowExW(WS_EX_CLIENTEDGE, L"EDIT",
                                      L"Ready. Connected to \\\\.\\pipe\\ArnavAI (Ollama).",
                                      WS_CHILD | WS_VISIBLE | ES_MULTILINE | ES_READONLY | WS_VSCROLL | ES_AUTOVSCROLL,
                                      16, 82, 388, 360, hwnd, (HMENU)IDC_RESP_EDIT, NULL, NULL);

            SendMessageW(hHeader, WM_SETFONT, (WPARAM)g_hFont, TRUE);
            SendMessageW(g_hPrompt, WM_SETFONT, (WPARAM)g_hFont, TRUE);
            SendMessageW(hBtn, WM_SETFONT, (WPARAM)g_hFont, TRUE);
            SendMessageW(g_hResp, WM_SETFONT, (WPARAM)g_hFont, TRUE);
            break;
        }
        case WM_HOTKEY:
            if (wParam == IDC_HOTKEY_COPILOT)
            {
                if (IsWindowVisible(hwnd))
                    ShowWindow(hwnd, SW_HIDE);
                else
                {
                    ShowWindow(hwnd, SW_SHOW);
                    SetForegroundWindow(hwnd);
                    SetFocus(g_hPrompt);
                }
            }
            break;
        case WM_COMMAND:
            if (LOWORD(wParam) == IDC_ASK_BTN)
                RunAiPrompt(hwnd);
            break;
        case WM_CLOSE:
            ShowWindow(hwnd, SW_HIDE);
            return 0;
        case WM_DESTROY:
            UnregisterHotKey(hwnd, IDC_HOTKEY_COPILOT);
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
    wc.lpszClassName = L"ArnavAIPanel";

    RegisterClassW(&wc);

    int x = GetSystemMetrics(SM_CXSCREEN) - 440;
    if (x < 20) x = 20;
    HWND hwnd = CreateWindowExW(
        WS_EX_TOPMOST | WS_EX_TOOLWINDOW,
        L"ArnavAIPanel",
        L"ArnavAI Copilot",
        WS_OVERLAPPEDWINDOW | WS_VISIBLE,
        x, 60, 424, 490,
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

/*
 * PROJECT:     ArnavAI Copilot Overlay
 * LICENSE:     LGPL-2.1-or-later (https://spdx.org/licenses/LGPL-2.1-or-later)
 * PURPOSE:     System-wide AI Copilot UI with live OS intent execution, Clipboard AI & Win+Space/Win+A
 * COPYRIGHT:   Copyright 2026 Arnav Khari
 */

#include <windows.h>
#include <shellapi.h>
#include <stdio.h>

#define IDC_PROMPT_EDIT    101
#define IDC_ASK_BTN        102
#define IDC_RESP_EDIT      103
#define IDC_CHIP_HEALTH    104
#define IDC_CHIP_CLIP      105
#define IDC_CHIP_SETTINGS  106
#define IDC_CHIP_COPY      107
#define IDC_CHIP_CLEAR     108

#define IDC_HOTKEY_SPACE   1
#define IDC_HOTKEY_A       2

typedef LPCWSTR (*PFN_AIQUERY)(LPCWSTR lpPrompt);

static HWND g_hPrompt = NULL;
static HWND g_hResp = NULL;
static HFONT g_hFont = NULL;

static BOOL TryExecuteOsIntent(HWND hwnd, LPCWSTR prompt)
{
    WCHAR low[512];
    lstrcpynW(low, prompt, _countof(low));
    CharLowerW(low);

    if (wcsstr(low, L"open settings") || wcsstr(low, L"launch settings"))
    {
        ShellExecuteW(hwnd, L"open", L"arnavsettings.exe", NULL, NULL, SW_SHOWNORMAL);
        SetWindowTextW(g_hResp, L"[ArnavAI Action] Opened ArnavOS Settings.");
        return TRUE;
    }
    if (wcsstr(low, L"open quick") || wcsstr(low, L"quick settings") || wcsstr(low, L"control center"))
    {
        ShellExecuteW(hwnd, L"open", L"arnavquick.exe", NULL, NULL, SW_SHOWNORMAL);
        SetWindowTextW(g_hResp, L"[ArnavAI Action] Opened Quick Settings Control Center.");
        return TRUE;
    }
    if (wcsstr(low, L"open clip") || wcsstr(low, L"clipboard"))
    {
        ShellExecuteW(hwnd, L"open", L"arnavclip.exe", NULL, NULL, SW_SHOWNORMAL);
        SetWindowTextW(g_hResp, L"[ArnavAI Action] Opened ArnavClip Clipboard History.");
        return TRUE;
    }
    if (wcsstr(low, L"coding mode"))
    {
        ShellExecuteW(hwnd, L"open", L"arnavterminal.exe", NULL, NULL, SW_SHOWNORMAL);
        ShellExecuteW(hwnd, L"open", L"arnavnotes.exe", NULL, NULL, SW_SHOWNORMAL);
        ShellExecuteW(hwnd, L"open", L"arnavfiles.exe", NULL, NULL, SW_SHOWNORMAL);
        SetWindowTextW(g_hResp, L"[ArnavAI Workflow] Activated Coding Mode (Terminal + Notes + Files).");
        return TRUE;
    }
    if (wcsstr(low, L"clean temp") || wcsstr(low, L"optimize"))
    {
        WCHAR tempDir[MAX_PATH], pat[MAX_PATH];
        GetTempPathW(_countof(tempDir), tempDir);
        _snwprintf(pat, _countof(pat) - 1, L"%s*", tempDir);
        pat[_countof(pat) - 1] = L'\0';
        WIN32_FIND_DATAW fd;
        HANDLE hf = FindFirstFileW(pat, &fd);
        int cleaned = 0;
        if (hf != INVALID_HANDLE_VALUE)
        {
            do
            {
                if (!(fd.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY))
                {
                    WCHAR fpath[MAX_PATH];
                    _snwprintf(fpath, _countof(fpath) - 1, L"%s%s", tempDir, fd.cFileName);
                    fpath[_countof(fpath) - 1] = L'\0';
                    if (DeleteFileW(fpath)) cleaned++;
                }
            } while (FindNextFileW(hf, &fd));
            FindClose(hf);
        }
        WCHAR msg[256];
        _snwprintf(msg, _countof(msg) - 1, L"[ArnavAI Action] Cleaned %d temporary files from %%TEMP%%.", cleaned);
        msg[_countof(msg) - 1] = L'\0';
        SetWindowTextW(g_hResp, msg);
        return TRUE;
    }
    if (wcsstr(low, L"open files") || wcsstr(low, L"open explorer"))
    {
        ShellExecuteW(hwnd, L"open", L"filebrowser.exe", NULL, NULL, SW_SHOWNORMAL);
        SetWindowTextW(g_hResp, L"[ArnavAI Action] Opened File Explorer.");
        return TRUE;
    }
    if (wcsstr(low, L"open notes"))
    {
        ShellExecuteW(hwnd, L"open", L"arnavnotes.exe", NULL, NULL, SW_SHOWNORMAL);
        SetWindowTextW(g_hResp, L"[ArnavAI Action] Opened ArnavNotes.");
        return TRUE;
    }
    if (wcsstr(low, L"open store") || wcsstr(low, L"install apps"))
    {
        ShellExecuteW(hwnd, L"open", L"rapps.exe", NULL, NULL, SW_SHOWNORMAL);
        SetWindowTextW(g_hResp, L"[ArnavAI Action] Opened ArnavStore.");
        return TRUE;
    }
    if (wcsstr(low, L"open monitor"))
    {
        ShellExecuteW(hwnd, L"open", L"arnavmonitor.exe", NULL, NULL, SW_SHOWNORMAL);
        SetWindowTextW(g_hResp, L"[ArnavAI Action] Opened ArnavMonitor.");
        return TRUE;
    }
    if (wcsstr(low, L"open terminal") || wcsstr(low, L"open cmd"))
    {
        ShellExecuteW(hwnd, L"open", L"cmd.exe", NULL, NULL, SW_SHOWNORMAL);
        SetWindowTextW(g_hResp, L"[ArnavAI Action] Opened Terminal (cmd.exe).");
        return TRUE;
    }
    if (wcsstr(low, L"floating dock") || wcsstr(low, L"edge taskbar"))
    {
        DWORD mode = wcsstr(low, L"edge") ? 0 : 1;
        HKEY hKey = NULL;
        if (RegCreateKeyExW(HKEY_CURRENT_USER, L"Software\\ArnavOS\\Shell", 0, NULL,
                            REG_OPTION_NON_VOLATILE, KEY_WRITE, NULL, &hKey, NULL) == ERROR_SUCCESS)
        {
            RegSetValueExW(hKey, L"FloatingDockMode", 0, REG_DWORD, (const BYTE*)&mode, sizeof(mode));
            RegCloseKey(hKey);
            SendMessageTimeoutW(HWND_BROADCAST, WM_SETTINGCHANGE, 0, (LPARAM)L"ArnavOSShell", SMTO_ABORTIFHUNG, 1000, NULL);
        }
        SetWindowTextW(g_hResp, mode ? L"[ArnavAI Action] Switched Taskbar to Floating Pill Dock." : L"[ArnavAI Action] Switched Taskbar to Full-Width Edge Mode.");
        return TRUE;
    }
    return FALSE;
}

static void RunAiPromptWithText(HWND hwnd, LPCWSTR customPrompt)
{
    WCHAR prompt[1024];
    if (customPrompt)
        lstrcpynW(prompt, customPrompt, _countof(prompt));
    else
        GetWindowTextW(g_hPrompt, prompt, _countof(prompt));

    if (prompt[0] == L'\0')
    {
        SetWindowTextW(g_hResp, L"Type a question or OS command (e.g. 'open settings', 'floating dock', 'check ram').");
        return;
    }

    if (TryExecuteOsIntent(hwnd, prompt))
        return;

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

static void SummarizeClipboard(HWND hwnd)
{
    if (!OpenClipboard(hwnd))
    {
        SetWindowTextW(g_hResp, L"Could not access clipboard.");
        return;
    }
    HANDLE hData = GetClipboardData(CF_UNICODETEXT);
    if (hData)
    {
        LPCWSTR clip = (LPCWSTR)GlobalLock(hData);
        if (clip && clip[0])
        {
            WCHAR prompt[1024];
            _snwprintf(prompt, _countof(prompt) - 1, L"Summarize this clipboard text: %s", clip);
            prompt[_countof(prompt) - 1] = L'\0';
            GlobalUnlock(hData);
            CloseClipboard();
            SetWindowTextW(g_hPrompt, L"Summarize clipboard");
            RunAiPromptWithText(hwnd, prompt);
            return;
        }
        if (clip) GlobalUnlock(hData);
    }
    CloseClipboard();
    SetWindowTextW(g_hResp, L"Clipboard is empty (no text found).");
}

static void CopyRespToClipboard(HWND hwnd)
{
    int len = GetWindowTextLengthW(g_hResp);
    if (len <= 0) return;
    HGLOBAL hMem = GlobalAlloc(GMEM_MOVEABLE, (len + 1) * sizeof(WCHAR));
    if (!hMem) return;
    LPWSTR pMem = (LPWSTR)GlobalLock(hMem);
    if (pMem)
    {
        GetWindowTextW(g_hResp, pMem, len + 1);
        GlobalUnlock(hMem);
        if (OpenClipboard(hwnd))
        {
            EmptyClipboard();
            SetClipboardData(CF_UNICODETEXT, hMem);
            CloseClipboard();
            return;
        }
    }
    GlobalFree(hMem);
}

LRESULT CALLBACK WndProc(HWND hwnd, UINT msg, WPARAM wParam, LPARAM lParam)
{
    switch (msg)
    {
        case WM_CREATE:
        {
            RegisterHotKey(hwnd, IDC_HOTKEY_SPACE, MOD_WIN, VK_SPACE);
            RegisterHotKey(hwnd, IDC_HOTKEY_A, MOD_WIN, 'A');
            g_hFont = CreateFontW(15, 0, 0, 0, FW_NORMAL, FALSE, FALSE, FALSE,
                                  DEFAULT_CHARSET, OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS,
                                  CLEARTYPE_QUALITY, DEFAULT_PITCH | FF_SWISS, L"Tahoma");

            HWND hHeader = CreateWindowW(L"STATIC", L"ArnavAI Copilot (Win+Space / Win+A) - Ask or run OS commands",
                                         WS_CHILD | WS_VISIBLE,
                                         14, 12, 420, 20, hwnd, NULL, NULL, NULL);
            g_hPrompt = CreateWindowExW(WS_EX_CLIENTEDGE, L"EDIT", L"",
                                        WS_CHILD | WS_VISIBLE | ES_AUTOHSCROLL,
                                        14, 38, 316, 26, hwnd, (HMENU)IDC_PROMPT_EDIT, NULL, NULL);
            HWND hBtn = CreateWindowW(L"BUTTON", L"Ask", WS_CHILD | WS_VISIBLE | BS_DEFPUSHBUTTON,
                                      336, 38, 92, 26, hwnd, (HMENU)IDC_ASK_BTN, NULL, NULL);

            HWND hC1 = CreateWindowW(L"BUTTON", L"System Health", WS_CHILD | WS_VISIBLE | BS_PUSHBUTTON,
                                     14, 72, 102, 24, hwnd, (HMENU)IDC_CHIP_HEALTH, NULL, NULL);
            HWND hC2 = CreateWindowW(L"BUTTON", L"Clipboard AI", WS_CHILD | WS_VISIBLE | BS_PUSHBUTTON,
                                     122, 72, 90, 24, hwnd, (HMENU)IDC_CHIP_CLIP, NULL, NULL);
            HWND hC3 = CreateWindowW(L"BUTTON", L"Settings", WS_CHILD | WS_VISIBLE | BS_PUSHBUTTON,
                                     218, 72, 70, 24, hwnd, (HMENU)IDC_CHIP_SETTINGS, NULL, NULL);
            HWND hC4 = CreateWindowW(L"BUTTON", L"Copy", WS_CHILD | WS_VISIBLE | BS_PUSHBUTTON,
                                     294, 72, 64, 24, hwnd, (HMENU)IDC_CHIP_COPY, NULL, NULL);
            HWND hC5 = CreateWindowW(L"BUTTON", L"Clear", WS_CHILD | WS_VISIBLE | BS_PUSHBUTTON,
                                     364, 72, 64, 24, hwnd, (HMENU)IDC_CHIP_CLEAR, NULL, NULL);

            g_hResp = CreateWindowExW(WS_EX_CLIENTEDGE, L"EDIT",
                                      L"Ready. Try: 'open settings', 'open notes', 'floating dock', 'edge taskbar', or any question.",
                                      WS_CHILD | WS_VISIBLE | ES_MULTILINE | ES_READONLY | WS_VSCROLL | ES_AUTOVSCROLL,
                                      14, 104, 414, 344, hwnd, (HMENU)IDC_RESP_EDIT, NULL, NULL);

            HWND ctrls[] = { hHeader, g_hPrompt, hBtn, hC1, hC2, hC3, hC4, hC5, g_hResp };
            for (int i = 0; i < (int)(sizeof(ctrls) / sizeof(ctrls[0])); ++i)
                SendMessageW(ctrls[i], WM_SETFONT, (WPARAM)g_hFont, TRUE);
            break;
        }
        case WM_HOTKEY:
            if (wParam == IDC_HOTKEY_SPACE || wParam == IDC_HOTKEY_A)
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
            switch (LOWORD(wParam))
            {
                case IDC_ASK_BTN:
                    RunAiPromptWithText(hwnd, NULL);
                    break;
                case IDC_CHIP_HEALTH:
                    SetWindowTextW(g_hPrompt, L"Check system RAM and CPU health");
                    RunAiPromptWithText(hwnd, L"Check system RAM and CPU health");
                    break;
                case IDC_CHIP_CLIP:
                    SummarizeClipboard(hwnd);
                    break;
                case IDC_CHIP_SETTINGS:
                    ShellExecuteW(hwnd, L"open", L"arnavsettings.exe", NULL, NULL, SW_SHOWNORMAL);
                    break;
                case IDC_CHIP_COPY:
                    CopyRespToClipboard(hwnd);
                    break;
                case IDC_CHIP_CLEAR:
                    SetWindowTextW(g_hPrompt, L"");
                    SetWindowTextW(g_hResp, L"");
                    break;
            }
            break;
        case WM_CLOSE:
            ShowWindow(hwnd, SW_HIDE);
            return 0;
        case WM_DESTROY:
            UnregisterHotKey(hwnd, IDC_HOTKEY_SPACE);
            UnregisterHotKey(hwnd, IDC_HOTKEY_A);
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

    int x = GetSystemMetrics(SM_CXSCREEN) - 460;
    if (x < 20) x = 20;
    HWND hwnd = CreateWindowExW(
        WS_EX_TOPMOST | WS_EX_TOOLWINDOW,
        L"ArnavAIPanel",
        L"ArnavAI Copilot",
        WS_OVERLAPPEDWINDOW | WS_VISIBLE,
        x, 48, 456, 498,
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

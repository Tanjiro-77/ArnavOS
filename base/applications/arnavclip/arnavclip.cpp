/*
 * PROJECT:     ArnavClip
 * LICENSE:     LGPL-2.1-or-later (https://spdx.org/licenses/LGPL-2.1-or-later)
 * PURPOSE:     Smart Clipboard History + ArnavAI Summarizer/Rewriter
 * COPYRIGHT:   Copyright 2026 Arnav Khari
 */

#include <windows.h>
#include <stdio.h>

#define IDC_CLIP_LIST   101
#define IDC_BTN_COPY    102
#define IDC_BTN_AI      103
#define IDC_BTN_CLEAR   104
#define IDC_BTN_PIN     105
#define IDC_BTN_UPPER   106
#define IDT_CLIP_POLL   1

typedef LPCWSTR (*PFN_AIQUERY)(LPCWSTR lpPrompt);

static HWND g_hList = NULL;
static HFONT g_hFont = NULL;
static WCHAR g_LastClip[512] = L"";

static void PollClipboard(HWND hwnd)
{
    if (!IsClipboardFormatAvailable(CF_UNICODETEXT)) return;
    if (!OpenClipboard(hwnd)) return;

    HANDLE hData = GetClipboardData(CF_UNICODETEXT);
    if (hData)
    {
        LPCWSTR txt = (LPCWSTR)GlobalLock(hData);
        if (txt && txt[0])
        {
            WCHAR snap[512];
            lstrcpynW(snap, txt, _countof(snap));
            if (wcscmp(snap, g_LastClip) != 0)
            {
                lstrcpynW(g_LastClip, snap, _countof(g_LastClip));
                SendMessageW(g_hList, LB_INSERTSTRING, 0, (LPARAM)snap);
                if (SendMessageW(g_hList, LB_GETCOUNT, 0, 0) > 50)
                    SendMessageW(g_hList, LB_DELETESTRING, 50, 0);
            }
        }
        if (txt) GlobalUnlock(hData);
    }
    CloseClipboard();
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
                HWND lbl = CreateWindowW(L"STATIC", L"Clipboard History (Select an item to copy or ask ArnavAI):",
                                         WS_CHILD | WS_VISIBLE, 12, 10, 380, 20, hwnd, NULL, NULL, NULL);
                g_hList = CreateWindowExW(WS_EX_CLIENTEDGE, L"LISTBOX", NULL,
                                          WS_CHILD | WS_VISIBLE | WS_VSCROLL | LBS_NOTIFY | LBS_NOINTEGRALHEIGHT,
                                          12, 34, 380, 220, hwnd, (HMENU)IDC_CLIP_LIST, NULL, NULL);
                HWND b1 = CreateWindowW(L"BUTTON", L"Copy Back", WS_CHILD | WS_VISIBLE | BS_PUSHBUTTON,
                                        12, 264, 86, 28, hwnd, (HMENU)IDC_BTN_COPY, NULL, NULL);
                HWND bPin = CreateWindowW(L"BUTTON", L"Pin", WS_CHILD | WS_VISIBLE | BS_PUSHBUTTON,
                                          102, 264, 54, 28, hwnd, (HMENU)IDC_BTN_PIN, NULL, NULL);
                HWND bUp = CreateWindowW(L"BUTTON", L"UPPER", WS_CHILD | WS_VISIBLE | BS_PUSHBUTTON,
                                         160, 264, 62, 28, hwnd, (HMENU)IDC_BTN_UPPER, NULL, NULL);
                HWND b2 = CreateWindowW(L"BUTTON", L"Ask AI", WS_CHILD | WS_VISIBLE | BS_PUSHBUTTON,
                                        226, 264, 88, 28, hwnd, (HMENU)IDC_BTN_AI, NULL, NULL);
                HWND b3 = CreateWindowW(L"BUTTON", L"Clear", WS_CHILD | WS_VISIBLE | BS_PUSHBUTTON,
                                        318, 264, 74, 28, hwnd, (HMENU)IDC_BTN_CLEAR, NULL, NULL);

                HWND ctrls[] = { lbl, g_hList, b1, bPin, bUp, b2, b3 };
                for (int i = 0; i < 7; ++i)
                    SendMessageW(ctrls[i], WM_SETFONT, (WPARAM)g_hFont, TRUE);
            }
            PollClipboard(hwnd);
            SetTimer(hwnd, IDT_CLIP_POLL, 1000, NULL);
            break;
        case WM_TIMER:
            if (wParam == IDT_CLIP_POLL) PollClipboard(hwnd);
            break;
        case WM_COMMAND:
        {
            LRESULT sel = SendMessageW(g_hList, LB_GETCURSEL, 0, 0);
            if (LOWORD(wParam) == IDC_BTN_CLEAR)
            {
                SendMessageW(g_hList, LB_RESETCONTENT, 0, 0);
                g_LastClip[0] = L'\0';
            }
            else if (LOWORD(wParam) == IDC_BTN_PIN && sel != LB_ERR)
            {
                WCHAR item[512], pinned[528];
                SendMessageW(g_hList, LB_GETTEXT, sel, (LPARAM)item);
                if (wcsncmp(item, L"[PIN] ", 6) != 0)
                {
                    _snwprintf(pinned, _countof(pinned) - 1, L"[PIN] %s", item);
                    pinned[_countof(pinned) - 1] = L'\0';
                    SendMessageW(g_hList, LB_DELETESTRING, sel, 0);
                    SendMessageW(g_hList, LB_INSERTSTRING, 0, (LPARAM)pinned);
                    SendMessageW(g_hList, LB_SETCURSEL, 0, 0);
                }
            }
            else if (LOWORD(wParam) == IDC_BTN_UPPER && sel != LB_ERR)
            {
                WCHAR item[512];
                SendMessageW(g_hList, LB_GETTEXT, sel, (LPARAM)item);
                CharUpperW(item);
                SendMessageW(g_hList, LB_DELETESTRING, sel, 0);
                SendMessageW(g_hList, LB_INSERTSTRING, 0, (LPARAM)item);
                SendMessageW(g_hList, LB_SETCURSEL, 0, 0);
            }
            else if ((LOWORD(wParam) == IDC_BTN_COPY || (LOWORD(wParam) == IDC_CLIP_LIST && HIWORD(wParam) == LBN_DBLCLK)) && sel != LB_ERR)
            {
                WCHAR item[512];
                SendMessageW(g_hList, LB_GETTEXT, sel, (LPARAM)item);
                SIZE_T bytes = (wcslen(item) + 1) * sizeof(WCHAR);
                HGLOBAL hMem = GlobalAlloc(GMEM_MOVEABLE, bytes);
                if (hMem)
                {
                    LPWSTR p = (LPWSTR)GlobalLock(hMem);
                    if (p)
                    {
                        memcpy(p, item, bytes);
                        GlobalUnlock(hMem);
                        if (OpenClipboard(hwnd))
                        {
                            EmptyClipboard();
                            SetClipboardData(CF_UNICODETEXT, hMem);
                            CloseClipboard();
                            lstrcpynW(g_LastClip, item, _countof(g_LastClip));
                            break;
                        }
                    }
                    GlobalFree(hMem);
                }
            }
            else if (LOWORD(wParam) == IDC_BTN_AI && sel != LB_ERR)
            {
                WCHAR item[512], prompt[640];
                SendMessageW(g_hList, LB_GETTEXT, sel, (LPARAM)item);
                _snwprintf(prompt, _countof(prompt) - 1, L"Summarize or explain this clipboard snippet: %s", item);
                prompt[_countof(prompt) - 1] = L'\0';
                HMODULE hAi = LoadLibraryW(L"aiapi.dll");
                if (hAi)
                {
                    PFN_AIQUERY pfn = (PFN_AIQUERY)GetProcAddress(hAi, "AiQuery");
                    LPCWSTR ans = pfn ? pfn(prompt) : NULL;
                    MessageBoxW(hwnd, ans ? ans : L"No response from ArnavAI.", L"ArnavClip AI", MB_OK | MB_ICONINFORMATION);
                    FreeLibrary(hAi);
                }
            }
            break;
        }
        case WM_DESTROY:
            KillTimer(hwnd, IDT_CLIP_POLL);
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
    wc.lpszClassName = L"ArnavClipClass";
    RegisterClassW(&wc);

    HWND hwnd = CreateWindowExW(WS_EX_TOOLWINDOW, L"ArnavClipClass", L"ArnavClip - Smart Clipboard + AI",
                                WS_OVERLAPPED | WS_CAPTION | WS_SYSMENU | WS_VISIBLE,
                                220, 140, 418, 338, NULL, NULL, hInstance, NULL);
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

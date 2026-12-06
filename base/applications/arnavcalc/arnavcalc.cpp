#include <windows.h>
#include <stdio.h>
#include <stdlib.h>
#include <math.h>
#include <wchar.h>

#define ID_EDIT_EXPR    201
#define ID_EDIT_AIINPUT 202
#define ID_EDIT_RESULT  203
#define ID_BTN_EVAL     204
#define ID_BTN_ASKAI    205
#define ID_BTN_UNIT     206
#define ID_BTN_CLEAR    207
#define ID_BTN_BASE     300

typedef LPCWSTR (WINAPI *PFN_AiQuery)(LPCWSTR lpPrompt);

static HWND g_hExpr = NULL;
static HWND g_hAiIn = NULL;
static HWND g_hRes = NULL;
static HFONT g_hTitleFont = NULL;
static HFONT g_hUiFont = NULL;
static HFONT g_hDispFont = NULL;
static HBRUSH g_hBgBrush = NULL;

static const WCHAR* g_BtnLabels[20] = {
    L"7", L"8", L"9", L"/", L"(",
    L"4", L"5", L"6", L"*", L")",
    L"1", L"2", L"3", L"-", L"sqrt(",
    L"0", L".", L"C", L"+", L"="
};

static const WCHAR* g_pExpr = NULL;

static double ParseExpr(void);

static void SkipSpaces(void)
{
    while (*g_pExpr == L' ' || *g_pExpr == L'\t')
        g_pExpr++;
}

static double ParseFactor(void)
{
    SkipSpaces();
    if (*g_pExpr == L'+')
    {
        g_pExpr++;
        return ParseFactor();
    }
    if (*g_pExpr == L'-')
    {
        g_pExpr++;
        return -ParseFactor();
    }
    if (*g_pExpr == L'(')
    {
        double val;
        g_pExpr++;
        val = ParseExpr();
        SkipSpaces();
        if (*g_pExpr == L')')
            g_pExpr++;
        return val;
    }
    if (wcsncmp(g_pExpr, L"sqrt(", 5) == 0)
    {
        double val;
        g_pExpr += 5;
        val = ParseExpr();
        SkipSpaces();
        if (*g_pExpr == L')')
            g_pExpr++;
        return (val >= 0.0) ? sqrt(val) : 0.0;
    }
    if (wcsncmp(g_pExpr, L"sin(", 4) == 0)
    {
        double val;
        g_pExpr += 4;
        val = ParseExpr();
        SkipSpaces();
        if (*g_pExpr == L')')
            g_pExpr++;
        return sin(val * 3.14159265358979323846 / 180.0);
    }
    if (wcsncmp(g_pExpr, L"cos(", 4) == 0)
    {
        double val;
        g_pExpr += 4;
        val = ParseExpr();
        SkipSpaces();
        if (*g_pExpr == L')')
            g_pExpr++;
        return cos(val * 3.14159265358979323846 / 180.0);
    }
    if (wcsncmp(g_pExpr, L"pi", 2) == 0)
    {
        g_pExpr += 2;
        return 3.14159265358979323846;
    }
    {
        WCHAR* pEnd = NULL;
        double v = wcstod(g_pExpr, &pEnd);
        if (pEnd && pEnd != g_pExpr)
            g_pExpr = pEnd;
        return v;
    }
}

static double ParsePower(void)
{
    double left = ParseFactor();
    SkipSpaces();
    while (*g_pExpr == L'^')
    {
        double right;
        g_pExpr++;
        right = ParseFactor();
        left = pow(left, right);
        SkipSpaces();
    }
    return left;
}

static double ParseTerm(void)
{
    double left = ParsePower();
    for (;;)
    {
        SkipSpaces();
        if (*g_pExpr == L'*')
        {
            g_pExpr++;
            left *= ParsePower();
        }
        else if (*g_pExpr == L'/')
        {
            double r;
            g_pExpr++;
            r = ParsePower();
            left = (r != 0.0) ? (left / r) : 0.0;
        }
        else
            break;
    }
    return left;
}

static double ParseExpr(void)
{
    double left = ParseTerm();
    for (;;)
    {
        SkipSpaces();
        if (*g_pExpr == L'+')
        {
            g_pExpr++;
            left += ParseTerm();
        }
        else if (*g_pExpr == L'-')
        {
            g_pExpr++;
            left -= ParseTerm();
        }
        else
            break;
    }
    return left;
}

static void EvaluateCurrent(void)
{
    WCHAR szIn[256], szOut[256];
    double val;
    GetWindowTextW(g_hExpr, szIn, _countof(szIn));
    if (!szIn[0])
        return;
    g_pExpr = szIn;
    val = ParseExpr();
    _snwprintf(szOut, _countof(szOut) - 1,
               L"Expression: %s\r\nResult = %.6g\r\nTip: Supports +, -, *, /, ^, sqrt(), sin(), cos(), pi",
               szIn, val);
    szOut[_countof(szOut) - 1] = L'\0';
    SetWindowTextW(g_hRes, szOut);
}

static void QuickUnitConvert(void)
{
    WCHAR szIn[256], szOut[512];
    double v;
    GetWindowTextW(g_hExpr, szIn, _countof(szIn));
    g_pExpr = szIn;
    v = ParseExpr();
    _snwprintf(szOut, _countof(szOut) - 1,
               L"Unit Snapshot for %.4g:\r\n"
               L"  %.4g km = %.4g miles | %.4g C = %.4g F\r\n"
               L"  %.4g kg = %.4g lbs   | %.4g GB = %.4g MB",
               v, v, v * 0.621371, v, (v * 9.0 / 5.0) + 32.0,
               v, v * 2.20462, v, v * 1024.0);
    szOut[_countof(szOut) - 1] = L'\0';
    SetWindowTextW(g_hRes, szOut);
}

static void AskAiMath(void)
{
    WCHAR szPrompt[512], szFull[640];
    HMODULE hAi;
    GetWindowTextW(g_hAiIn, szPrompt, _countof(szPrompt));
    if (!szPrompt[0])
    {
        GetWindowTextW(g_hExpr, szPrompt, _countof(szPrompt));
    }
    if (!szPrompt[0])
    {
        SetWindowTextW(g_hRes, L"Enter a math problem, unit conversion, or formula first.");
        return;
    }

    _snwprintf(szFull, _countof(szFull) - 1, L"Solve step-by-step concisely: %s", szPrompt);
    szFull[_countof(szFull) - 1] = L'\0';

    hAi = LoadLibraryW(L"aiapi.dll");
    if (hAi)
    {
        PFN_AiQuery pfnQuery = (PFN_AiQuery)GetProcAddress(hAi, "AiQuery");
        if (pfnQuery)
        {
            LPCWSTR lpRes = pfnQuery(szFull);
            if (lpRes && lpRes[0])
                SetWindowTextW(g_hRes, lpRes);
            else
                SetWindowTextW(g_hRes, L"ArnavAI returned no answer. Check aisvc/Ollama.");
        }
        FreeLibrary(hAi);
    }
    else
    {
        EvaluateCurrent();
    }
}

static void AppendToExpr(LPCWSTR lpTok)
{
    WCHAR szBuf[256];
    GetWindowTextW(g_hExpr, szBuf, _countof(szBuf));
    if (wcslen(szBuf) + wcslen(lpTok) + 1 < _countof(szBuf))
    {
        wcscat(szBuf, lpTok);
        SetWindowTextW(g_hExpr, szBuf);
    }
}

static LRESULT CALLBACK WndProc(HWND hwnd, UINT msg, WPARAM wParam, LPARAM lParam)
{
    switch (msg)
    {
    case WM_CREATE:
    {
        HWND hLbl, hBtn;
        int i, row, col;

        g_hTitleFont = CreateFontW(-19, 0, 0, 0, FW_BOLD, FALSE, FALSE, FALSE,
                                   DEFAULT_CHARSET, OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS,
                                   CLEARTYPE_QUALITY, DEFAULT_PITCH | FF_SWISS, L"Segoe UI");
        g_hUiFont = CreateFontW(-14, 0, 0, 0, FW_NORMAL, FALSE, FALSE, FALSE,
                                DEFAULT_CHARSET, OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS,
                                CLEARTYPE_QUALITY, DEFAULT_PITCH | FF_SWISS, L"Segoe UI");
        g_hDispFont = CreateFontW(-18, 0, 0, 0, FW_SEMIBOLD, FALSE, FALSE, FALSE,
                                  DEFAULT_CHARSET, OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS,
                                  CLEARTYPE_QUALITY, FIXED_PITCH | FF_MODERN, L"Consolas");
        g_hBgBrush = CreateSolidBrush(RGB(242, 246, 252));

        hLbl = CreateWindowW(L"STATIC", L"ArnavCalc - Scientific & AI Formula Solver",
                             WS_CHILD | WS_VISIBLE, 16, 12, 460, 26, hwnd, NULL, NULL, NULL);
        SendMessageW(hLbl, WM_SETFONT, (WPARAM)g_hTitleFont, TRUE);

        g_hExpr = CreateWindowExW(WS_EX_CLIENTEDGE, L"EDIT", L"2 * (15 + 9) + sqrt(144)",
                                  WS_CHILD | WS_VISIBLE | ES_AUTOHSCROLL,
                                  16, 46, 360, 32, hwnd, (HMENU)ID_EDIT_EXPR, NULL, NULL);
        SendMessageW(g_hExpr, WM_SETFONT, (WPARAM)g_hDispFont, TRUE);

        hBtn = CreateWindowW(L"BUTTON", L"Eval (=)", WS_CHILD | WS_VISIBLE | BS_DEFPUSHBUTTON,
                             384, 46, 92, 32, hwnd, (HMENU)ID_BTN_EVAL, NULL, NULL);
        SendMessageW(hBtn, WM_SETFONT, (WPARAM)g_hUiFont, TRUE);

        for (i = 0; i < 20; i++)
        {
            row = i / 5;
            col = i % 5;
            hBtn = CreateWindowW(L"BUTTON", g_BtnLabels[i], WS_CHILD | WS_VISIBLE | BS_PUSHBUTTON,
                                 16 + col * 93, 90 + row * 42, 85, 36,
                                 hwnd, (HMENU)(INT_PTR)(ID_BTN_BASE + i), NULL, NULL);
            SendMessageW(hBtn, WM_SETFONT, (WPARAM)g_hUiFont, TRUE);
        }

        hBtn = CreateWindowW(L"BUTTON", L"Unit Convert", WS_CHILD | WS_VISIBLE | BS_PUSHBUTTON,
                             16, 264, 130, 32, hwnd, (HMENU)ID_BTN_UNIT, NULL, NULL);
        SendMessageW(hBtn, WM_SETFONT, (WPARAM)g_hUiFont, TRUE);

        g_hAiIn = CreateWindowExW(WS_EX_CLIENTEDGE, L"EDIT", L"",
                                  WS_CHILD | WS_VISIBLE | ES_AUTOHSCROLL,
                                  16, 306, 324, 30, hwnd, (HMENU)ID_EDIT_AIINPUT, NULL, NULL);
        SendMessageW(g_hAiIn, WM_SETFONT, (WPARAM)g_hUiFont, TRUE);
        SendMessageW(g_hAiIn, 0x1501, TRUE, (LPARAM)L"Ask ArnavAI a math/physics/finance question...");

        hBtn = CreateWindowW(L"BUTTON", L"Ask ArnavAI", WS_CHILD | WS_VISIBLE | BS_PUSHBUTTON,
                             348, 306, 128, 30, hwnd, (HMENU)ID_BTN_ASKAI, NULL, NULL);
        SendMessageW(hBtn, WM_SETFONT, (WPARAM)g_hUiFont, TRUE);

        g_hRes = CreateWindowExW(WS_EX_CLIENTEDGE, L"EDIT", L"",
                                 WS_CHILD | WS_VISIBLE | WS_VSCROLL | ES_MULTILINE | ES_READONLY | ES_AUTOVSCROLL,
                                 16, 346, 460, 120, hwnd, (HMENU)ID_EDIT_RESULT, NULL, NULL);
        SendMessageW(g_hRes, WM_SETFONT, (WPARAM)g_hUiFont, TRUE);

        EvaluateCurrent();
        return 0;
    }
    case WM_CTLCOLORSTATIC:
        SetBkColor((HDC)wParam, RGB(242, 246, 252));
        return (LRESULT)g_hBgBrush;
    case WM_COMMAND:
    {
        WORD id = LOWORD(wParam);
        if (id == ID_BTN_EVAL)
            EvaluateCurrent();
        else if (id == ID_BTN_UNIT)
            QuickUnitConvert();
        else if (id == ID_BTN_ASKAI)
            AskAiMath();
        else if (id >= ID_BTN_BASE && id < ID_BTN_BASE + 20)
        {
            LPCWSTR lbl = g_BtnLabels[id - ID_BTN_BASE];
            if (wcscmp(lbl, L"C") == 0)
                SetWindowTextW(g_hExpr, L"");
            else if (wcscmp(lbl, L"=") == 0)
                EvaluateCurrent();
            else
                AppendToExpr(lbl);
        }
        return 0;
    }
    case WM_DESTROY:
        if (g_hTitleFont) DeleteObject(g_hTitleFont);
        if (g_hUiFont) DeleteObject(g_hUiFont);
        if (g_hDispFont) DeleteObject(g_hDispFont);
        if (g_hBgBrush) DeleteObject(g_hBgBrush);
        PostQuitMessage(0);
        return 0;
    }
    return DefWindowProcW(hwnd, msg, wParam, lParam);
}

int WINAPI wWinMain(HINSTANCE hInst, HINSTANCE hPrev, LPWSTR lpCmd, int nShow)
{
    WNDCLASSW wc = {0};
    HWND hwnd;
    MSG msg;

    wc.lpfnWndProc = WndProc;
    wc.hInstance = hInst;
    wc.hCursor = LoadCursorW(NULL, IDC_ARROW);
    wc.hbrBackground = CreateSolidBrush(RGB(242, 246, 252));
    wc.lpszClassName = L"ArnavCalcClass";
    RegisterClassW(&wc);

    hwnd = CreateWindowExW(0, L"ArnavCalcClass", L"ArnavCalc - AI Calculator",
                           WS_OVERLAPPED | WS_CAPTION | WS_SYSMENU | WS_MINIMIZEBOX,
                           CW_USEDEFAULT, CW_USEDEFAULT, 502, 512,
                           NULL, NULL, hInst, NULL);
    ShowWindow(hwnd, nShow);
    UpdateWindow(hwnd);

    while (GetMessageW(&msg, NULL, 0, 0) > 0)
    {
        TranslateMessage(&msg);
        DispatchMessageW(&msg);
    }
    return (int)msg.wParam;
}

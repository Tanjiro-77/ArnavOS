#include <windows.h>
#include <commctrl.h>
#include <stdio.h>
#include <stdlib.h>

#define ID_BTN_SCAN      101
#define ID_BTN_DIAGAI    102
#define ID_BTN_CLEANMEM  103
#define ID_BTN_STARTAI   104
#define ID_BTN_REPAIRSH  105
#define ID_BTN_STARTUP   106
#define ID_LIST_REPORT   107
#define ID_EDIT_AIDIAG   108

typedef LPCWSTR (WINAPI *PFN_AiQuery)(LPCWSTR lpPrompt);
typedef INT (WINAPI *PFN_AiGetStatus)(VOID);

static HWND g_hList = NULL;
static HWND g_hAiBox = NULL;
static HFONT g_hTitleFont = NULL;
static HFONT g_hUiFont = NULL;
static HFONT g_hMonoFont = NULL;
static HBRUSH g_hBgBrush = NULL;

static void AddReportLine(LPCWSTR lpText)
{
    if (g_hList)
        SendMessageW(g_hList, LB_ADDSTRING, 0, (LPARAM)lpText);
}

static BOOL CheckServiceRunning(LPCWSTR lpServiceName)
{
    SC_HANDLE hScm = OpenSCManagerW(NULL, NULL, SC_MANAGER_CONNECT);
    BOOL bRunning = FALSE;
    if (hScm)
    {
        SC_HANDLE hSvc = OpenServiceW(hScm, lpServiceName, SERVICE_QUERY_STATUS);
        if (hSvc)
        {
            SERVICE_STATUS ss;
            if (QueryServiceStatus(hSvc, &ss))
            {
                bRunning = (ss.dwCurrentState == SERVICE_RUNNING);
            }
            CloseServiceHandle(hSvc);
        }
        CloseServiceHandle(hScm);
    }
    return bRunning;
}

static void RunSystemScan(void)
{
    MEMORYSTATUSEX ms;
    ULARGE_INTEGER freeBytes, totalBytes;
    HKEY hKey;
    WCHAR szBuf[512];

    SendMessageW(g_hList, LB_RESETCONTENT, 0, 0);
    AddReportLine(L"=== ArnavOS System Health & AI Diagnostics ===");

    ms.dwLength = sizeof(ms);
    if (GlobalMemoryStatusEx(&ms))
    {
        _snwprintf(szBuf, _countof(szBuf) - 1,
                   L"[RAM] Load: %lu%% | Free: %I64u MB / %I64u MB",
                   ms.dwMemoryLoad,
                   ms.ullAvailPhys / (1024 * 1024),
                   ms.ullTotalPhys / (1024 * 1024));
        szBuf[_countof(szBuf) - 1] = L'\0';
        AddReportLine(szBuf);
    }

    if (GetDiskFreeSpaceExW(L"C:\\", &freeBytes, &totalBytes, NULL))
    {
        _snwprintf(szBuf, _countof(szBuf) - 1,
                   L"[DISK C:] Free: %I64u MB / %I64u MB",
                   freeBytes.QuadPart / (1024 * 1024),
                   totalBytes.QuadPart / (1024 * 1024));
        szBuf[_countof(szBuf) - 1] = L'\0';
        AddReportLine(szBuf);
    }

    AddReportLine(CheckServiceRunning(L"aisvc")
                  ? L"[SVC] ArnavAI Service (aisvc): RUNNING"
                  : L"[SVC] ArnavAI Service (aisvc): STOPPED (Click 'Start/Restart AI Service')");
    AddReportLine(CheckServiceRunning(L"WlanSvc")
                  ? L"[SVC] WLAN AutoConfig (WlanSvc): RUNNING"
                  : L"[SVC] WLAN AutoConfig (WlanSvc): STOPPED");
    AddReportLine(CheckServiceRunning(L"Themes")
                  ? L"[SVC] Themes Service: RUNNING"
                  : L"[SVC] Themes Service: STOPPED");

    if (RegOpenKeyExW(HKEY_CURRENT_USER, L"Software\\ArnavOS\\Shell", 0, KEY_READ, &hKey) == ERROR_SUCCESS)
    {
        DWORD dwMode = 1, dwSize = sizeof(DWORD);
        RegQueryValueExW(hKey, L"FloatingDockMode", NULL, NULL, (LPBYTE)&dwMode, &dwSize);
        _snwprintf(szBuf, _countof(szBuf) - 1,
                   L"[SHELL] Floating 3-Pill Taskbar Mode: %lu", dwMode);
        szBuf[_countof(szBuf) - 1] = L'\0';
        AddReportLine(szBuf);
        RegCloseKey(hKey);
    }
    else
    {
        AddReportLine(L"[SHELL] Shell registry defaults active (Click 'Repair Shell Defaults' to initialize)");
    }

    if (RegOpenKeyExW(HKEY_CURRENT_USER, L"Software\\Microsoft\\Windows\\CurrentVersion\\Run", 0, KEY_READ, &hKey) == ERROR_SUCCESS)
    {
        DWORD idx = 0;
        WCHAR valName[128], valData[256];
        DWORD nameLen, dataLen, type;
        AddReportLine(L"--- Startup Programs (HKCU\\...\\Run) ---");
        while (idx < 16)
        {
            nameLen = _countof(valName);
            dataLen = sizeof(valData);
            if (RegEnumValueW(hKey, idx, valName, &nameLen, NULL, &type, (LPBYTE)valData, &dataLen) != ERROR_SUCCESS)
                break;
            valData[_countof(valData) - 1] = L'\0';
            _snwprintf(szBuf, _countof(szBuf) - 1, L"  * %s -> %s", valName, valData);
            szBuf[_countof(szBuf) - 1] = L'\0';
            AddReportLine(szBuf);
            idx++;
        }
        RegCloseKey(hKey);
    }
}

static void RunAiDiagnosis(void)
{
    WCHAR szSummary[1024];
    WCHAR szLine[256];
    INT count, i;
    HMODULE hAi;

    szSummary[0] = L'\0';
    wcscat(szSummary, L"Analyze this ArnavOS health report and give 3 short optimization tips:\n");
    count = (INT)SendMessageW(g_hList, LB_GETCOUNT, 0, 0);
    for (i = 0; i < count && i < 10; i++)
    {
        if (SendMessageW(g_hList, LB_GETTEXTLEN, i, 0) < (LRESULT)_countof(szLine))
        {
            SendMessageW(g_hList, LB_GETTEXT, i, (LPARAM)szLine);
            if (wcslen(szSummary) + wcslen(szLine) + 4 < _countof(szSummary))
            {
                wcscat(szSummary, szLine);
                wcscat(szSummary, L"\n");
            }
        }
    }

    hAi = LoadLibraryW(L"aiapi.dll");
    if (hAi)
    {
        PFN_AiQuery pfnQuery = (PFN_AiQuery)GetProcAddress(hAi, "AiQuery");
        if (pfnQuery)
        {
            LPCWSTR lpRes = pfnQuery(szSummary);
            if (lpRes && lpRes[0])
                SetWindowTextW(g_hAiBox, lpRes);
            else
                SetWindowTextW(g_hAiBox, L"ArnavAI returned no response. Ensure aisvc or Ollama is running.");
        }
        FreeLibrary(hAi);
    }
    else
    {
        SetWindowTextW(g_hAiBox, L"aiapi.dll could not be loaded. Offline tip: keep ArnavAI service active and close idle background apps.");
    }
}

static void TrimWorkingSet(void)
{
    HMODULE hPsapi = LoadLibraryW(L"psapi.dll");
    SetProcessWorkingSetSize(GetCurrentProcess(), (SIZE_T)-1, (SIZE_T)-1);
    if (hPsapi)
        FreeLibrary(hPsapi);
    RunSystemScan();
    SetWindowTextW(g_hAiBox, L"Memory working set trimmed cleanly and system health rescanned.");
}

static void RestartAiService(void)
{
    SC_HANDLE hScm = OpenSCManagerW(NULL, NULL, SC_MANAGER_CONNECT);
    if (hScm)
    {
        SC_HANDLE hSvc = OpenServiceW(hScm, L"aisvc", SERVICE_START | SERVICE_STOP | SERVICE_QUERY_STATUS);
        if (hSvc)
        {
            SERVICE_STATUS ss;
            ControlService(hSvc, SERVICE_CONTROL_STOP, &ss);
            Sleep(300);
            StartServiceW(hSvc, 0, NULL);
            CloseServiceHandle(hSvc);
            SetWindowTextW(g_hAiBox, L"Requested ArnavAI (aisvc) restart. Re-scanning status...");
        }
        else
        {
            SetWindowTextW(g_hAiBox, L"Could not open aisvc service (check Administrator privileges).");
        }
        CloseServiceHandle(hScm);
    }
    RunSystemScan();
}

static void RepairShellDefaults(void)
{
    HKEY hKey;
    if (RegCreateKeyExW(HKEY_CURRENT_USER, L"Software\\ArnavOS\\Shell", 0, NULL, 0, KEY_WRITE, NULL, &hKey, NULL) == ERROR_SUCCESS)
    {
        DWORD val1 = 1, w = 880, h = 52, rad = 22, mar = 10, pos = 0, clk = 1, srch = 1;
        DWORD bg = RGB(242, 245, 250), fg = RGB(24, 28, 36);
        RegSetValueExW(hKey, L"FloatingDockMode", 0, REG_DWORD, (LPBYTE)&val1, sizeof(DWORD));
        RegSetValueExW(hKey, L"DockWidth", 0, REG_DWORD, (LPBYTE)&w, sizeof(DWORD));
        RegSetValueExW(hKey, L"DockHeight", 0, REG_DWORD, (LPBYTE)&h, sizeof(DWORD));
        RegSetValueExW(hKey, L"DockRadius", 0, REG_DWORD, (LPBYTE)&rad, sizeof(DWORD));
        RegSetValueExW(hKey, L"DockMargin", 0, REG_DWORD, (LPBYTE)&mar, sizeof(DWORD));
        RegSetValueExW(hKey, L"DockPosition", 0, REG_DWORD, (LPBYTE)&pos, sizeof(DWORD));
        RegSetValueExW(hKey, L"DockBgColor", 0, REG_DWORD, (LPBYTE)&bg, sizeof(DWORD));
        RegSetValueExW(hKey, L"DockTextColor", 0, REG_DWORD, (LPBYTE)&fg, sizeof(DWORD));
        RegSetValueExW(hKey, L"DockShowClock", 0, REG_DWORD, (LPBYTE)&clk, sizeof(DWORD));
        RegSetValueExW(hKey, L"DockShowSearch", 0, REG_DWORD, (LPBYTE)&srch, sizeof(DWORD));
        RegCloseKey(hKey);
        SendMessageTimeoutW(HWND_BROADCAST, WM_SETTINGCHANGE, 0, (LPARAM)L"ArnavOSShell", SMTO_ABORTIFHUNG, 1000, NULL);
        SetWindowTextW(g_hAiBox, L"Restored ArnavOS 3-Pill Floating Taskbar defaults and notified Explorer.");
    }
    RunSystemScan();
}

static LRESULT CALLBACK WndProc(HWND hwnd, UINT msg, WPARAM wParam, LPARAM lParam)
{
    switch (msg)
    {
    case WM_CREATE:
    {
        HWND hLbl, hBtn;
        g_hTitleFont = CreateFontW(-20, 0, 0, 0, FW_BOLD, FALSE, FALSE, FALSE,
                                   DEFAULT_CHARSET, OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS,
                                   CLEARTYPE_QUALITY, DEFAULT_PITCH | FF_SWISS, L"Segoe UI");
        g_hUiFont = CreateFontW(-14, 0, 0, 0, FW_NORMAL, FALSE, FALSE, FALSE,
                                DEFAULT_CHARSET, OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS,
                                CLEARTYPE_QUALITY, DEFAULT_PITCH | FF_SWISS, L"Segoe UI");
        g_hMonoFont = CreateFontW(-13, 0, 0, 0, FW_NORMAL, FALSE, FALSE, FALSE,
                                  DEFAULT_CHARSET, OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS,
                                  CLEARTYPE_QUALITY, FIXED_PITCH | FF_MODERN, L"Consolas");
        g_hBgBrush = CreateSolidBrush(RGB(240, 244, 250));

        hLbl = CreateWindowW(L"STATIC", L"ArnavDoctor - AI System Troubleshooter & Optimizer",
                             WS_CHILD | WS_VISIBLE, 18, 14, 640, 28, hwnd, NULL, NULL, NULL);
        SendMessageW(hLbl, WM_SETFONT, (WPARAM)g_hTitleFont, TRUE);

        hBtn = CreateWindowW(L"BUTTON", L"Scan System", WS_CHILD | WS_VISIBLE | BS_PUSHBUTTON,
                             18, 52, 120, 32, hwnd, (HMENU)ID_BTN_SCAN, NULL, NULL);
        SendMessageW(hBtn, WM_SETFONT, (WPARAM)g_hUiFont, TRUE);

        hBtn = CreateWindowW(L"BUTTON", L"Ask ArnavAI Doctor", WS_CHILD | WS_VISIBLE | BS_DEFPUSHBUTTON,
                             146, 52, 155, 32, hwnd, (HMENU)ID_BTN_DIAGAI, NULL, NULL);
        SendMessageW(hBtn, WM_SETFONT, (WPARAM)g_hUiFont, TRUE);

        hBtn = CreateWindowW(L"BUTTON", L"Optimize RAM", WS_CHILD | WS_VISIBLE | BS_PUSHBUTTON,
                             309, 52, 120, 32, hwnd, (HMENU)ID_BTN_CLEANMEM, NULL, NULL);
        SendMessageW(hBtn, WM_SETFONT, (WPARAM)g_hUiFont, TRUE);

        hBtn = CreateWindowW(L"BUTTON", L"Restart AI Service", WS_CHILD | WS_VISIBLE | BS_PUSHBUTTON,
                             437, 52, 145, 32, hwnd, (HMENU)ID_BTN_STARTAI, NULL, NULL);
        SendMessageW(hBtn, WM_SETFONT, (WPARAM)g_hUiFont, TRUE);

        hBtn = CreateWindowW(L"BUTTON", L"Repair Shell Defaults", WS_CHILD | WS_VISIBLE | BS_PUSHBUTTON,
                             590, 52, 160, 32, hwnd, (HMENU)ID_BTN_REPAIRSH, NULL, NULL);
        SendMessageW(hBtn, WM_SETFONT, (WPARAM)g_hUiFont, TRUE);

        g_hList = CreateWindowExW(WS_EX_CLIENTEDGE, L"LISTBOX", NULL,
                                  WS_CHILD | WS_VISIBLE | WS_VSCROLL | LBS_NOINTEGRALHEIGHT,
                                  18, 96, 732, 230, hwnd, (HMENU)ID_LIST_REPORT, NULL, NULL);
        SendMessageW(g_hList, WM_SETFONT, (WPARAM)g_hMonoFont, TRUE);

        g_hAiBox = CreateWindowExW(WS_EX_CLIENTEDGE, L"EDIT",
                                   L"Click 'Ask ArnavAI Doctor' to diagnose system health, services, and startup items.",
                                   WS_CHILD | WS_VISIBLE | WS_VSCROLL | ES_MULTILINE | ES_READONLY | ES_AUTOVSCROLL,
                                   18, 338, 732, 145, hwnd, (HMENU)ID_EDIT_AIDIAG, NULL, NULL);
        SendMessageW(g_hAiBox, WM_SETFONT, (WPARAM)g_hUiFont, TRUE);

        RunSystemScan();
        return 0;
    }
    case WM_CTLCOLORSTATIC:
        SetBkColor((HDC)wParam, RGB(240, 244, 250));
        return (LRESULT)g_hBgBrush;
    case WM_COMMAND:
        switch (LOWORD(wParam))
        {
        case ID_BTN_SCAN:     RunSystemScan(); break;
        case ID_BTN_DIAGAI:   RunAiDiagnosis(); break;
        case ID_BTN_CLEANMEM: TrimWorkingSet(); break;
        case ID_BTN_STARTAI:  RestartAiService(); break;
        case ID_BTN_REPAIRSH: RepairShellDefaults(); break;
        }
        return 0;
    case WM_DESTROY:
        if (g_hTitleFont) DeleteObject(g_hTitleFont);
        if (g_hUiFont) DeleteObject(g_hUiFont);
        if (g_hMonoFont) DeleteObject(g_hMonoFont);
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

    InitCommonControls();
    wc.lpfnWndProc = WndProc;
    wc.hInstance = hInst;
    wc.hCursor = LoadCursorW(NULL, IDC_ARROW);
    wc.hbrBackground = CreateSolidBrush(RGB(240, 244, 250));
    wc.lpszClassName = L"ArnavDoctorClass";
    RegisterClassW(&wc);

    hwnd = CreateWindowExW(0, L"ArnavDoctorClass", L"ArnavDoctor - AI System Troubleshooter",
                           WS_OVERLAPPED | WS_CAPTION | WS_SYSMENU | WS_MINIMIZEBOX,
                           CW_USEDEFAULT, CW_USEDEFAULT, 784, 535,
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

/*
 * PROJECT:     ArnavAI Background Service
 * LICENSE:     LGPL-2.1-or-later (https://spdx.org/licenses/LGPL-2.1-or-later)
 * PURPOSE:     System-wide AI daemon (Ollama + local offline intelligence)
 * COPYRIGHT:   Copyright 2026 Arnav Khari
 */

#include <windows.h>
#include <winhttp.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>

#define SVC_NAME  L"aisvc"
#define PIPE_NAME L"\\\\.\\pipe\\ArnavAI"

SERVICE_STATUS        g_ServiceStatus;
SERVICE_STATUS_HANDLE g_StatusHandle;
HANDLE                g_hPipe = INVALID_HANDLE_VALUE;
BOOL                  g_Running = TRUE;

static const char* GetRecommendedOllamaModel(void)
{
    MEMORYSTATUSEX ms;
    ZeroMemory(&ms, sizeof(ms));
    ms.dwLength = sizeof(ms);
    if (GlobalMemoryStatusEx(&ms))
    {
        ULONGLONG gb = ms.ullTotalPhys / (1024ULL * 1024ULL * 1024ULL);
        if (gb >= 16)
            return "llama3.1:8b";
        if (gb >= 7)
            return "llama3.2:3b";
    }
    return "qwen2.5:1.5b";
}

static void ReadAiRegConfig(WCHAR* host, DWORD hostLen, INTERNET_PORT* port, char* model, DWORD modelLen)
{
    lstrcpynW(host, L"localhost", hostLen);
    *port = 11434;
    lstrcpynA(model, GetRecommendedOllamaModel(), modelLen);

    HKEY hKey = NULL;
    if (RegOpenKeyExW(HKEY_LOCAL_MACHINE, L"SOFTWARE\\ArnavOS\\AI", 0, KEY_READ, &hKey) == ERROR_SUCCESS)
    {
        DWORD sz = hostLen * sizeof(WCHAR);
        RegQueryValueExW(hKey, L"EndpointHost", NULL, NULL, (LPBYTE)host, &sz);

        DWORD dwPort = 0, cbPort = sizeof(dwPort);
        if (RegQueryValueExW(hKey, L"EndpointPort", NULL, NULL, (LPBYTE)&dwPort, &cbPort) == ERROR_SUCCESS && dwPort > 0 && dwPort <= 65535)
            *port = (INTERNET_PORT)dwPort;

        WCHAR wModel[128] = {0};
        DWORD cbModel = sizeof(wModel);
        if (RegQueryValueExW(hKey, L"Model", NULL, NULL, (LPBYTE)wModel, &cbModel) == ERROR_SUCCESS && wModel[0])
            WideCharToMultiByte(CP_UTF8, 0, wModel, -1, model, modelLen, NULL, NULL);

        RegCloseKey(hKey);
    }
}

static void EscapeJsonString(LPCSTR src, char* dst, size_t dstSize)
{
    size_t j = 0;
    for (size_t i = 0; src[i] != '\0' && j + 3 < dstSize; ++i)
    {
        unsigned char c = (unsigned char)src[i];
        if (c == '"' || c == '\\')
        {
            dst[j++] = '\\';
            dst[j++] = (char)c;
        }
        else if (c == '\n')
        {
            dst[j++] = '\\';
            dst[j++] = 'n';
        }
        else if (c == '\r')
        {
            dst[j++] = '\\';
            dst[j++] = 'r';
        }
        else if (c == '\t')
        {
            dst[j++] = '\\';
            dst[j++] = 't';
        }
        else if (c >= 0x20)
        {
            dst[j++] = (char)c;
        }
    }
    dst[j] = '\0';
}

static LPSTR ExtractJsonResponseField(LPCSTR json)
{
    const char* key = "\"response\":\"";
    const char* p = strstr(json, key);
    if (!p)
        return NULL;
    p += strlen(key);

    size_t maxLen = strlen(p) + 1;
    char* out = (char*)malloc(maxLen);
    if (!out)
        return NULL;

    size_t j = 0;
    while (*p && *p != '"')
    {
        if (*p == '\\' && *(p + 1))
        {
            ++p;
            if (*p == 'n') out[j++] = '\n';
            else if (*p == 'r') out[j++] = '\r';
            else if (*p == 't') out[j++] = '\t';
            else out[j++] = *p;
        }
        else
        {
            out[j++] = *p;
        }
        ++p;
    }
    out[j] = '\0';
    return out;
}

static void BuildOfflineFallback(LPCSTR prompt, char* out, size_t outSize)
{
    char lower[512];
    size_t i = 0;
    for (; prompt[i] && i + 1 < sizeof(lower); ++i)
        lower[i] = (char)tolower((unsigned char)prompt[i]);
    lower[i] = '\0';

    MEMORYSTATUSEX ms;
    SYSTEM_INFO si;
    ZeroMemory(&ms, sizeof(ms));
    ms.dwLength = sizeof(ms);
    GlobalMemoryStatusEx(&ms);
    GetSystemInfo(&si);

    if (strstr(lower, "ram") || strstr(lower, "memory") || strstr(lower, "cpu") || strstr(lower, "health") || strstr(lower, "system"))
    {
        ULONGLONG totalMB = ms.ullTotalPhys / (1024ULL * 1024ULL);
        ULONGLONG availMB = ms.ullAvailPhys / (1024ULL * 1024ULL);
        _snprintf(out, outSize - 1,
                  "[ArnavAI Offline] ArnavOS 1.0.0-release | CPU Cores: %lu | RAM: %lu%% used (%llu MB free / %llu MB total) | Recommended Ollama model: %s.",
                  si.dwNumberOfProcessors, ms.dwMemoryLoad, availMB, totalMB, GetRecommendedOllamaModel());
    }
    else if (strstr(lower, "wifi") || strstr(lower, "network") || strstr(lower, "internet"))
    {
        _snprintf(out, outSize - 1,
                  "[ArnavAI Offline] WlanSvc is active. Open ArnavOS Settings -> Network & Wi-Fi (or run control ncpa.cpl) to manage Wi-Fi adapters and DNS.");
    }
    else if (strstr(lower, "theme") || strstr(lower, "dark") || strstr(lower, "light") || strstr(lower, "taskbar") || strstr(lower, "dock"))
    {
        _snprintf(out, outSize - 1,
                  "[ArnavAI Offline] Open ArnavOS Settings -> Taskbar & Dock or Themes & Display to switch between Floating Pill / Edge taskbar and Frosted Light / Dark Horizon themes.");
    }
    else if (strstr(lower, "cmd") || strstr(lower, "command") || strstr(lower, "terminal"))
    {
        _snprintf(out, outSize - 1,
                  "[ArnavAI Offline] Useful ArnavOS commands: 'ipconfig /all' (network), 'tasklist' (processes), 'dir /s' (search files), 'sc query aisvc' (AI service), 'arnav_ai_setup.cmd' (Ollama setup).");
    }
    else if (strstr(lower, "file") || strstr(lower, "folder"))
    {
        _snprintf(out, outSize - 1,
                  "[ArnavAI Offline] Tip: Use ArnavFiles for Quick Access navigation, or drag files into ArnavDropzone to hold, open, or copy paths across folders.");
    }
    else
    {
        _snprintf(out, outSize - 1,
                  "[ArnavAI Offline] Ollama is not running on localhost:11434 yet. Recommended model for this PC: %s. Run %%SystemRoot%%\\arnav_ai_setup.cmd once online to enable full LLM answers.",
                  GetRecommendedOllamaModel());
    }
    out[outSize - 1] = '\0';
}

VOID WINAPI ServiceCtrlHandler(DWORD request)
{
    switch (request)
    {
        case SERVICE_CONTROL_STOP:
        case SERVICE_CONTROL_SHUTDOWN:
            g_Running = FALSE;
            g_ServiceStatus.dwCurrentState = SERVICE_STOPPED;
            g_ServiceStatus.dwCheckPoint = 0;
            g_ServiceStatus.dwWaitHint = 0;
            SetServiceStatus(g_StatusHandle, &g_ServiceStatus);
            if (g_hPipe != INVALID_HANDLE_VALUE)
                CloseHandle(g_hPipe);
            break;
        default:
            break;
    }
}

LPSTR CallOllama(LPCSTR prompt)
{
    HINTERNET hSession = NULL, hConnect = NULL, hRequest = NULL;
    BOOL bResults = FALSE;
    LPSTR raw = NULL;
    LPSTR parsed = NULL;
    WCHAR host[128];
    INTERNET_PORT port = 11434;
    char model[128];

    ReadAiRegConfig(host, _countof(host), &port, model, sizeof(model));

    hSession = WinHttpOpen(L"ArnavAI/1.0", WINHTTP_ACCESS_TYPE_DEFAULT_PROXY, WINHTTP_NO_PROXY_NAME, WINHTTP_NO_PROXY_BYPASS, 0);
    if (hSession)
        hConnect = WinHttpConnect(hSession, host, port, 0);

    if (hConnect)
        hRequest = WinHttpOpenRequest(hConnect, L"POST", L"/api/generate", NULL, WINHTTP_NO_REFERER, WINHTTP_DEFAULT_ACCEPT_TYPES, 0);

    if (hRequest)
    {
        char escaped[1536];
        char postData[2048];
        EscapeJsonString(prompt, escaped, sizeof(escaped));
        _snprintf(postData, sizeof(postData) - 1,
                  "{\"model\":\"%s\",\"prompt\":\"%s\",\"stream\":false}",
                  model, escaped);
        postData[sizeof(postData) - 1] = '\0';
        bResults = WinHttpSendRequest(hRequest, L"Content-Type: application/json\r\n", (DWORD)-1L,
                                      (LPVOID)postData, (DWORD)strlen(postData), (DWORD)strlen(postData), 0);
    }

    if (bResults)
        bResults = WinHttpReceiveResponse(hRequest, NULL);

    if (bResults)
    {
        DWORD dwSize = 0;
        WinHttpQueryDataAvailable(hRequest, &dwSize);
        if (dwSize > 0 && dwSize < 65536)
        {
            raw = (LPSTR)malloc(dwSize + 1);
            if (raw)
            {
                DWORD dwRead = 0;
                if (WinHttpReadData(hRequest, (LPVOID)raw, dwSize, &dwRead))
                {
                    raw[dwRead] = '\0';
                    parsed = ExtractJsonResponseField(raw);
                    if (!parsed)
                        parsed = raw;
                    else
                        free(raw);
                }
                else
                {
                    free(raw);
                }
            }
        }
    }

    if (hRequest) WinHttpCloseHandle(hRequest);
    if (hConnect) WinHttpCloseHandle(hConnect);
    if (hSession) WinHttpCloseHandle(hSession);

    return parsed;
}

DWORD WINAPI PipeListenerThread(LPVOID lpParam)
{
    char buffer[1536];
    DWORD bytesRead, bytesWritten;

    while (g_Running)
    {
        g_hPipe = CreateNamedPipeW(
            PIPE_NAME,
            PIPE_ACCESS_DUPLEX,
            PIPE_TYPE_MESSAGE | PIPE_READMODE_MESSAGE | PIPE_WAIT,
            PIPE_UNLIMITED_INSTANCES,
            4096, 4096, 0, NULL);

        if (g_hPipe == INVALID_HANDLE_VALUE)
            break;

        if (ConnectNamedPipe(g_hPipe, NULL) ? TRUE : (GetLastError() == ERROR_PIPE_CONNECTED))
        {
            ZeroMemory(buffer, sizeof(buffer));
            if (ReadFile(g_hPipe, buffer, sizeof(buffer) - 1, &bytesRead, NULL))
            {
                LPSTR aiResponse = CallOllama(buffer);
                if (aiResponse)
                {
                    WriteFile(g_hPipe, aiResponse, (DWORD)strlen(aiResponse) + 1, &bytesWritten, NULL);
                    free(aiResponse);
                }
                else
                {
                    char fallback[1024];
                    BuildOfflineFallback(buffer, fallback, sizeof(fallback));
                    WriteFile(g_hPipe, fallback, (DWORD)strlen(fallback) + 1, &bytesWritten, NULL);
                }
            }
            DisconnectNamedPipe(g_hPipe);
        }
        CloseHandle(g_hPipe);
        g_hPipe = INVALID_HANDLE_VALUE;
    }
    return 0;
}

VOID WINAPI ServiceMain(DWORD argc, LPWSTR *argv)
{
    g_StatusHandle = RegisterServiceCtrlHandlerW(SVC_NAME, ServiceCtrlHandler);
    if (!g_StatusHandle)
        return;

    g_ServiceStatus.dwServiceType = SERVICE_WIN32_OWN_PROCESS;
    g_ServiceStatus.dwCurrentState = SERVICE_RUNNING;
    g_ServiceStatus.dwControlsAccepted = SERVICE_ACCEPT_STOP | SERVICE_ACCEPT_SHUTDOWN;
    SetServiceStatus(g_StatusHandle, &g_ServiceStatus);

    CreateThread(NULL, 0, PipeListenerThread, NULL, 0, NULL);

    while (g_Running)
    {
        Sleep(1000);
    }
}

int wmain(int argc, WCHAR* argv[])
{
    SERVICE_TABLE_ENTRYW ServiceTable[] =
    {
        { (LPWSTR)SVC_NAME, (LPSERVICE_MAIN_FUNCTIONW)ServiceMain },
        { NULL, NULL }
    };

    StartServiceCtrlDispatcherW(ServiceTable);
    return 0;
}

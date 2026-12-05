#include <windows.h>
#include <winhttp.h>
#include <stdio.h>
#include <stdlib.h>

#define SVC_NAME L"aisvc"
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
    LPSTR result = NULL;

    hSession = WinHttpOpen(L"ArnavAI/1.0", WINHTTP_ACCESS_TYPE_DEFAULT_PROXY, WINHTTP_NO_PROXY_NAME, WINHTTP_NO_PROXY_BYPASS, 0);
    if (hSession)
        hConnect = WinHttpConnect(hSession, L"localhost", 11434, 0);

    if (hConnect)
        hRequest = WinHttpOpenRequest(hConnect, L"POST", L"/api/generate", NULL, WINHTTP_NO_REFERER, WINHTTP_DEFAULT_ACCEPT_TYPES, 0);

    if (hRequest)
    {
        char postData[2048];
        _snprintf(postData, sizeof(postData) - 1,
                  "{\"model\": \"%s\", \"prompt\": \"%s\", \"stream\": false}",
                  GetRecommendedOllamaModel(), prompt);
        postData[sizeof(postData) - 1] = '\0';
        bResults = WinHttpSendRequest(hRequest, WINHTTP_NO_ADDITIONAL_HEADERS, 0, (LPVOID)postData, (DWORD)strlen(postData), (DWORD)strlen(postData), 0);
    }

    if (bResults)
        bResults = WinHttpReceiveResponse(hRequest, NULL);

    if (bResults)
    {
        DWORD dwSize = 0;
        WinHttpQueryDataAvailable(hRequest, &dwSize);
        if (dwSize > 0)
        {
            result = (LPSTR)malloc(dwSize + 1);
            if (result)
            {
                DWORD dwRead = 0;
                WinHttpReadData(hRequest, (LPVOID)result, dwSize, &dwRead);
                result[dwRead] = '\0';
            }
        }
    }

    if (hRequest) WinHttpCloseHandle(hRequest);
    if (hConnect) WinHttpCloseHandle(hConnect);
    if (hSession) WinHttpCloseHandle(hSession);

    return result;
}

DWORD WINAPI PipeListenerThread(LPVOID lpParam)
{
    char buffer[1024];
    DWORD bytesRead, bytesWritten;

    while (g_Running)
    {
        g_hPipe = CreateNamedPipeW(
            PIPE_NAME,
            PIPE_ACCESS_DUPLEX,
            PIPE_TYPE_MESSAGE | PIPE_READMODE_MESSAGE | PIPE_WAIT,
            PIPE_UNLIMITED_INSTANCES,
            1024, 1024, 0, NULL);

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
                    const char* error = "{\"error\": \"AI Service Unreachable\"}";
                    WriteFile(g_hPipe, error, (DWORD)strlen(error) + 1, &bytesWritten, NULL);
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

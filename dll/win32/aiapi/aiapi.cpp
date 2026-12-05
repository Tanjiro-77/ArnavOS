#include <windows.h>
#include <stdio.h>

#define PIPE_NAME L"\\\\.\\pipe\\ArnavAI"

extern "C" __declspec(dllexport)
LPCWSTR AiQuery(LPCWSTR lpPrompt) {
    static WCHAR response[2048];
    HANDLE hPipe;
    DWORD dwRead, dwWritten;

    hPipe = CreateFileW(PIPE_NAME, GENERIC_READ | GENERIC_WRITE, 0, NULL, OPEN_EXISTING, 0, NULL);
    if (hPipe != INVALID_HANDLE_VALUE)
    {
        char prompt[1024];
        WideCharToMultiByte(CP_ACP, 0, lpPrompt, -1, prompt, sizeof(prompt), NULL, NULL);
        WriteFile(hPipe, prompt, (DWORD)strlen(prompt) + 1, &dwWritten, NULL);

        char buffer[2048];
        if (ReadFile(hPipe, buffer, sizeof(buffer) - 1, &dwRead, NULL))
        {
            MultiByteToWideChar(CP_UTF8, 0, buffer, -1, response, 2048);
            CloseHandle(hPipe);
            return response;
        }
        CloseHandle(hPipe);
    }
    return L"Error connecting to AI service.";
}

extern "C" __declspec(dllexport)
VOID AiSummarize(LPCWSTR lpText) {
    WCHAR prompt[2048];
    _snwprintf(prompt, _countof(prompt) - 1, L"Summarize this: %s", lpText);
    prompt[_countof(prompt) - 1] = L'\0';
    AiQuery(prompt);
}

extern "C" __declspec(dllexport)
VOID AiExecuteIntent(LPCWSTR lpIntent) {
    WCHAR prompt[2048];
    _snwprintf(prompt, _countof(prompt) - 1, L"Execute this intent: %s", lpIntent);
    prompt[_countof(prompt) - 1] = L'\0';
    AiQuery(prompt);
}

extern "C" __declspec(dllexport)
INT AiGetStatus() {
    return 1; // Service connected
}

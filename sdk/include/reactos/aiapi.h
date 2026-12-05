#pragma once
#include <windows.h>

extern "C" {
    __declspec(dllexport) LPCWSTR AiQuery(LPCWSTR lpPrompt);
    __declspec(dllexport) VOID AiSummarize(LPCWSTR lpText);
    __declspec(dllexport) VOID AiExecuteIntent(LPCWSTR lpIntent);
    __declspec(dllexport) INT AiGetStatus();
}

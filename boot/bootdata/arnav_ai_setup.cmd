@echo off
title ArnavOS - Automatic Ollama & ArnavAI Setup
echo [ArnavOS] Checking system RAM and CPU for optimal Ollama model...

set MODEL=qwen2.5:1.5b
for /f "tokens=2 delims==" %%A in ('wmic ComputerSystem get TotalPhysicalMemory /value 2^>nul') do set RAM_BYTES=%%A
if defined RAM_BYTES (
    set RAM_MB=%RAM_BYTES:~0,-6%
    if %RAM_MB% GEQ 16000 (
        set MODEL=llama3.1:8b
    ) else if %RAM_MB% GEQ 7000 (
        set MODEL=llama3.2:3b
    )
)

echo [ArnavOS] Hardware-matched Ollama model: %MODEL%
reg add "HKLM\SOFTWARE\ArnavOS\AI" /v "EndpointHost" /t REG_SZ /d "localhost" /f >nul 2>&1
reg add "HKLM\SOFTWARE\ArnavOS\AI" /v "EndpointPort" /t REG_DWORD /d 11434 /f >nul 2>&1
reg add "HKLM\SOFTWARE\ArnavOS\AI" /v "Model" /t REG_SZ /d "%MODEL%" /f >nul 2>&1

where ollama >nul 2>&1
if %ERRORLEVEL% EQU 0 goto :pull_model

if exist "%SystemRoot%\extras\OllamaSetup.exe" (
    echo [ArnavOS] Installing bundled OllamaSetup.exe...
    start /wait "" "%SystemRoot%\extras\OllamaSetup.exe" /VERYSILENT /NORESTART
    goto :pull_model
)

echo [ArnavOS] Downloading Ollama installer via dwnl.exe...
dwnl.exe https://ollama.com/download/OllamaSetup.exe "%TEMP%\OllamaSetup.exe"
if exist "%TEMP%\OllamaSetup.exe" (
    echo [ArnavOS] Installing Ollama silently...
    start /wait "" "%TEMP%\OllamaSetup.exe" /VERYSILENT /NORESTART
) else (
    echo [ArnavOS] Could not download OllamaSetup.exe (offline). Using ArnavAI offline intelligence until online.
    goto :done
)

:pull_model
where ollama >nul 2>&1
if %ERRORLEVEL% EQU 0 (
    echo [ArnavOS] Starting Ollama server and pulling %MODEL%...
    start "" /b ollama serve >nul 2>&1
    ping 127.0.0.1 -n 4 >nul
    ollama pull %MODEL%
)

:done
sc start aisvc >nul 2>&1
echo [ArnavOS] ArnavAI setup complete.

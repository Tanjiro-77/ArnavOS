@echo off
title ArnavOS - Hardware-Aware Ollama & ArnavAI Setup
echo [ArnavOS] Checking system RAM for optimal Ollama model...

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

echo [ArnavOS] Selected model for this machine: %MODEL%
where ollama >nul 2>&1
if %ERRORLEVEL% NEQ 0 (
    echo [ArnavOS] Ollama not found. Place OllamaSetup.exe in %%SystemRoot%%\extras or download from https://ollama.com/download/OllamaSetup.exe
    if exist "%SystemRoot%\extras\OllamaSetup.exe" (
        echo [ArnavOS] Installing Ollama silently...
        start /wait "" "%SystemRoot%\extras\OllamaSetup.exe" /VERYSILENT /NORESTART
    )
)

where ollama >nul 2>&1
if %ERRORLEVEL% EQU 0 (
    echo [ArnavOS] Pulling %MODEL%...
    ollama pull %MODEL%
)
echo [ArnavOS] ArnavAI setup complete.

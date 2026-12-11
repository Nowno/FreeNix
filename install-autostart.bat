@echo off
setlocal

set "EXE=%~dp0Freenix.Agent.exe"
set "TASK=FreeNix Agent"

net session >nul 2>&1
if errorlevel 1 (
    powershell -NoProfile -Command "Start-Process -FilePath '%~f0' -Verb RunAs"
    exit /b
)

schtasks /Create /TN "%TASK%" /TR "\"%EXE%\"" /SC ONLOGON /RL HIGHEST /F
if errorlevel 1 (
    echo Failed to create task.
    pause
    exit /b 1
)

echo %EXE%" will now run at strart up
pause

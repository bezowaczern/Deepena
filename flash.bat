@echo off
setlocal
cd /d "%~dp0"
where py >nul 2>nul
if errorlevel 1 (
  python flash_windows.py
) else (
  py -3 flash_windows.py
)
set "result=%errorlevel%"
pause
exit /b %result%

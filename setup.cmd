@echo off
rem Drag your disc image (.iso) onto this file. See common\static-cling\tools\setup\setup.ps1.
powershell.exe -NoProfile -ExecutionPolicy Bypass -File "%~dp0common\static-cling\tools\setup\setup.ps1" -Root "%~dp0." -Disc "%~1"
set code=%errorlevel%
if not defined SETUP_NO_PAUSE pause
exit /b %code%

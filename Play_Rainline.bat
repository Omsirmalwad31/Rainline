@echo off
setlocal
pushd "%~dp0"
powershell.exe -NoProfile -ExecutionPolicy Bypass -File "%~dp0Launch.ps1" %*
set "RelayExit=%errorlevel%"
popd
if not "%RelayExit%"=="0" pause
exit /b %RelayExit%

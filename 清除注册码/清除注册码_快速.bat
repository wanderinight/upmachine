@echo off
REM 快速清除注册码（无提示，直接删除）
reg delete "HKCU\Software\PharmQCS\License" /v "LicenseKey" /f >nul 2>&1
reg delete "HKCU\Software\PharmQCS\License" /f >nul 2>&1
exit /b 0


@echo off
chcp 65001 >nul
echo ========================================
echo   清除 PharmQCS 注册码
echo ========================================
echo.

REM 检查注册表项是否存在
reg query "HKCU\Software\PharmQCS\License" /v "LicenseKey" >nul 2>&1
if %errorlevel% equ 0 (
    echo [信息] 检测到注册码，正在删除...
    reg delete "HKCU\Software\PharmQCS\License" /v "LicenseKey" /f >nul 2>&1
    if %errorlevel% equ 0 (
        echo [成功] 注册码已删除
    ) else (
        echo [错误] 删除注册码失败，请检查权限
        pause
        exit /b 1
    )
) else (
    echo [信息] 未找到注册码，可能已经删除或从未注册
)

REM 尝试删除整个注册表项（如果为空）
reg query "HKCU\Software\PharmQCS\License" >nul 2>&1
if %errorlevel% equ 0 (
    reg delete "HKCU\Software\PharmQCS\License" /f >nul 2>&1
    if %errorlevel% equ 0 (
        echo [信息] 注册表项已清理
    )
)

echo.
echo ========================================
echo   操作完成
echo ========================================
echo.
pause


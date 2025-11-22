@echo off
chcp 65001 >nul
setlocal enabledelayedexpansion

echo ========================================
echo   授权码生成工具
echo ========================================
echo.
echo 说明：请输入设备序列号（机器码）来生成授权码
echo 提示：输入 'exit' 或 'quit' 退出程序
echo.

:loop
set /p "deviceSerial=请输入机器码: "

if /i "!deviceSerial!"=="exit" goto :end
if /i "!deviceSerial!"=="quit" goto :end

if "!deviceSerial!"=="" (
    echo 错误：机器码不能为空，请重新输入
    echo.
    goto :loop
)

rem 调用 PowerShell 生成 MD5 哈希并格式化为授权码
rem 格式：5 + MD5前10位 + 1 + MD5后22位 + 2
for /f "delims=" %%i in ('powershell -NoProfile -Command "$input='!deviceSerial!'; $md5=New-Object System.Security.Cryptography.MD5CryptoServiceProvider; $bytes=$md5.ComputeHash([System.Text.Encoding]::UTF8.GetBytes($input)); $hash=[System.BitConverter]::ToString($bytes).Replace('-','').ToUpper(); $str1=$hash.Substring(0,10); $str2=$hash.Substring(10); $licenseKey='5'+$str1+'1'+$str2+'2'; $licenseKey"') do set "licenseKey=%%i"

if "!licenseKey!"=="" (
    echo 错误：授权码生成失败，请检查机器码格式
    echo.
    goto :loop
)

echo.
echo ========================================
echo   生成结果
echo ========================================
echo 机器码: !deviceSerial!
echo 授权码: !licenseKey!
echo ========================================
echo.

goto :loop

:end
echo.
echo 感谢使用，再见！
pause

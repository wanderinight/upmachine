@echo off
chcp 65001 >nul
setlocal enabledelayedexpansion

echo ========================================
echo   授权码生成工具
echo ========================================
echo.
echo 正在查找U盘中的 machine_code.txt 文件...
echo.

rem 查找U盘（遍历D-Z盘符）
set "usbDrive="
for %%d in (D E F G H I J K L M N O P Q R S T U V W X Y Z) do (
    if exist %%d:\machine_code.txt (
        set "usbDrive=%%d:"
        goto :found
    )
)

:found
if "!usbDrive!"=="" (
    echo 错误：未找到U盘或 machine_code.txt 文件
    echo 请确保U盘已插入，且U盘根目录存在 machine_code.txt 文件
    echo.
    pause
    exit /b 1
)

echo 找到U盘：!usbDrive!
echo 正在读取 machine_code.txt 文件...
echo.

rem 读取machine_code.txt文件内容
set "deviceSerial="
for /f "usebackq delims=" %%i in ("!usbDrive!\machine_code.txt") do (
    set "deviceSerial=%%i"
    goto :read_done
)

:read_done
if "!deviceSerial!"=="" (
    echo 错误：machine_code.txt 文件为空或读取失败
    echo.
    pause
    exit /b 1
)

rem 去除前后空格
set "deviceSerial=!deviceSerial: =!"

if "!deviceSerial!"=="" (
    echo 错误：机器码不能为空
    echo.
    pause
    exit /b 1
)

echo 读取到的机器码: !deviceSerial!
echo 正在生成授权码...
echo.

rem 调用 PowerShell 生成 MD5 哈希并格式化为授权码
rem 格式：5 + MD5前10位 + 1 + MD5后22位 + 2
for /f "delims=" %%i in ('powershell -NoProfile -Command "$input='!deviceSerial!'; $md5=New-Object System.Security.Cryptography.MD5CryptoServiceProvider; $bytes=$md5.ComputeHash([System.Text.Encoding]::UTF8.GetBytes($input)); $hash=[System.BitConverter]::ToString($bytes).Replace('-','').ToUpper(); $str1=$hash.Substring(0,10); $str2=$hash.Substring(10); $licenseKey='5'+$str1+'1'+$str2+'2'; $licenseKey"') do set "licenseKey=%%i"

if "!licenseKey!"=="" (
    echo 错误：授权码生成失败，请检查机器码格式
    echo.
    pause
    exit /b 1
)

rem 将授权码写入license.txt文件
echo !licenseKey! > "!usbDrive!\license.txt"

if not exist "!usbDrive!\license.txt" (
    echo 错误：授权码文件写入失败
    echo.
    pause
    exit /b 1
)

echo.
echo ========================================
echo   生成结果
echo ========================================
echo U盘路径: !usbDrive!
echo 机器码: !deviceSerial!
echo 授权码: !licenseKey!
echo.
echo 授权码已保存到: !usbDrive!\license.txt
echo ========================================
echo.
echo 授权码生成完成！
pause

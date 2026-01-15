@echo off
chcp 65001 >nul
setlocal enabledelayedexpansion

echo ========================================
echo   Qt6 应用自动打包脚本
echo ========================================
echo.

:: 设置路径变量
set "SOURCE_DIR=F:\code\PharmQCS\PharmQCS\x64\release"
set "DESKTOP_DIR=%USERPROFILE%\Desktop"
set "TARGET_DIR=%DESKTOP_DIR%\release"
set "QT_ENV_BAT=F:\QT\6.10.1\msvc2022_64\bin\qtenv2.bat"

:: 步骤1: 检查源目录是否存在
echo [1/4] 检查源目录...
if not exist "%SOURCE_DIR%" (
    echo 错误: 源目录不存在: %SOURCE_DIR%
    pause
    exit /b 1
)
echo      源目录存在: %SOURCE_DIR%
echo.

:: 步骤2: 如果桌面存在release文件夹，先删除
echo [2/4] 清理目标目录...
if exist "%TARGET_DIR%" (
    echo      正在删除已存在的 release 文件夹...
    rmdir /s /q "%TARGET_DIR%"
    if exist "%TARGET_DIR%" (
        echo 错误: 无法删除目标目录，请检查是否有文件被占用
        pause
        exit /b 1
    )
    echo      已删除旧的 release 文件夹
) else (
    echo      目标目录不存在，无需删除
)
echo.

:: 步骤3: 拷贝release文件夹到桌面
echo [3/4] 复制文件到桌面...
xcopy "%SOURCE_DIR%" "%TARGET_DIR%\" /e /i /h /y
if errorlevel 1 (
    echo 错误: 复制文件失败
    pause
    exit /b 1
)
echo      复制完成
echo.

:: 步骤4: 调用Qt环境并运行windeployqt6
echo [4/4] 运行 windeployqt6...
echo.

:: 检查Qt环境批处理文件是否存在
if not exist "%QT_ENV_BAT%" (
    echo 错误: 未找到Qt环境批处理文件: %QT_ENV_BAT%
    pause
    exit /b 1
)

:: 先打开Qt环境
echo      正在加载Qt环境...
call "%QT_ENV_BAT%"

:: 进入目标目录
cd /d "%TARGET_DIR%"

:: 运行windeployqt6
echo      正在运行 windeployqt6 pharmqcs.exe ...
windeployqt6 pharmqcs.exe

if errorlevel 1 (
    echo.
    echo 警告: windeployqt6 可能执行失败，请检查输出
) else (
    echo.
    echo ========================================
    echo   打包完成！
    echo   输出目录: %TARGET_DIR%
    echo ========================================
)

echo.
pause

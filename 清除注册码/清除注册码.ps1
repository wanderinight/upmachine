# PowerShell 脚本：清除 PharmQCS 注册码
# 使用方法：右键以管理员身份运行，或在 PowerShell 中执行

Write-Host "========================================" -ForegroundColor Cyan
Write-Host "  清除 PharmQCS 注册码" -ForegroundColor Cyan
Write-Host "========================================" -ForegroundColor Cyan
Write-Host ""

$registryPath = "HKCU:\Software\PharmQCS\License"
$valueName = "LicenseKey"

try {
    # 检查注册表项是否存在
    if (Test-Path $registryPath) {
        # 检查值是否存在
        $value = Get-ItemProperty -Path $registryPath -Name $valueName -ErrorAction SilentlyContinue
        
        if ($value) {
            Write-Host "[信息] 检测到注册码，正在删除..." -ForegroundColor Yellow
            Remove-ItemProperty -Path $registryPath -Name $valueName -Force -ErrorAction Stop
            Write-Host "[成功] 注册码已删除" -ForegroundColor Green
        } else {
            Write-Host "[信息] 未找到注册码值" -ForegroundColor Yellow
        }
        
        # 检查注册表项是否还有其他值
        $remainingValues = Get-ItemProperty -Path $registryPath -ErrorAction SilentlyContinue
        if ($remainingValues) {
            $valueCount = ($remainingValues.PSObject.Properties | Where-Object { $_.Name -ne 'PSPath' -and $_.Name -ne 'PSParentPath' -and $_.Name -ne 'PSChildName' -and $_.Name -ne 'PSDrive' -and $_.Name -ne 'PSProvider' }).Count
            if ($valueCount -eq 0) {
                Write-Host "[信息] 注册表项为空，正在删除..." -ForegroundColor Yellow
                Remove-Item -Path $registryPath -Force -ErrorAction Stop
                Write-Host "[成功] 注册表项已删除" -ForegroundColor Green
            }
        } else {
            Write-Host "[信息] 注册表项为空，正在删除..." -ForegroundColor Yellow
            Remove-Item -Path $registryPath -Force -ErrorAction Stop
            Write-Host "[成功] 注册表项已删除" -ForegroundColor Green
        }
    } else {
        Write-Host "[信息] 未找到注册表项，可能已经删除或从未注册" -ForegroundColor Yellow
    }
    
    Write-Host ""
    Write-Host "========================================" -ForegroundColor Cyan
    Write-Host "  操作完成" -ForegroundColor Cyan
    Write-Host "========================================" -ForegroundColor Cyan
    Write-Host ""
    
} catch {
    Write-Host "[错误] 操作失败: $($_.Exception.Message)" -ForegroundColor Red
    Write-Host ""
    Read-Host "按 Enter 键退出"
    exit 1
}

Read-Host "按 Enter 键退出"


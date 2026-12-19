<#
.SYNOPSIS
  Chép code của nhóm (thư mục firmware/) vào dự án TouchGFX/CubeMX thật.

.DESCRIPTION
  Chạy SAU khi đã tạo dự án bằng TouchGFX Designer (KE_HOACH_BTL.md mục 6.1).
  - firmware/Core/Inc/*.h, firmware/Core/Src/*.c  -> <Project>/Core/Inc, <Project>/Core/Src
  - firmware/TouchGFX/gui/**                      -> <Project>/TouchGFX/gui   (GHI ĐÈ Model,
    MainView, MainPresenter mặc định của Designer – đó là các file "của mình", Designer không sinh lại)
  - Sinh lại app_users_db.c từ data/users.txt thẳng vào dự án.
  Không đụng vào thư mục generated/, file .ioc, .touchgfx.

.EXAMPLE
  powershell -ExecutionPolicy Bypass -File tools\copy_to_project.ps1 -Project AlcoholMeter
#>
param(
  [string]$Project = "AlcoholMeter"
)

$ErrorActionPreference = "Stop"
$root = Split-Path -Parent $PSScriptRoot
$proj = Join-Path $root $Project

if (-not (Test-Path (Join-Path $proj "TouchGFX"))) {
  Write-Error "Không thấy dự án '$proj' (thiếu thư mục TouchGFX). Hãy tạo dự án bằng TouchGFX Designer trước."
}

Write-Host "Nhớ COMMIT trước khi chép (để còn quay lại nếu cần)." -ForegroundColor Yellow

Copy-Item (Join-Path $root "firmware\Core\Inc\*.h") (Join-Path $proj "Core\Inc") -Force
Copy-Item (Join-Path $root "firmware\Core\Src\*.c") (Join-Path $proj "Core\Src") -Force
Copy-Item (Join-Path $root "firmware\TouchGFX\gui\*") (Join-Path $proj "TouchGFX\gui") -Recurse -Force

python (Join-Path $root "tools\gen_users.py") --out (Join-Path $proj "Core\Src\app_users_db.c")
if ($LASTEXITCODE -ne 0) {
  throw "gen_users.py thất bại (exit code $LASTEXITCODE). Kiểm tra lại data\users.txt."
}

Write-Host "Đã chép xong. Tiếp theo: làm theo docs\TICH_HOP_MAIN.md, rồi CubeIDE -> Refresh -> Build." -ForegroundColor Green

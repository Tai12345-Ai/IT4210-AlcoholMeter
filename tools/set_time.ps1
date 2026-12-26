<#
.SYNOPSIS
  Đặt giờ DS1307 trên kit theo đồng hồ máy tính, qua cáp USB (ST-LINK Virtual COM).
.EXAMPLE
  powershell -ExecutionPolicy Bypass -File tools\set_time.ps1
.EXAMPLE
  powershell -ExecutionPolicy Bypass -File tools\set_time.ps1 -Port COM5
#>
param([string]$Port)

$ErrorActionPreference = "Stop"
if (-not $Port) {
  $dev = Get-CimInstance Win32_PnPEntity -Filter "Name LIKE '%(COM%'" |
         Where-Object { $_.Name -match "ST-?Link" } | Select-Object -First 1
  if (-not $dev) { Write-Host "Không thấy kit. Hãy cắm cáp USB, hoặc thêm -Port COMx." -ForegroundColor Red; exit 1 }
  $Port = [regex]::Match($dev.Name, "COM\d+").Value
}

$sp = New-Object System.IO.Ports.SerialPort $Port, 115200, "None", 8, "One"
$sp.ReadTimeout = 300
try {
  try { $sp.Open() }
  catch { Write-Host "Không mở được $Port. Đóng chương trình đang xem log rồi thử lại." -ForegroundColor Red; exit 1 }

  # Gửi đúng lúc vừa sang giây mới để giờ không bị lệch
  Start-Sleep -Milliseconds (1000 - (Get-Date).Millisecond)
  $inv = [Globalization.CultureInfo]::InvariantCulture
  $now = (Get-Date).ToString("yyyy-MM-dd HH:mm:ss", $inv)
  $sp.DiscardInBuffer()
  $sp.Write("`nT=$now`n")

  $end = (Get-Date).AddSeconds(3)
  while ((Get-Date) -lt $end) {
    try { $line = $sp.ReadLine() } catch [TimeoutException] { continue }
    if ($line -match "Da dat gio tu PC") { Write-Host "OK: đã đặt giờ $now ($Port)" -ForegroundColor Green; exit 0 }
    if ($line -match "Loi ghi DS1307|Lenh sai") { Write-Host "Kit báo lỗi: $($line.Trim())" -ForegroundColor Red; exit 1 }
  }
  Write-Host "Kit không trả lời. Kiểm tra kit đã chạy và đã nạp bản code mới chưa." -ForegroundColor Red
  exit 1
} finally { if ($sp.IsOpen) { $sp.Close() } }

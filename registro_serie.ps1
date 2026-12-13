# Guarda en registro_nevera.csv todo lo que envia el Arduino por el puerto serie, con fecha y hora.
# Uso: powershell -ExecutionPolicy Bypass -File registro_serie.ps1 [-Puerto COM7] [-Horas 24]
param([string]$Puerto = 'COM7', [double]$Horas = 24)
$salida = Join-Path $PSScriptRoot 'registro_nevera.csv'
$fin = (Get-Date).AddHours($Horas)
$p = $null
while ((Get-Date) -lt $fin) {
  try {
    if ($null -eq $p -or -not $p.IsOpen) {
      $p = New-Object System.IO.Ports.SerialPort $Puerto, 9600
      $p.DtrEnable = $false; $p.RtsEnable = $false; $p.ReadTimeout = 5000; $p.NewLine = "`n"
      $p.Open()
      Add-Content -Path $salida -Value ("{0},PC,puerto {1} abierto" -f (Get-Date -Format 'yyyy-MM-dd HH:mm:ss'), $Puerto) -Encoding utf8
    }
    $l = $p.ReadLine().Trim()
    if ($l.Length -gt 0) { Add-Content -Path $salida -Value ("{0},{1}" -f (Get-Date -Format 'yyyy-MM-dd HH:mm:ss'), $l) -Encoding utf8 }
  } catch [System.TimeoutException] {
  } catch {
    try { if ($p) { $p.Close() } } catch {}
    $p = $null
    Start-Sleep -Seconds 5
  }
}
if ($p) { $p.Close() }

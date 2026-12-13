# Guarda en registro_nevera.csv todo lo que envia el Arduino por el puerto serie, con fecha y hora.
# Uso: powershell -ExecutionPolicy Bypass -File registro_serie.ps1 [-Puerto COM7] [-Horas 24]
param([string]$Puerto = 'COM7', [double]$Horas = 24)
$salida = Join-Path $PSScriptRoot 'registro_nevera.csv'
$orden = Join-Path $PSScriptRoot 'orden.txt'      # escribir aqui una orden (D, X, R 4, F -18, ?, L) para enviarla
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
    if (Test-Path $orden) {                      # orden pendiente: se envia al Arduino y se borra el archivo
      $t = (Get-Content $orden -Raw).Trim(); Remove-Item $orden
      if ($t.Length -gt 0) { $p.Write($t + "`n"); Add-Content -Path $salida -Value ("{0},PC,orden enviada: {1}" -f (Get-Date -Format 'yyyy-MM-dd HH:mm:ss'), $t) -Encoding utf8 }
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

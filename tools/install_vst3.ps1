# Copia el Kick Explorer compilado a C:\Program Files\Common Files\VST3, la carpeta que leen FL Studio, Ableton y los demás.
# Windows pide permiso de administrador. Uso: powershell -ExecutionPolicy Bypass -File tools\install_vst3.ps1
$name = "Kick Explorer.vst3"
$src = Join-Path $PSScriptRoot "..\build\plugin\KickExplorer_artefacts\Release\VST3\$name"
$dest = Join-Path $env:CommonProgramFiles "VST3\$name"
if (-not (Test-Path -LiteralPath $src)) { Write-Host "Falta compilarlo: no está $src"; exit 1 }
$src = (Resolve-Path -LiteralPath $src).Path

$admin = ([Security.Principal.WindowsPrincipal][Security.Principal.WindowsIdentity]::GetCurrent()).IsInRole([Security.Principal.WindowsBuiltInRole]::Administrator)
if (-not $admin) {
  try { $p = Start-Process powershell -Verb RunAs -Wait -PassThru -ArgumentList @('-NoProfile', '-ExecutionPolicy', 'Bypass', '-File', "`"$PSCommandPath`"") }
  catch { Write-Host "No se instaló: hay que aceptar el aviso de Windows."; exit 1 }
  if ($p.ExitCode -ne 0) { Write-Host "No se pudo copiar. Si el DAW está abierto con Kick Explorer cargado, cerralo y probá de nuevo."; exit 1 }
  Write-Host "Instalado en $dest"
  exit 0
}
robocopy $src $dest /MIR /R:2 /W:1 /NFL /NDL /NJH /NJS | Out-Null
if ($LASTEXITCODE -ge 8) { exit 1 }
exit 0

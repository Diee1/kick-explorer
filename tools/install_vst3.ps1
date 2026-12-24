# Copies the Kick Explorer you have just built to C:\Program Files\Common Files\VST3, the folder FL Studio, Ableton and the rest read.
# Windows asks for administrator permission. Usage: powershell -ExecutionPolicy Bypass -File tools\install_vst3.ps1
$name = "Kick Explorer.vst3"
$src = Join-Path $PSScriptRoot "..\build\plugin\KickExplorer_artefacts\Release\VST3\$name"
$dest = Join-Path $env:CommonProgramFiles "VST3\$name"
if (-not (Test-Path -LiteralPath $src)) { Write-Host "Build it first: there is no $src"; exit 1 }
$src = (Resolve-Path -LiteralPath $src).Path

$admin = ([Security.Principal.WindowsPrincipal][Security.Principal.WindowsIdentity]::GetCurrent()).IsInRole([Security.Principal.WindowsBuiltInRole]::Administrator)
if (-not $admin) {
  try { $p = Start-Process powershell -Verb RunAs -Wait -PassThru -ArgumentList @('-NoProfile', '-ExecutionPolicy', 'Bypass', '-File', "`"$PSCommandPath`"") }
  catch { Write-Host "Not installed: Windows needs you to accept its warning."; exit 1 }
  if ($p.ExitCode -ne 0) { Write-Host "It couldn't be copied. If your DAW is open with Kick Explorer loaded, close it and try again."; exit 1 }
  Write-Host "Installed in $dest"
  exit 0
}
robocopy $src $dest /MIR /R:2 /W:1 /NFL /NDL /NJH /NJS | Out-Null
if ($LASTEXITCODE -ge 8) { exit 1 }
exit 0

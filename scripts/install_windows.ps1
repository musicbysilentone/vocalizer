# VOCALIZER installer for Windows - copies the VST3 to the standard folder.
# Run via Install-VOCALIZER.bat (asks for administrator rights, needed for Program Files).
$ErrorActionPreference = "Stop"
$here = Split-Path -Parent $MyInvocation.MyCommand.Path
$vst3Dir = Join-Path $env:CommonProgramFiles "VST3"
$target = Join-Path $vst3Dir "VOCALIZER.vst3"

Write-Host "Installing VOCALIZER.vst3 -> $vst3Dir"
New-Item -ItemType Directory -Force $vst3Dir | Out-Null
if (Test-Path $target) { Remove-Item -Recurse -Force $target }
Copy-Item -Recurse (Join-Path $here "VOCALIZER.vst3") $vst3Dir

Write-Host ""
Write-Host "Done. Start your DAW and rescan plugins."
Write-Host "Hotovo. Spustte DAW a znovu prohledejte pluginy."
Read-Host "Press Enter to close"

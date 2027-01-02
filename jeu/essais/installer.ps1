# Essai de l'installation par double-clic sur un Windows jetable : installer, vérifier, enlever. Lancé avant l'essai du mode jeu (mode-jeu.yml).
param([string]$Fabrique = 'fabrique')
$ErrorActionPreference = 'Stop'; $ProgressPreference = 'SilentlyContinue'; $rates = 0; $Fabrique = (Resolve-Path $Fabrique).Path; $T = "$env:RUNNER_TEMP\don"; $p = "$env:LOCALAPPDATA\CyberOS\programmes"; $k = 'HKCU:\Software\Microsoft\Windows\CurrentVersion\Run'
function Noter($ok, $t) { if (-not $ok) { $script:rates++ }; Write-Host "$(if ($ok) { '  ok   ' } else { '  RATÉ ' })$t" }
function Lance { @(Get-Process cyberos_jeu -ErrorAction SilentlyContinue | Where-Object Path -eq "$p\cyberos_jeu.exe").Count }
New-Item -ItemType Directory -Force $T | Out-Null; Copy-Item "$Fabrique\cyberos_jeu.exe", "$PSScriptRoot\..\Installer le mode jeu.cmd", "$PSScriptRoot\..\Enlever le mode jeu.cmd" $T
Set-Content "$T\cyberos_jeu.exe" "[ZoneTransfer]`r`nZoneId=3" -Stream Zone.Identifier   # comme un fichier venu du web
foreach ($fois in 1, 2) {   # deux fois : réinstaller par-dessus doit marcher aussi
  Start-Process "$T\Installer le mode jeu.cmd" -ArgumentList silence -WindowStyle Hidden; foreach ($i in 1..40) { Start-Sleep -Milliseconds 500; if ((Lance) -eq 1) { break } }; Start-Sleep 4; $v = (Get-ItemProperty $k).'CyberOS mode jeu'
  Noter ($v -eq "`"$p\cyberos_jeu.exe`"" -and (Lance) -eq 1) "installé ($fois) : lancé, et prévu à chaque session ($v)"; Noter (-not (Get-Item "$p\cyberos_jeu.exe" -Stream Zone.Identifier -ErrorAction SilentlyContinue)) 'la copie installée ne porte plus la marque du web'
}
Start-Process "$T\Enlever le mode jeu.cmd" -ArgumentList silence -WindowStyle Hidden; foreach ($i in 1..40) { Start-Sleep -Milliseconds 500; if (-not (Test-Path $p)) { break } }; Start-Sleep 1
Noter (-not (Get-ItemProperty $k).'CyberOS mode jeu' -and -not (Test-Path $p) -and -not (Lance)) 'enlevé : plus rien ne tourne ni ne se lance'
Remove-Item $T -Recurse -Force; Write-Host $(if ($rates) { "$rates contrôle(s) raté(s)" } else { 'tout est bon' }); if ($rates) { exit 1 }

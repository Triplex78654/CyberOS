# Menu de mesure des jeux. Ouvert par « Mesurer un jeu.cmd » ou par le menu Démarrer de CyberOS.
param([switch]$Admin)
$ErrorActionPreference = 'Stop'; $mesure = Join-Path $PSScriptRoot 'mesurer_jeu.ps1'
$eleve = ([Security.Principal.WindowsPrincipal][Security.Principal.WindowsIdentity]::GetCurrent()).IsInRole([Security.Principal.WindowsBuiltInRole]::Administrator)
if (-not $eleve -and -not $Admin) { Start-Process powershell.exe -Verb RunAs -ArgumentList '-NoProfile', '-ExecutionPolicy', 'Bypass', '-File', "`"$PSCommandPath`"", '-Admin'; return }
while ($true) {
  Write-Host "`nMesure des jeux"
  $c = (Read-Host "1. Mesurer un jeu`n2. Voir mes mesures`n0. Quitter`nTon choix").Trim(); if ($c -eq '0' -or $c -eq '') { return }
  try { if ($c -eq '1') { & $mesure -Quoi (Read-Host 'Que mesures-tu ? Par exemple : mon Windows, ou CyberOS') } elseif ($c -eq '2') { & $mesure -Tableau } } catch { Write-Host "`n$($_.Exception.Message)" -ForegroundColor Yellow }
}

# CyberOS, le menu : tout se lance d'ici, sans ligne de commande. Ouvert par « CyberOS.cmd ».
param([switch]$Admin)
# Le « Contrôle intelligent des applications » de Windows bride les scripts non signés : mieux vaut le dire que de planter
if ($ExecutionContext.SessionState.LanguageMode -ne 'FullLanguage') { Write-Host "Windows bride ce menu : le Contrôle intelligent des applications est actif sur ce PC, et CyberOS n'est pas signé.`nIl se règle dans Sécurité Windows, Contrôle des applications et du navigateur. Le couper retire une protection, à toi de décider ; il peut se remettre ensuite." -ForegroundColor Yellow; Read-Host 'Entrée pour fermer' | Out-Null; return }
$ErrorActionPreference = 'Stop'; $ici = $PSScriptRoot; $mesure = @("$ici\..\mesure_jeu\mesurer_jeu.ps1", "$ici\mesure\mesurer_jeu.ps1") | Where-Object { Test-Path $_ } | Select-Object -First 1
$EVAL = 'https://www.microsoft.com/fr-fr/evalcenter/download-windows-11-enterprise'; $NORMALE = 'https://www.microsoft.com/fr-fr/software-download/windows11'
function Oui($q) { (Read-Host "$q (oui/non)") -match '^\s*o' }
# L'ISO officielle est cherchée là où un navigateur la range ; sinon on montre où la prendre
function Choisir-Iso {
  $ou = @([Environment]::GetFolderPath('Desktop'), "$env:USERPROFILE\Downloads", [Environment]::GetFolderPath('MyDocuments'), $ici) + @(Get-PSDrive -PSProvider FileSystem | ForEach-Object Root)
  $l = @($ou | Select-Object -Unique | ForEach-Object { Get-ChildItem $_ -Filter *.iso -File -ErrorAction SilentlyContinue } | Where-Object { $_.Length -gt 4GB -and $_.Name -notmatch 'cyberos' } | Sort-Object FullName -Unique)
  if (-not $l.Count) { Write-Host "`nAucune ISO de Windows 11 trouvée. Prends-en une chez Microsoft, puis relance ce menu :`n  pour essayer, gratuite pendant 90 jours : $EVAL`n  avec ta licence                         : $NORMALE"; if (Oui 'Ouvrir la page de la version d''essai ?') { Start-Process $EVAL }; return }
  for ($i = 0; $i -lt $l.Count; $i++) { Write-Host "  $($i + 1). $($l[$i].FullName)  ($([math]::Round($l[$i].Length / 1GB, 1)) Go)" }
  $n = if ($l.Count -eq 1) { 1 } else { [int](Read-Host 'Laquelle ?') }; $l[$n - 1].FullName
}
function Nom-Compte { do { $n = (Read-Host 'Nom de ton compte sur CyberOS').Trim() } until ($n -match '^[\p{L}\p{N} _-]{1,20}$'); $n }
function Choisir-Niveau { Write-Host "`n  1. CyberOS   : sans pub ni collecte, réglé pour les jeux, rien d'utile en moins`n  2. Maximum   : encore moins de programmes, mais sans recherche Windows ni impression"; if ((Read-Host 'Niveau (1 ou 2)') -eq '2') { 'maximum' } else { 'cyberos' } }
function Faire($quoi) {
  switch ($quoi) {
    '1' { Write-Host "`nConseil : prends l'ISO de la version d'essai (Entreprise). C'est elle qui a été testée dans ce mode. Une édition Famille n'y a jamais été essayée."; $iso = Choisir-Iso; if (-not $iso) { return }; $niveau = Choisir-Niveau; Write-Host ''; & "$ici\a_cote.ps1" -Iso $iso -Niveau $niveau
      if (-not (Oui "`nLe faire maintenant ? Rien n'est effacé, et tout s'enlève avec le choix 2")) { return }; & "$ici\a_cote.ps1" -Iso $iso -Niveau $niveau -Compte (Nom-Compte) -Faire; if (Oui 'Redémarrer maintenant ?') { & shutdown.exe /r /t 5 } }
    '2' { if (Oui 'Enlever CyberOS de ce PC, avec tout ce qu''il contient ?') { & "$ici\a_cote.ps1" -Enlever } }
    '3' { $iso = Choisir-Iso; if (-not $iso) { return }; & "$ici\fabriquer.ps1" -Iso $iso -Niveau (Choisir-Niveau) -Compte (Nom-Compte) -Sortie (Join-Path (Split-Path $iso) 'CyberOS.iso') }
    '4' { & $mesure -Quoi (Read-Host 'Que mesures-tu ? Par exemple : mon Windows, ou CyberOS') }
    '5' { & $mesure -Tableau }
  }
}
$eleve = ([Security.Principal.WindowsPrincipal][Security.Principal.WindowsIdentity]::GetCurrent()).IsInRole([Security.Principal.WindowsBuiltInRole]::Administrator)
if (-not $eleve -and -not $Admin) { Start-Process powershell.exe -Verb RunAs -ArgumentList '-NoProfile', '-ExecutionPolicy', 'Bypass', '-File', "`"$PSCommandPath`"", '-Admin'; return }
while ($true) {
  Write-Host "`nCyberOS`n  1. Essayer CyberOS à côté de ce Windows (rien n'est effacé)`n  2. Enlever CyberOS de ce PC`n  3. Fabriquer une ISO CyberOS, pour une clé USB ou une machine virtuelle`n  4. Mesurer un jeu`n  5. Voir mes mesures`n  0. Quitter"
  $c = (Read-Host 'Ton choix').Trim(); if ($c -eq '0' -or $c -eq '') { return }
  try { Faire $c } catch { Write-Host "`n$($_.Exception.Message)" -ForegroundColor Yellow }
}

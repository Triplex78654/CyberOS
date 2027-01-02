# Essai de l'ISO dans une machine virtuelle jetable : même mesure pour Windows d'origine, CyberOS et CyberOS maximum.
# Tout est écrit sur le port série de la machine virtuelle : aucun réseau ni partage nécessaire.
param([switch]$Installer)
$ErrorActionPreference = 'Continue'; $ProgressPreference = 'SilentlyContinue'; $ici = $PSScriptRoot; $racine = Split-Path $ici; . "$racine\installation\commun.ps1"
function Serie([string[]]$l) { foreach ($i in 1..5) { try { $s = New-Object IO.Ports.SerialPort COM1, 115200; $s.Encoding = New-Object Text.UTF8Encoding $false; $s.NewLine = "`n"; $s.Open(); foreach ($x in $l) { $s.WriteLine($x) }; $s.Close(); return } catch { Start-Sleep 1 } } }
function Suivante($n) { Set-Content "$ici\etape.txt" $n; Serie "$(Get-Date -Format HH:mm) redémarrage (étape $n)"; & shutdown.exe /r /t 3; exit }
$etape = if (Test-Path "$ici\etape.txt") { [int](Get-Content "$ici\etape.txt") } else { 0 }; $niveau = Niveau; $rapide = Test-Path "$ici\rapide.txt"   # essai rapide : installation, une seule mesure courte, contrôles

$mode = if (Test-Path "$ici\mode.txt") { (Get-Content "$ici\mode.txt" -Raw).Trim() }; if ($mode) { . "$ici\etapes_a_cote.ps1"; return }

if ($Installer) {
  # Première session : les mises à jour et le Store sont mis en pause dans les trois cas, sinon ils fausseraient la comparaison
  $k = 'HKLM:\SOFTWARE\Microsoft\WindowsUpdate\UX\Settings'; $d = (Get-Date).ToUniversalTime(); foreach ($n in 'PauseUpdates', 'PauseFeatureUpdates', 'PauseQualityUpdates') { $e = if ($n -eq 'PauseUpdates') { 'ExpiryTime' } else { 'EndTime' }; Set-ItemProperty $k "$($n)StartTime" $d.ToString('yyyy-MM-ddTHH:mm:ssZ'); Set-ItemProperty $k "$n$e" $d.AddDays(7).ToString('yyyy-MM-ddTHH:mm:ssZ') }
  New-Item 'HKLM:\SOFTWARE\Policies\Microsoft\WindowsStore' -Force | Out-Null; Set-ItemProperty 'HKLM:\SOFTWARE\Policies\Microsoft\WindowsStore' AutoDownload 2 -Type DWord
  $a = New-ScheduledTaskAction -Execute powershell.exe -Argument "-NoProfile -ExecutionPolicy Bypass -WindowStyle Hidden -File $ici\etapes.ps1"
  Register-ScheduledTask 'CYBEROS essai' -Action $a -Trigger (New-ScheduledTaskTrigger -AtStartup) -User SYSTEM -RunLevel Highest -Settings (New-ScheduledTaskSettingsSet -ExecutionTimeLimit 0 -AllowStartIfOnBatteries) -Force | Out-Null
  $o = Get-CimInstance Win32_OperatingSystem; $v = Get-ItemProperty 'HKLM:\SOFTWARE\Microsoft\Windows NT\CurrentVersion'
  Serie (@("=== ${niveau} : $($o.Caption) $($v.DisplayVersion) $($v.CurrentBuild).$($v.UBR), $env:NUMBER_OF_PROCESSORS cœurs") + @(Get-Content $JOURNAL -Encoding UTF8 -ErrorAction SilentlyContinue))
  if ($rapide) { Start-Sleep 30; Suivante 3 }; Set-Content "$ici\etape.txt" 1; Start-Sleep 480; Suivante 1
}
switch ($etape) {
  { $_ -in 1, 2, 3 } {
    # La mesure est faite par un programme de 28 Ko : PowerShell est fermé pendant ce temps et ne compte pas
    $s = $etape + 1; Set-Content "$ici\etape.txt" $s
    # En plus, au niveau maximum : le même Windows sans son bureau (explorateur, menu Démarrer), pour savoir ce que rapporterait un bureau écrit par nous
    $sans = if ($niveau -eq 'maximum' -and $etape -eq 3 -and -not $rapide) { "reg add `"HKLM\SOFTWARE\Microsoft\Windows NT\CurrentVersion\Winlogon`" /v AutoRestartShell /t REG_DWORD /d 0 /f`r`ntaskkill /f /im explorer.exe`r`ntaskkill /f /im StartMenuExperienceHost.exe`r`ntaskkill /f /im ShellHost.exe`r`ntaskkill /f /im SearchHost.exe`r`ntaskkill /f /im TextInputHost.exe`r`n`"$ici\releve.exe`" $niveau-sans-bureau 90 120 `"$ici\releve.txt`" serie`r`nreg add `"HKLM\SOFTWARE\Microsoft\Windows NT\CurrentVersion\Winlogon`" /v AutoRestartShell /t REG_DWORD /d 1 /f`r`n" }
    Set-Content "$ici\mesure.cmd" "@echo off`r`n`"$ici\releve.exe`" $niveau-$etape $(if ($rapide) { '120 60' } else { '420 300' }) `"$ici\releve.txt`" serie`r`n${sans}shutdown /r /t 5" -Encoding ascii
    Start-Process cmd.exe -ArgumentList '/c', "`"$ici\mesure.cmd`"" -WindowStyle Hidden; exit }
  4 {
    Start-Sleep 120; $b = @(Get-WinEvent -FilterHashtable @{ LogName = 'Microsoft-Windows-Diagnostics-Performance/Operational'; Id = 100 } -MaxEvents 6 -ErrorAction SilentlyContinue | ForEach-Object { $x = [xml]$_.ToXml(); [math]::Round($x.Event.EventData.Data.Where({ $_.Name -eq 'BootTime' })[0].'#text' / 1000, 1) })
    Serie "DEMARRAGE;$niveau;$($b -join ' / ') s"
    # Le contrôle se fait dans la session de Joueur : ses réglages sont à lui. La tâche l'y lance avec les droits d'administrateur
    $a = New-ScheduledTaskAction -Execute powershell.exe -Argument "-NoProfile -ExecutionPolicy Bypass -WindowStyle Hidden -Command `"& { & '$racine\installation\controle.ps1'; & '$ici\recherche.ps1' } *>&1 | Out-File '$ici\controle.txt' -Encoding utf8; Set-Content '$ici\controle_fini.txt' 1`""
    Register-ScheduledTask 'CYBEROS controle' -Action $a -Principal (New-ScheduledTaskPrincipal -UserId Joueur -LogonType Interactive -RunLevel Highest) -Force | Out-Null; Start-ScheduledTask 'CYBEROS controle'
    foreach ($i in 1..60) { if (Test-Path "$ici\controle_fini.txt") { break }; Start-Sleep 5 }
    Serie (@("=== Contrôle de $niveau") + @(Get-Content "$ici\controle.txt" -Encoding UTF8 -ErrorAction SilentlyContinue))
    Serie ("=== Qui ouvre des pages web cachées (WebView2) : " + ((Get-CimInstance Win32_Process -Filter "Name='msedgewebview2.exe'" | ForEach-Object { [regex]::Match($_.CommandLine, 'webview-exe-name=(\S+)').Groups[1].Value } | Group-Object | ForEach-Object { "$($_.Count) pour $($_.Name)" }) -join ', '))
    Serie ("=== Services en marche : " + ((Get-Service | Where-Object Status -eq Running | ForEach-Object Name) -join ', '))
    Serie ("=== Applis : " + ((Get-AppxPackage -AllUsers | Where-Object { -not $_.IsFramework } | ForEach-Object Name | Sort-Object -Unique) -join ', '))
    Serie ("=== Tâches actives : " + ((Get-ScheduledTask | Where-Object State -ne Disabled | ForEach-Object { $_.TaskPath.Replace('\Microsoft\Windows\', '') + $_.TaskName } | Sort-Object) -join ', '))
    Serie 'FIN'; Start-Sleep 3; & shutdown.exe /s /t 3 }
}

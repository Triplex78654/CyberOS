# Essai complet dans une machine virtuelle : mesure un Windows 11 neuf, puis après le niveau 1, puis après le niveau 2.
# Chaque étape se termine par un redémarrage. Deux mesures du même état donnent la marge d'erreur.
$ErrorActionPreference = 'Continue'; $ici = 'C:\OEM'; $partage = '\\host.lan\Data'; $etape = if (Test-Path "$ici\etape.txt") { [int](Get-Content "$ici\etape.txt") } else { 0 }
function Partager { foreach ($f in 'journal.txt', 'mesures.json') { if (Test-Path "$ici\$f") { Copy-Item "$ici\$f" "$partage\$f" -Force -ErrorAction SilentlyContinue } } }
function Dire($t) { Add-Content "$ici\journal.txt" "$(Get-Date -Format HH:mm) $t" -Encoding UTF8; Partager }
function Suivante($n) { Set-Content "$ici\etape.txt" $n; Dire 'redémarrage'; shutdown.exe /r /t 5; exit }
function Mesure($nom) {
  $cpu = @(); $eng = @(); $lib = @(); $pro = @(); $ser = @()
  foreach ($i in 1..12) { Start-Sleep 5; $m = Get-CimInstance Win32_PerfFormattedData_PerfOS_Memory; $cpu += (Get-CimInstance Win32_PerfFormattedData_PerfOS_Processor -Filter "Name='_Total'").PercentProcessorTime; $eng += $m.CommittedBytes / 1MB; $lib += $m.AvailableMBytes; $pro += @(Get-Process).Count; $ser += @(Get-Service | Where-Object Status -eq 'Running').Count }
  $d = Get-CimInstance Win32_LogicalDisk -Filter "DeviceID='C:'"; $a = @(Get-AppxPackage -AllUsers | Where-Object { -not $_.IsFramework } | ForEach-Object Name | Sort-Object -Unique)
  $b = Get-WinEvent -FilterHashtable @{ LogName = 'Microsoft-Windows-Diagnostics-Performance/Operational'; Id = 100 } -MaxEvents 1 -ErrorAction SilentlyContinue; $s = if ($b) { [math]::Round(([xml]$b.ToXml()).Event.EventData.Data.Where({ $_.Name -eq 'BootTime' })[0].'#text' / 1000, 1) }
  $r = [pscustomobject]@{ etat = $nom; processus = [math]::Round(($pro | Measure-Object -Average).Average); services = [math]::Round(($ser | Measure-Object -Average).Average); engageeMo = [math]::Round(($eng | Measure-Object -Average).Average); libreMo = [math]::Round(($lib | Measure-Object -Average).Average); processeur = [math]::Round(($cpu | Measure-Object -Average).Average, 1)
    disqueGo = [math]::Round(($d.Size - $d.FreeSpace) / 1GB, 2); applis = $a.Count; taches = @(Get-ScheduledTask | Where-Object State -ne 'Disabled').Count; demarrageS = $s }
  $v = @(); if (Test-Path "$ici\mesures.json") { (Get-Content "$ici\mesures.json" -Raw -Encoding UTF8 | ConvertFrom-Json) | ForEach-Object { $v += $_ } }; $v += $r; ConvertTo-Json -InputObject $v -Depth 4 | Set-Content "$ici\mesures.json" -Encoding UTF8
  Dire ("MESURE {0} : {1} processus, {2} services, {3} Mo engagés, {4} Mo libres, processeur {5} %, disque {6} Go, {7} applis, {8} tâches, démarrage {9} s" -f $r.etat, $r.processus, $r.services, $r.engageeMo, $r.libreMo, $r.processeur, $r.disqueGo, $r.applis, $r.taches, $r.demarrageS); $a
}
function Securite {
  $p = Get-MpComputerStatus; $u = try { $s = (New-Object -ComObject Microsoft.Update.Session).CreateUpdateSearcher(); "$($s.Search('IsInstalled=0').Updates.Count) mise(s) à jour proposée(s)" } catch { "échec : $($_.Exception.Message)" }
  Dire "sécurité : Defender $($p.RealTimeProtectionEnabled), pare-feu $((Get-NetFirewallProfile | ForEach-Object Enabled) -join '/'), contrôle de compte $((Get-ItemProperty 'HKLM:\SOFTWARE\Microsoft\Windows\CurrentVersion\Policies\System').EnableLUA), Windows Update répond : $u, Store présent : $([bool](Get-AppxPackage -AllUsers Microsoft.WindowsStore)), Xbox présent : $([bool](Get-AppxPackage -AllUsers Microsoft.GamingApp))"
}
function Niveau2([string[]]$options) { Dire "niveau 2 $options"; & powershell.exe -NoProfile -ExecutionPolicy Bypass -File "$ici\recette\niveau2.ps1" @options 2>&1 | ForEach-Object { if ("$_" -match '^  (ok|raté)|raté\(s\)|Déjà' -or $_ -is [System.Management.Automation.ErrorRecord]) { Dire "  $_" } } }
function Calme($minutes) { Start-Sleep ($minutes * 60) }

switch ($etape) {
  0 {
    $o = Get-CimInstance Win32_OperatingSystem; $v = Get-ItemProperty 'HKLM:\SOFTWARE\Microsoft\Windows NT\CurrentVersion'; Dire "$($o.Caption), version $($v.DisplayVersion), build $($v.CurrentBuild).$($v.UBR), $([math]::Round($o.TotalVisibleMemorySize / 1MB, 1)) Go, $env:NUMBER_OF_PROCESSORS cœurs, langue $((Get-UICulture).Name)"
    # Mises à jour suspendues une semaine, comme le bouton des Paramètres : elles fausseraient les mesures
    $k = 'HKLM:\SOFTWARE\Microsoft\WindowsUpdate\UX\Settings'; $d = (Get-Date).ToUniversalTime(); foreach ($n in 'PauseUpdates', 'PauseFeatureUpdates', 'PauseQualityUpdates') { $e = if ($n -eq 'PauseUpdates') { 'ExpiryTime' } else { 'EndTime' }; Set-ItemProperty $k "$($n)StartTime" $d.ToString('yyyy-MM-ddTHH:mm:ssZ'); Set-ItemProperty $k "$n$e" $d.AddDays(7).ToString('yyyy-MM-ddTHH:mm:ssZ') }
    Calme 10; Suivante 1 }
  1 { Calme 8; Mesure 'neuf, 1re mesure' | Set-Content "$ici\applis_avant.txt" -Encoding UTF8; Suivante 2 }
  2 {
    Calme 8; [void](Mesure 'neuf, 2e mesure'); Securite; $p = @('-NoProfile', '-ExecutionPolicy', 'Bypass', '-File', "$ici\Win11Debloat\Win11Debloat.ps1", '-Silent', '-Config', "$ici\recette\CYBEROS_profil_nettoyage.json")
    & powershell.exe @p 2>&1 | Out-File "$ici\niveau1.txt" -Encoding UTF8; Dire "niveau 1 appliqué, code $LASTEXITCODE"; Suivante 3 }
  3 {
    Calme 8; $a = Mesure 'niveau 1'; Dire "applis enlevées : $((Compare-Object (Get-Content "$ici\applis_avant.txt" -Encoding UTF8) $a | Where-Object SideIndicator -eq '<=' | ForEach-Object InputObject) -join ', ')"
    Niveau2 '-Appliquer'; Suivante 4 }
  4 {
    Calme 8; [void](Mesure 'niveau 2'); Securite; Niveau2 '-Annuler'; Niveau2 '-Appliquer', '-SansImprimante', '-SansRecherche'; Suivante 5 }
  5 {
    Calme 8; [void](Mesure 'niveau 2, sans impression ni index'); Niveau2 '-Annuler'; Niveau2 '-Appliquer', '-SansImprimante', '-SansRecherche', '-SansOneDrive', '-SansArrierePlan'; Suivante 6 }
  6 {
    Calme 8; [void](Mesure 'niveau 2, toutes les options'); Securite; Dire "plus gros services restants : $((Get-CimInstance Win32_Service -Filter "State='Running'" | Group-Object ProcessId | ForEach-Object { [pscustomobject]@{ n = ($_.Group.Name -join '+'); m = (Get-Process -Id $_.Name -ErrorAction SilentlyContinue).PrivateMemorySize64 / 1MB } } | Sort-Object m -Descending | Select-Object -First 14 | ForEach-Object { "$($_.n) $([math]::Round($_.m))" }) -join ', ')"
    Dire "plus gros programmes : $((Get-Process | Sort-Object PrivateMemorySize64 -Descending | Select-Object -First 16 | ForEach-Object { "$($_.Name) $([math]::Round($_.PrivateMemorySize64 / 1MB))" }) -join ', ')"
    Dire "WebView2, qui s'en sert : $((Get-CimInstance Win32_Process -Filter "Name='msedgewebview2.exe'" | ForEach-Object { [pscustomobject]@{ n = $(if ($_.CommandLine -match '--webview-exe-name=(\S+)') { $Matches[1] } else { 'inconnu' }); m = (Get-Process -Id $_.ProcessId -ErrorAction SilentlyContinue).PrivateMemorySize64 / 1MB } } | Group-Object n | ForEach-Object { "$($_.Name) $([math]::Round(($_.Group | Measure-Object m -Sum).Sum)) Mo en $($_.Count)" }) -join ', ')"
    Niveau2 '-Annuler'; Dire 'FIN'; Set-Content "$partage\fini.txt" 'fini' }
}

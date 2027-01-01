# Essai de la recette de nettoyage sur un Windows 11 jetable : à blanc, pour de vrai, puis contrôle de chaque valeur et de la sécurité.
param([string]$Recette = "$PSScriptRoot/../recette", [string]$Sortie = "$PSScriptRoot/../resultats")
$Recette = (Resolve-Path $Recette).Path; New-Item -ItemType Directory -Force $Sortie | Out-Null; $Sortie = (Resolve-Path $Sortie).Path
. "$PSScriptRoot/commun.ps1"
$VERSION = '2026.12.28-r2'; $EMPREINTE = '629793c0ce840f21b7dbe7b649e604ab04b85fcb'

function Etat {
  $m = Get-CimInstance Win32_PerfFormattedData_PerfOS_Memory; $s = @(Get-Service); $a = @(powershell.exe -NoProfile -Command 'Get-AppxPackage -AllUsers | Where-Object { -not $_.IsFramework } | ForEach-Object Name | Sort-Object -Unique')
  [pscustomobject]@{ processus = @(Get-Process).Count; services = @($s | Where-Object Status -eq 'Running').Count; memoireEngageeMo = [math]::Round($m.CommittedBytes / 1MB); memoireLibreMo = [int]$m.AvailableMBytes
    taches = @(Get-ScheduledTask | Where-Object State -ne 'Disabled').Count; applis = $a.Count; listeApplis = $a; listeServices = @($s | Where-Object Status -eq 'Running' | ForEach-Object Name) }
}
function Securite {
  $r = { param($c, $n) try { Get-ItemPropertyValue $c $n -ErrorAction Stop } catch { 'absent' } }; $d = try { Get-MpComputerStatus -ErrorAction Stop } catch { $null }
  [ordered]@{ 'Defender installé' = [bool](Get-Service WinDefend -ErrorAction SilentlyContinue); 'Defender, démarrage' = "$((Get-Service WinDefend -ErrorAction SilentlyContinue).StartType)"; 'protection en temps réel' = "$($d.RealTimeProtectionEnabled)"
    'pare-feu' = (Get-NetFirewallProfile | ForEach-Object { "$($_.Name)=$($_.Enabled)" }) -join ' '; 'contrôle de compte' = & $r 'HKLM:\SOFTWARE\Microsoft\Windows\CurrentVersion\Policies\System' 'EnableLUA'
    'SmartScreen (règle)' = & $r 'HKLM:\SOFTWARE\Policies\Microsoft\Windows\System' 'EnableSmartScreen'; 'SmartScreen (réglage)' = & $r 'HKLM:\SOFTWARE\Microsoft\Windows\CurrentVersion\Explorer' 'SmartScreenEnabled'
    'Windows Update, démarrage' = "$((Get-Service wuauserv).StartType)"; 'mises à jour bloquées' = & $r 'HKLM:\SOFTWARE\Policies\Microsoft\Windows\WindowsUpdate\AU' 'NoAutoUpdate'
    'isolation du noyau' = & $r 'HKLM:\SYSTEM\CurrentControlSet\Control\DeviceGuard\Scenarios\HypervisorEnforcedCodeIntegrity' 'Enabled' }
}
# Relit dans le registre chaque valeur que la version testée de Win11Debloat écrit pour notre profil
function Registre {
  $ok = 0; $non = @(); $absents = @(); $f = (Get-Content "$dossier/Config/Features.json" -Raw -Encoding utf8 | ConvertFrom-Json).Features
  foreach ($t in ((Get-Content "$Recette/CYBEROS_profil_nettoyage.json" -Raw -Encoding utf8 | ConvertFrom-Json).Tweaks | Where-Object Value)) {
    $x = $f | Where-Object FeatureId -eq $t.Name; if (-not $x) { $absents += $t.Name; continue }; if (-not $x.RegistryKey) { continue }; $cle = ''
    foreach ($l in (Get-Content "$dossier/Regfiles/$($x.RegistryKey)")) {
      if ($l -match '^\[(-?)(HKEY_[^\]]+)\]') { $cle = if ($Matches[1]) { '' } else { "Registry::$($Matches[2])" }; continue }
      if (-not $cle -or $l -notmatch '^(?:"(?<n>[^"]*)"|(?<n>@))=(?<d>.*)$') { continue }; $n = if ($Matches.n -eq '@') { '(default)' } else { $Matches.n }; $d = $Matches.d
      $lu = try { Get-ItemPropertyValue -LiteralPath $cle -Name $n -ErrorAction Stop } catch { $null }
      $bon = if ($d -eq '-') { $null -eq $lu } elseif ($d -match '^dword:(.+)$') { $null -ne $lu -and [uint32]$lu -eq [convert]::ToUInt32($Matches[1], 16) } elseif ($d -match '^hex') { $null -ne $lu } else { "$lu" -eq ($d.Trim('"') -replace '\\\\', '\') }
      if ($bon) { $ok++ } else { $non += "$($t.Name) : $cle, $n attendu $d, lu $lu" } } }
  [pscustomobject]@{ bonnes = $ok; manquantes = $non; absents = $absents }
}
function Debloat([string[]]$plus) { $a = @('-NoProfile', '-ExecutionPolicy', 'Bypass', '-File', "$dossier/Win11Debloat.ps1", '-Silent', '-Config', "$Recette/CYBEROS_profil_nettoyage.json") + $plus; & powershell.exe @a 2>&1 | Out-String -Width 220 }

[void][Ecran]::Regler(1920, 1080); Start-Sleep 2; Systeme
$dossier = Join-Path ([IO.Path]::GetTempPath()) 'Win11Debloat'; git clone -q --depth 1 --branch $VERSION https://github.com/Raphire/Win11Debloat $dossier
if ((git -C $dossier rev-parse HEAD) -ne $EMPREINTE) { throw 'Win11Debloat : ce n''est pas la version vérifiée' }; Dire "Win11Debloat $VERSION, version vérifiée"
Ouvrir-Bureau; Start-Sleep 45; $avant = Etat; $secu1 = Securite; $reg1 = Registre; Dire "avant : $($reg1.bonnes) valeurs déjà en place, $($reg1.manquantes.Count) à changer"
Degager; [System.Windows.Forms.SendKeys]::SendWait('^{ESC}'); Start-Sleep 5; Photo 'n1_demarrer_avant'; [System.Windows.Forms.SendKeys]::SendWait('{ESC}')

Dire "`n== À blanc (-WhatIf)"; Debloat '-WhatIf' | Set-Content "$Sortie/nettoyage_a_blanc.txt" -Encoding utf8; $regB = Registre; $bouge = Compare-Object $reg1.manquantes $regB.manquantes | ForEach-Object InputObject; if ($bouge) { Dire "valeurs différentes : $($bouge -join ' ; ')" }; $appB = (Etat).listeApplis
# Windows installe parfois une appli tout seul pendant l'essai : seule une appli disparue compte
$parties = @($avant.listeApplis | Where-Object { $_ -notin $appB }); $venues = @($appB | Where-Object { $_ -notin $avant.listeApplis }); if ($venues) { Dire "arrivées toutes seules pendant ce temps : $($venues -join ', ')" }; if ($parties) { Dire "disparues : $($parties -join ', ')" }
Dire "après l'essai à blanc : $($regB.bonnes) valeurs en place (avant : $($reg1.bonnes)), $($appB.Count) applis (avant : $($avant.applis))"; $blanc = $regB.bonnes -eq $reg1.bonnes -and -not $parties; Dire "rien n'a changé : $blanc"

Dire "`n== Pour de vrai"; $h = [Diagnostics.Stopwatch]::StartNew(); Debloat @() | Set-Content "$Sortie/nettoyage_reel.txt" -Encoding utf8; Dire "durée : $([math]::Round($h.Elapsed.TotalSeconds)) s"
Start-Sleep 45; $apres = Etat; $secu2 = Securite; $reg2 = Registre
Dire "registre : $($reg2.bonnes) valeurs en place, $($reg2.manquantes.Count) manquantes"; $reg2.manquantes | ForEach-Object { Dire "    $_" }; if ($reg2.absents) { Dire "réglages que cette version de Win11Debloat ne connaît pas encore : $($reg2.absents -join ', ')" }
Dire "applis enlevées : $((Compare-Object $avant.listeApplis $apres.listeApplis | Where-Object SideIndicator -eq '<=' | ForEach-Object InputObject) -join ', ')"
Dire "services arrêtés : $((Compare-Object $avant.listeServices $apres.listeServices | Where-Object SideIndicator -eq '<=' | ForEach-Object InputObject) -join ', ')"
Dire "services démarrés : $((Compare-Object $avant.listeServices $apres.listeServices | Where-Object SideIndicator -eq '=>' | ForEach-Object InputObject) -join ', ')"
Tableau (@([pscustomobject]@{ moment = 'avant' }, [pscustomobject]@{ moment = 'après, sans redémarrer' }) | ForEach-Object { $e = if ($_.moment -eq 'avant') { $avant } else { $apres }; [pscustomobject]@{ moment = $_.moment; processus = $e.processus; services = $e.services; engageeMo = $e.memoireEngageeMo; libreMo = $e.memoireLibreMo; taches = $e.taches; applis = $e.applis } })
Dire "`n== Sécurité, avant puis après"; $change = 0; foreach ($k in $secu1.Keys) { $pareil = "$($secu1[$k])" -eq "$($secu2[$k])"; if (-not $pareil) { $change++ }; Dire ("    {0} : {1} -> {2}{3}" -f $k, $secu1[$k], $secu2[$k], $(if ($pareil) { '' } else { '   CHANGÉ' })) }
foreach ($a in 'Microsoft.WindowsStore', 'Microsoft.GamingApp', 'Microsoft.XboxGamingOverlay', 'Microsoft.SecHealthUI') { Dire ("    {0} : {1} -> {2}" -f $a, ($avant.listeApplis -contains $a), ($apres.listeApplis -contains $a)) }
Dire "`n== Niveau 2"; $n2 = { param($a) & powershell.exe -NoProfile -ExecutionPolicy Bypass -File "$Recette\niveau2.ps1" @a 2>&1 | ForEach-Object { "$_" } }
$photo = { [ordered]@{ services = @('DiagTrack', 'whesvc', 'MapsBroker', 'PcaSvc', 'TrkWks', 'OneSyncSvc', 'WerSvc', 'Spooler', 'WSearch') | ForEach-Object { "$_=" + (Get-ItemProperty "HKLM:\SYSTEM\CurrentControlSet\Services\$_" -ErrorAction SilentlyContinue).Start }; regles = @('Windows Search|AllowCloudSearch', 'Windows Error Reporting|Disabled', 'OneDrive|DisableFileSyncNGSC', 'AppPrivacy|LetAppsRunInBackground') | ForEach-Object { $c, $n = $_ -split '\|'; "$n=" + (Get-ItemProperty "HKLM:\SOFTWARE\Policies\Microsoft\Windows\$c" -ErrorAction SilentlyContinue).$n }; taches = @(Get-ScheduledTask | Where-Object State -ne 'Disabled').Count; composants = @(Get-WindowsCapability -Online | Where-Object State -eq 'Installed').Count } | ConvertTo-Json -Compress }
$p0 = & $photo; (& $n2 @()) | ForEach-Object { Dire "    $_" }; $p1 = & $photo; Dire "rien n'a changé à blanc : $($p0 -eq $p1)"
(& $n2 @('-Appliquer')) | Where-Object { $_ -match '^  (ok|raté)|raté\(s\)' } | ForEach-Object { Dire "    $_" }; Start-Sleep 20; $n2etat = Etat; $secu3 = Securite; $p2 = & $photo; Dire "après le niveau 2, sans redémarrer : $($n2etat.processus) processus, $($n2etat.services) services, $($n2etat.memoireEngageeMo) Mo engagés"; Dire "    $p2"
$secu2ok = ($secu2 | ConvertTo-Json) -eq ($secu3 | ConvertTo-Json); Dire "sécurité inchangée : $secu2ok"; (& $n2 @('-Annuler')) | Where-Object { $_ -match '^  (ok|raté)|raté\(s\)' } | ForEach-Object { Dire "    $_" }; $p3 = & $photo; Dire "tout est revenu comme avant : $($p3 -eq $p0)"; if ($p3 -ne $p0) { Dire "    avant : $p0"; Dire "    après : $p3" }
Dire "`n== Niveau 2, avec les options"; (& $n2 @('-Appliquer', '-SansImprimante', '-SansRecherche', '-SansOneDrive', '-SansArrierePlan', '-PourControles')) | Where-Object { $_ -match '^  (ok|raté)|raté\(s\)|Déjà' } | ForEach-Object { Dire "    $_" }; Start-Sleep 10; $p4 = & $photo; Dire "    $p4"; $optionsOk = $p4 -match 'Spooler=4' -and $p4 -match 'WSearch=4' -and $p4 -match 'DisableFileSyncNGSC=1' -and $p4 -match 'LetAppsRunInBackground=2' -and $p4 -match 'DiagTrack=2'; Dire "options en place : $optionsOk"
(& $n2 @('-Annuler')) | Where-Object { $_ -match '^  (ok|raté)|raté\(s\)' } | ForEach-Object { Dire "    $_" }; $p5 = & $photo; Dire "tout est revenu comme avant : $($p5 -eq $p0)"; if ($p5 -ne $p0) { Dire "    avant : $p0"; Dire "    après : $p5" }
Dire "services actifs : $($n2etat.listeServices -join ' ')"
Degager; [System.Windows.Forms.SendKeys]::SendWait('^{ESC}'); Start-Sleep 5; Photo 'n2_demarrer_apres'; [System.Windows.Forms.SendKeys]::SendWait('{ESC}')
[ordered]@{ version = $VERSION; avant = $avant; apres = $apres; securiteAvant = $secu1; securiteApres = $secu2; registre = $reg2; essaiABlancSansEffet = $blanc } | ConvertTo-Json -Depth 6 | Set-Content "$Sortie/nettoyage.json" -Encoding utf8
if (-not $blanc -or $change -or -not $secu2ok -or $p0 -ne $p1 -or $p3 -ne $p0 -or $p5 -ne $p0 -or -not $optionsOk) { Dire 'À REGARDER : un essai à blanc a changé quelque chose, la sécurité a bougé, ou le retour en arrière a laissé des traces'; exit 1 }

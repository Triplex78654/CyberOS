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
# Compare le registre à la liste de contrôle. Les valeurs « utilisateur par défaut » du fichier sont écrites pour l'utilisateur actuel.
function Registre {
  $ok = 0; $non = @()
  foreach ($r in (Get-Content "$Recette/controle_registre.json" -Raw | ConvertFrom-Json)) { foreach ($v in $r.valeurs) {
      $c = $v[0] -replace '^(?i)HKEY_LOCAL_MACHINE', 'HKLM:' -replace '^(?i)HKEY_CURRENT_USER', 'HKCU:' -replace '^(?i)hkey_users\\default', 'HKCU:' -replace '^(?i)HKEY_CLASSES_ROOT', 'Registry::HKEY_CLASSES_ROOT'
      if ($v[1] -notmatch '^(?:"(?<n>[^"]*)"|(?<n>@))=(?<d>.*)$') { continue }; $n = if ($Matches.n -eq '@') { '(default)' } else { $Matches.n }; $d = $Matches.d
      $lu = try { Get-ItemPropertyValue -LiteralPath $c -Name $n -ErrorAction Stop } catch { $null }
      $bon = if ($d -eq '-') { $null -eq $lu } elseif ($d -match '^dword:(.+)$') { $null -ne $lu -and [uint32]$lu -eq [convert]::ToUInt32($Matches[1], 16) } else { "$lu" -eq ($d.Trim('"') -replace '\\\\', '\') }
      if ($bon) { $ok++ } else { $non += "$($r.reglage) : $c, $n attendu $d, lu $lu" } } }
  [pscustomobject]@{ bonnes = $ok; manquantes = $non }
}
function Debloat([string[]]$plus) { $a = @('-NoProfile', '-ExecutionPolicy', 'Bypass', '-File', "$dossier/Win11Debloat.ps1", '-Silent', '-Config', "$Recette/CYBEROS_profil_nettoyage.json") + $plus; & powershell.exe @a 2>&1 | Out-String -Width 220 }

[void][Ecran]::Regler(1920, 1080); Start-Sleep 2; Systeme
$dossier = Join-Path ([IO.Path]::GetTempPath()) 'Win11Debloat'; git clone -q --depth 1 --branch $VERSION https://github.com/Raphire/Win11Debloat $dossier
if ((git -C $dossier rev-parse HEAD) -ne $EMPREINTE) { throw 'Win11Debloat : ce n''est pas la version vérifiée' }; Dire "Win11Debloat $VERSION, version vérifiée"
Start-Sleep 20; $avant = Etat; $secu1 = Securite; $reg1 = Registre; Dire "avant : $($reg1.bonnes) valeurs déjà en place, $($reg1.manquantes.Count) à changer"
Degager; [System.Windows.Forms.SendKeys]::SendWait('^{ESC}'); Start-Sleep 5; Photo 'n1_demarrer_avant'; [System.Windows.Forms.SendKeys]::SendWait('{ESC}')

Dire "`n== À blanc (-WhatIf)"; Debloat '-WhatIf' | Set-Content "$Sortie/nettoyage_a_blanc.txt" -Encoding utf8; $regB = Registre; $appB = (Etat).applis
Dire "après l'essai à blanc : $($regB.bonnes) valeurs en place (avant : $($reg1.bonnes)), $appB applis (avant : $($avant.applis))"; $blanc = $regB.bonnes -eq $reg1.bonnes -and $appB -eq $avant.applis; Dire "rien n'a changé : $blanc"

Dire "`n== Pour de vrai"; $h = [Diagnostics.Stopwatch]::StartNew(); Debloat @() | Set-Content "$Sortie/nettoyage_reel.txt" -Encoding utf8; Dire "durée : $([math]::Round($h.Elapsed.TotalSeconds)) s"
Start-Sleep 45; $apres = Etat; $secu2 = Securite; $reg2 = Registre
Dire "registre : $($reg2.bonnes) valeurs en place, $($reg2.manquantes.Count) manquantes"; $reg2.manquantes | ForEach-Object { Dire "    $_" }
Dire "applis enlevées : $((Compare-Object $avant.listeApplis $apres.listeApplis | Where-Object SideIndicator -eq '<=' | ForEach-Object InputObject) -join ', ')"
Dire "services arrêtés : $((Compare-Object $avant.listeServices $apres.listeServices | Where-Object SideIndicator -eq '<=' | ForEach-Object InputObject) -join ', ')"
Dire "services démarrés : $((Compare-Object $avant.listeServices $apres.listeServices | Where-Object SideIndicator -eq '=>' | ForEach-Object InputObject) -join ', ')"
Tableau (@([pscustomobject]@{ moment = 'avant' }, [pscustomobject]@{ moment = 'après, sans redémarrer' }) | ForEach-Object { $e = if ($_.moment -eq 'avant') { $avant } else { $apres }; [pscustomobject]@{ moment = $_.moment; processus = $e.processus; services = $e.services; engageeMo = $e.memoireEngageeMo; libreMo = $e.memoireLibreMo; taches = $e.taches; applis = $e.applis } })
Dire "`n== Sécurité, avant puis après"; $change = 0; foreach ($k in $secu1.Keys) { $pareil = "$($secu1[$k])" -eq "$($secu2[$k])"; if (-not $pareil) { $change++ }; Dire ("    {0} : {1} -> {2}{3}" -f $k, $secu1[$k], $secu2[$k], $(if ($pareil) { '' } else { '   CHANGÉ' })) }
foreach ($a in 'Microsoft.WindowsStore', 'Microsoft.GamingApp', 'Microsoft.XboxGamingOverlay', 'Microsoft.SecHealthUI') { Dire ("    {0} : {1} -> {2}" -f $a, ($avant.listeApplis -contains $a), ($apres.listeApplis -contains $a)) }
Degager; [System.Windows.Forms.SendKeys]::SendWait('^{ESC}'); Start-Sleep 5; Photo 'n2_demarrer_apres'; [System.Windows.Forms.SendKeys]::SendWait('{ESC}')
[ordered]@{ version = $VERSION; avant = $avant; apres = $apres; securiteAvant = $secu1; securiteApres = $secu2; registre = $reg2; essaiABlancSansEffet = $blanc } | ConvertTo-Json -Depth 6 | Set-Content "$Sortie/nettoyage.json" -Encoding utf8
if (-not $blanc -or $change) { Dire 'À REGARDER : un essai à blanc a changé quelque chose, ou la sécurité a bougé'; exit 1 }

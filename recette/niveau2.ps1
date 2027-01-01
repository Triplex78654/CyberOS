<# CYBEROS, nettoyage niveau 2 : services, tâches et réglages que Windows lance pour rien. À passer après le profil Win11Debloat.

   .\niveau2.ps1                          montre ce qui changerait, sans rien toucher
   .\niveau2.ps1 -Appliquer               applique, après avoir noté l'état d'avant
   .\niveau2.ps1 -Annuler                 remet l'état d'avant
   Options : -SansImprimante  -SansRecherche  -SansVeilleProlongee
             -RetirerComposants   vieux composants et langues inutilisées. Gagne seulement de la place sur le disque,
                                  et le retour en arrière dépend de Windows Update : il a déjà échoué dans un essai.

   Sécurité, mises à jour, Store, services Xbox et anti-triche ne sont jamais touchés. À essayer d'abord sur un Windows jetable. #>
[CmdletBinding()] param([switch]$Appliquer, [switch]$Annuler, [switch]$SansImprimante, [switch]$SansRecherche, [switch]$SansVeilleProlongee, [switch]$RetirerComposants, [string]$Sauvegarde = "$env:ProgramData\CYBEROS\niveau2_avant.json")
$ErrorActionPreference = 'Stop'
$liste = Get-Content (Join-Path $PSScriptRoot 'niveau2.json') -Raw -Encoding UTF8 | ConvertFrom-Json
$admin = ([Security.Principal.WindowsPrincipal][Security.Principal.WindowsIdentity]::GetCurrent()).IsInRole([Security.Principal.WindowsBuiltInRole]::Administrator)
if (($Appliquer -or $Annuler) -and -not $admin) { throw 'Ouvre PowerShell en administrateur.' }; if ($Appliquer -and $Annuler) { throw 'Choisis -Appliquer ou -Annuler.' }
$INTERDIT = 'WinDefend|WdNisSvc|Sense|mpssvc|BFE|SecurityHealthService|wscsvc|wuauserv|UsoSvc|WaaSMedicSvc|BITS|CryptSvc|AppXSvc|ClipSVC|InstallService|Xbl|Xbox|GamingServices|EasyAntiCheat|BEService|vgc|EAAntiCheat|faceit'
function Cle($n) { "HKLM:\SYSTEM\CurrentControlSet\Services\$n" }
function Lire($c, $n) { try { Get-ItemPropertyValue -LiteralPath $c -Name $n -ErrorAction Stop } catch { $null } }
function Depart($n) { $s = Lire (Cle $n) 'Start'; if ($null -eq $s) { return $null }; [pscustomobject]@{ nom = $n; start = [int]$s; differe = Lire (Cle $n) 'DelayedAutostart'; actif = [bool](Get-Service -Name $n -ErrorAction SilentlyContinue | Where-Object Status -eq 'Running') } }
function Essai($texte, [scriptblock]$quoi) { try { & $quoi; Write-Host "  ok     $texte" } catch { Write-Host "  raté   $texte : $($_.Exception.Message)" -ForegroundColor Yellow; $script:rates++ } }
$rates = 0

if ($Annuler) {
  if (-not (Test-Path $Sauvegarde)) { throw "Rien à annuler : $Sauvegarde n'existe pas." }
  $v = Get-Content $Sauvegarde -Raw -Encoding UTF8 | ConvertFrom-Json
  foreach ($s in $v.services) { Essai "service $($s.nom) remis" { Set-ItemProperty (Cle $s.nom) 'Start' $s.start -Type DWord; if ($null -ne $s.differe) { Set-ItemProperty (Cle $s.nom) 'DelayedAutostart' $s.differe -Type DWord }
      if (Get-Service $s.nom -ErrorAction SilentlyContinue) { $m = @{ 2 = 'auto'; 3 = 'demand'; 4 = 'disabled' }[[int]$s.start]; if ($s.differe) { $m = 'delayed-auto' }; if ($m) { sc.exe config $s.nom start= $m | Out-Null }; if ($s.actif) { Start-Service $s.nom -ErrorAction SilentlyContinue } } } }
  foreach ($t in $v.taches) { Essai "tâche $($t.nom) remise" { Enable-ScheduledTask -TaskPath $t.chemin -TaskName $t.nom | Out-Null } }
  foreach ($r in $v.registre) { Essai "registre $($r.nom) remis" { if ($null -eq $r.avant) { Remove-ItemProperty -LiteralPath $r.cle -Name $r.nom -ErrorAction SilentlyContinue } else { Set-ItemProperty -LiteralPath $r.cle -Name $r.nom -Value $r.avant -Type DWord } } }
  foreach ($c in $v.composants) { Essai "composant $c réinstallé (téléchargé par Windows Update)" { Add-WindowsCapability -Online -Name $c | Out-Null } }
  if ($v.veille) { Essai 'veille prolongée remise' { powercfg.exe /hibernate on } }
  if (-not $rates) { Move-Item $Sauvegarde "$Sauvegarde.fait" -Force }; Write-Host "$rates raté(s). Redémarre pour finir."; exit [int]($rates -gt 0)
}

# Ce qui existe vraiment sur ce PC et qui n'est pas déjà fait
$services = foreach ($s in $liste.services) { if ($s.option -and -not (Get-Variable $s.option -ValueOnly)) { continue }; if ($s.nom -match $INTERDIT) { throw "service protégé : $($s.nom)" }; $d = Depart $s.nom; if ($d -and $d.start -ne 4) { $d | Add-Member role $s.role -PassThru | Add-Member perte $s.perte -PassThru | Add-Member parUtilisateur ([bool]$s.parUtilisateur) -PassThru } }
# Ceux que le niveau 1 coupe alors que Microsoft le déconseille : on les remet
$remettre = foreach ($s in $liste.remettre) { $d = Depart $s.nom; if ($d -and $d.start -eq 4) { $d | Add-Member role $s.role -PassThru | Add-Member voulu ([int]$s.start) -PassThru } }
$toutes = @(Get-ScheduledTask); $taches = foreach ($t in $liste.taches) { if ($toutes | Where-Object { $_.TaskPath -eq $t.chemin -and $_.TaskName -eq $t.nom -and $_.State -ne 'Disabled' }) { $t } }
$registre = foreach ($r in $liste.registre) { $a = Lire $r.cle $r.nom; if ($a -ne $r.valeur) { $r | Add-Member avant $a -PassThru -Force } }
$composants = @(); if ($RetirerComposants -and $admin) {
  $la = @(Get-WindowsCapability -Online | Where-Object State -eq 'Installed' | ForEach-Object Name); $mes = @(Get-WinUserLanguageList | ForEach-Object LanguageTag) + (Get-WinSystemLocale).Name + (Get-UICulture).Name
  $composants = @(foreach ($n in $la) { if ($liste.composants | Where-Object { $n -like "$($_.prefixe)*" }) { $n } elseif ($n -match '^Language\.(Handwriting|OCR|Speech|TextToSpeech)~~~([^~]+)~' -and $mes -notcontains $Matches[2]) { $n } })
}
$veille = $SansVeilleProlongee -and (Lire 'HKLM:\SYSTEM\CurrentControlSet\Control\Power' 'HibernateEnabled') -eq 1

Write-Host "`nServices à couper : $(@($services).Count)"; $services | ForEach-Object { Write-Host "  $($_.nom) : $($_.role). Tu perds : $($_.perte)." }
if ($remettre) { Write-Host "Services à remettre : $(@($remettre).Count)"; $remettre | ForEach-Object { Write-Host "  $($_.nom) : $($_.role)" } }
Write-Host "Tâches à couper : $(@($taches).Count)"; $taches | ForEach-Object { Write-Host "  $($_.nom) : $($_.role)" }
Write-Host "Réglages : $(@($registre).Count)"; $registre | ForEach-Object { Write-Host "  $($_.role)" }
if ($RetirerComposants) { Write-Host "Composants à retirer : $($composants.Count)$(if (-not $admin) { ' (liste visible en administrateur seulement)' })"; $composants | ForEach-Object { Write-Host "  $_" } }
if ($veille) { Write-Host 'Veille prolongée à couper : libère le fichier hiberfil.sys, démarrage un peu plus long' }
if (-not $Appliquer) { Write-Host "`nRien n'a été modifié. Ajoute -Appliquer pour le faire."; return }

if (Test-Path $Sauvegarde) { throw "Déjà appliqué : annule d'abord avec -Annuler ($Sauvegarde)." }
New-Item -ItemType Directory -Force (Split-Path $Sauvegarde) | Out-Null
[pscustomobject]@{ date = (Get-Date -Format s); services = @(@($services) + @($remettre) | Where-Object { $_ } | Select-Object nom, start, differe, actif); taches = @($taches | Select-Object chemin, nom); registre = @($registre | Select-Object cle, nom, avant); composants = $composants; veille = [bool]$veille } | ConvertTo-Json -Depth 5 | Set-Content $Sauvegarde -Encoding UTF8
Write-Host "`nÉtat d'avant noté dans $Sauvegarde"
foreach ($s in $services) { Essai "service $($s.nom)" { Set-ItemProperty (Cle $s.nom) 'Start' 4 -Type DWord; if (-not $s.parUtilisateur) { sc.exe config $s.nom start= disabled | Out-Null; Stop-Service $s.nom -Force -ErrorAction SilentlyContinue } else { Get-Service "$($s.nom)_*" -ErrorAction SilentlyContinue | ForEach-Object { Set-ItemProperty (Cle $_.Name) 'Start' 4 -Type DWord; Stop-Service $_.Name -Force -ErrorAction SilentlyContinue } } } }
foreach ($s in $remettre) { Essai "service $($s.nom) remis en manuel" { Set-ItemProperty (Cle $s.nom) 'Start' $s.voulu -Type DWord; sc.exe config $s.nom start= demand | Out-Null } }
foreach ($t in $taches) { Essai "tâche $($t.nom)" { Disable-ScheduledTask -TaskPath $t.chemin -TaskName $t.nom | Out-Null } }
foreach ($r in $registre) { Essai "réglage $($r.nom)" { if (-not (Test-Path -LiteralPath $r.cle)) { New-Item -Path $r.cle -Force | Out-Null }; Set-ItemProperty -LiteralPath $r.cle -Name $r.nom -Value $r.valeur -Type DWord } }
foreach ($c in $composants) { Essai "composant $c" { Remove-WindowsCapability -Online -Name $c | Out-Null } }
if ($veille) { Essai 'veille prolongée' { powercfg.exe /hibernate off } }
Write-Host "`n$rates raté(s). Redémarre pour finir."; exit [int]($rates -gt 0)

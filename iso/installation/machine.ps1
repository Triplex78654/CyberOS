# CyberOS, pendant l'installation de Windows, avant la création du moindre compte (passe « specialize », compte Système).
# Enlève les applis, pose les réglages du PC et ceux du modèle de session : ta session naît déjà propre.
. "$PSScriptRoot\commun.ps1"
$niveau = Niveau; $rang = $RANG[$niveau]; $v = Get-ItemProperty 'HKLM:\SOFTWARE\Microsoft\Windows NT\CurrentVersion'
Dire "CyberOS, niveau $niveau, sur $($v.ProductName) $($v.DisplayVersion) $($v.CurrentBuild).$($v.UBR) ($($v.EditionID))"
$orchestre = 'HKLM:\SOFTWARE\Microsoft\WindowsUpdate\Orchestrator'; Dire "installations que Windows prévoit de faire tout seul : $((Get-ChildItem "$orchestre\UScheduler_Oobe", "$orchestre\UScheduler" -ErrorAction SilentlyContinue | ForEach-Object PSChildName) -join ', ')"
if ($rang -eq 0) { Dire 'niveau origine : rien à faire'; return }

# 1. Applis : retirées du modèle, elles ne s'installeront dans aucune session
$enlever = @{}; $RECETTE.applis.retirer | ForEach-Object { $enlever[$_] = 1 }; $garder = @($RECETTE.applis.garder.PSObject.Properties.Name)
$la = @(Get-AppxProvisionedPackage -Online); Dire "applis prévues par Windows : $($la.Count)"; $partis = @(); $rates = @()
foreach ($p in $la) { if ($enlever[$p.DisplayName] -and $garder -notcontains $p.DisplayName) { try { Remove-AppxProvisionedPackage -Online -AllUsers -PackageName $p.PackageName -ErrorAction Stop | Out-Null; $partis += $p.DisplayName } catch { $rates += "$($p.DisplayName) : $($_.Exception.Message)" } } }
Dire "applis enlevées ($($partis.Count)) : $($partis -join ', ')"; if ($rates) { Dire "applis ratées : $($rates -join ' | ')" }
Dire "applis gardées : $((@(Get-AppxProvisionedPackage -Online) | ForEach-Object DisplayName) -join ', ')"
foreach ($n in $RECETTE.installationsSurprises) { Remove-Item -LiteralPath "$orchestre\UScheduler_Oobe\$n" -Recurse -Force -ErrorAction SilentlyContinue }

# 2. Réglages du PC
$r = Poser ($RECETTE.machine | Where-Object niveau -le $rang); Dire "réglages du PC : $($r.ok) sur $($r.total)"; $r.rates | ForEach-Object { Dire "  raté : $_" }

# 3. Modèle de session : chaque nouveau compte en hérite
& reg.exe load HKU\CYBEROS C:\Users\Default\NTUSER.DAT | Out-Null
$r = Poser ($RECETTE.session | Where-Object niveau -le $rang) 'CYBEROS'; Dire "réglages du modèle de session : $($r.ok) sur $($r.total)"; $r.rates | ForEach-Object { Dire "  raté : $_" }
$k = [Microsoft.Win32.Registry]::Users.OpenSubKey('CYBEROS\Software\Microsoft\Windows\CurrentVersion\Run', $true); if ($k) { if ($k.GetValue('OneDriveSetup')) { $k.DeleteValue('OneDriveSetup'); Dire 'OneDrive : plus installé tout seul' }; $k.Close() }
[gc]::Collect(); [gc]::WaitForPendingFinalizers(); foreach ($i in 1..10) { & reg.exe unload HKU\CYBEROS 2>$null | Out-Null; if ($LASTEXITCODE -eq 0) { break }; Start-Sleep 1 }; if ($LASTEXITCODE) { Dire 'le modèle de session ne se referme pas' }

# 4. Services : lus par Windows au prochain démarrage
foreach ($s in $RECETTE.services | Where-Object niveau -le $rang) {
  if ($s.nom -match $RECETTE.interdits) { Dire "service protégé, ignoré : $($s.nom)"; continue }
  $c = "HKLM:\SYSTEM\CurrentControlSet\Services\$($s.nom)"; if (-not (Test-Path $c)) { Dire "service absent : $($s.nom)"; continue }
  try { Set-ItemProperty $c Start ([int]$s.demarrage) -Type DWord -ErrorAction Stop; Dire "service $($s.nom) : $(if ($s.demarrage -eq 4) { 'coupé' } else { 'à la demande' })" } catch { Dire "service $($s.nom) raté : $($_.Exception.Message)" }
}
# 5. Mode jeu : pendant une partie, les programmes de fond se font petits, puis tout revient (source : jeu/jeu.c)
$x = Join-Path $PSScriptRoot 'cyberos_jeu.exe'; $racine = Split-Path $PSScriptRoot
if (Test-Path $x) { $d = Join-Path $racine 'jeu'; New-Item -ItemType Directory -Force $d | Out-Null; Move-Item $x $d -Force; $y = Join-Path $PSScriptRoot 'cyberos_lanceur.exe'; if (Test-Path $y) { Move-Item $y $d -Force; Dire 'recherche de CyberOS : en place, Alt + Espace' }; Set-ItemProperty 'HKLM:\SOFTWARE\Microsoft\Windows\CurrentVersion\Run' 'CyberOS mode jeu' "`"$d\cyberos_jeu.exe`""; Dire 'mode jeu : en place, lancé à chaque ouverture de session' }
# 6. Ce dossier contient des scripts lancés avec tous les droits : seuls les administrateurs peuvent le modifier
& icacls.exe $racine /inheritance:r /grant:r '*S-1-5-18:(OI)(CI)F' '*S-1-5-32-544:(OI)(CI)F' '*S-1-5-32-545:(OI)(CI)RX' /C /Q | Out-Null; Dire "dossier CyberOS protégé : code $LASTEXITCODE"
Dire 'passe machine finie'

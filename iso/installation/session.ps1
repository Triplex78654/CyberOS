# CyberOS, à l'ouverture de la toute première session (lancé une fois par Windows, avec les droits d'administrateur)
. "$PSScriptRoot\commun.ps1"
$niveau = Niveau; $rang = $RANG[$niveau]; if ($rang -eq 0) { Dire 'niveau origine : première session, rien à faire'; return }
Dire "première session : $env:USERNAME"

# 1. Ce qui aurait échappé à la passe machine, et les réglages que Windows ne copie pas depuis le modèle
$r = Poser ($RECETTE.session | Where-Object niveau -le $rang); Dire "réglages de la session : $($r.ok) sur $($r.total)"; $r.rates | ForEach-Object { Dire "  raté : $_" }
$r = Poser ($RECETTE.machine | Where-Object niveau -le $rang); Dire "réglages du PC, relus : $($r.ok) sur $($r.total)"; $r.rates | ForEach-Object { Dire "  raté : $_" }
$enlever = @{}; $RECETTE.applis.retirer | ForEach-Object { $enlever[$_] = 1 }
foreach ($p in @(Get-AppxPackage -AllUsers | Where-Object { $enlever[$_.Name] })) { try { Remove-AppxPackage -AllUsers -Package $p.PackageFullName -ErrorAction Stop; Dire "appli enlevée de la session : $($p.Name)" } catch { Dire "appli ratée : $($p.Name) : $($_.Exception.Message)" } }

# 2. Tâches que Windows lance pour rien
$toutes = @(Get-ScheduledTask); $n = 0
foreach ($t in $RECETTE.taches | Where-Object niveau -le $rang) { $la = $toutes | Where-Object { $_.TaskPath -eq $t.chemin -and $_.TaskName -eq $t.nom }; if ($la) { try { $la | Disable-ScheduledTask -ErrorAction Stop | Out-Null; $n++ } catch { Dire "tâche ratée : $($t.nom) : $($_.Exception.Message)" } } }
Dire "tâches coupées : $n"

# 3. Alimentation : PC fixe seulement (pas de batterie)
if (-not (Get-CimInstance Win32_Battery -ErrorAction SilentlyContinue)) { & powercfg.exe /hibernate off; & powercfg.exe /setactive 8c5e7fda-e8bf-4a96-9a85-a6e23a8c635c; Dire "alimentation : $((& powercfg.exe /getactivescheme) -replace '^.*\((.*)\).*$', '$1'), veille prolongée coupée" }
Dire 'première session finie'

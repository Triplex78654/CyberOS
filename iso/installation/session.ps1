# CyberOS, à l'ouverture de la toute première session (lancé une fois par Windows, avec les droits d'administrateur)
. "$PSScriptRoot\commun.ps1"
# Installé à côté d'un autre Windows : l'installation est finie, on lui rend la première place au démarrage
$q = Join-Path $PSScriptRoot 'defaut.txt'; if (Test-Path $q) { & bcdedit.exe /default (Get-Content $q -Raw).Trim() | Out-Null; Dire "démarrage rendu à l'autre Windows : code $LASTEXITCODE" }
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
# Le mode « Performances élevées » ne sert que pendant les parties : le mode jeu le met au début et remet l'autre à la fin. Dans ce mode, les ports USB ne s'endorment pas (souris, clavier, manette)
if (-not (Get-CimInstance Win32_Battery -ErrorAction SilentlyContinue)) { & powercfg.exe /hibernate off; $haut = '8c5e7fda-e8bf-4a96-9a85-a6e23a8c635c'; & powercfg.exe /setacvalueindex $haut 2a737441-1930-4402-8d77-b2bebba308a3 48e6b7a6-50f5-4782-a5d4-53bb8f07e226 0
  if (-not (Test-Path (Join-Path (Split-Path $PSScriptRoot) 'jeu\cyberos_jeu.exe'))) { & powercfg.exe /setactive $haut }; Dire "alimentation : $((& powercfg.exe /getactivescheme) -replace '^.*\((.*)\).*$', '$1'), veille prolongée coupée" }
# 4. Defender : la protection reste entière, mais ses analyses planifiées attendent que le PC soit libre et laissent le processeur aux jeux
try { Set-MpPreference -ScanOnlyIfIdleEnabled $true -EnableLowCpuPriority $true -ScanAvgCPULoadFactor 20 -ErrorAction Stop; $m = Get-MpPreference; Dire "Defender : analyses seulement si le PC est libre ($($m.ScanOnlyIfIdleEnabled)), priorité basse ($($m.EnableLowCpuPriority)), $($m.ScanAvgCPULoadFactor) % du processeur au plus" } catch { Dire "Defender, réglage des analyses raté : $($_.Exception.Message)" }
# 5. Un dossier « CyberOS » dans le menu Démarrer : mesurer un jeu, régler le mode jeu, relire ses parties
$racine = Split-Path $PSScriptRoot; $menu = Join-Path ([Environment]::GetFolderPath('CommonPrograms')) 'CyberOS'; New-Item -ItemType Directory -Force $menu | Out-Null; $ws = New-Object -ComObject WScript.Shell
foreach ($x in @(@('Recherche, Alt + Espace', "$racine\jeu\cyberos_lanceur.exe", '', "$racine\jeu\cyberos_lanceur.exe"), @('Mesurer un jeu', 'powershell.exe', "-NoProfile -ExecutionPolicy Bypass -File $racine\mesure\menu.ps1", "$racine\mesure\menu.ps1"), @('Réglages du mode jeu', 'notepad.exe', '%LOCALAPPDATA%\CyberOS\jeu.txt', "$racine\jeu\cyberos_jeu.exe"), @('Journal des parties', 'notepad.exe', '%LOCALAPPDATA%\CyberOS\jeu_journal.txt', "$racine\jeu\cyberos_jeu.exe"))) {
  if (Test-Path $x[3]) { $r = $ws.CreateShortcut((Join-Path $menu "$($x[0]).lnk")); $r.TargetPath = $x[1]; $r.Arguments = $x[2]; $r.Save() } }
Dire "menu Démarrer : $(@(Get-ChildItem $menu -Filter *.lnk).Count) raccourcis CyberOS"
Dire 'première session finie'

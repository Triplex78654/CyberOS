# Premier bureau complet : fond animé, DeskGlaze et gadget Musique ensemble, sur un Windows 11 jetable.
param([string]$Moteur = "$PSScriptRoot/../moteur", [string]$Sortie = "$PSScriptRoot/../resultats")
$Moteur = (Resolve-Path $Moteur).Path; New-Item -ItemType Directory -Force $Sortie | Out-Null; $Sortie = (Resolve-Path $Sortie).Path
. "$PSScriptRoot/commun.ps1"
$VERSION = 'v0.3.1'; $arm = $env:PROCESSOR_ARCHITECTURE -eq 'ARM64'; $nom = if ($arm) { 'arm64' } else { 'x64' }
$EMPREINTE = if ($arm) { 'ae6980ec8640a0bd21c9acac73e9fc214a2d9615d05c13a3318bbaaa5ebc0986' } else { 'c178040d9034c870195bb74fbc1e5522a7268783e53e0a97b9f2e5b45958b0c8' }
Dire "Écran en 1920 x 1080 : $([Ecran]::Regler(1920, 1080))"; Start-Sleep 2; if (-not (Get-Process explorer -ErrorAction SilentlyContinue)) { Start-Process explorer; Start-Sleep 8 }; Systeme

$zip = Join-Path ([IO.Path]::GetTempPath()) "deskglaze-$nom.zip"; Invoke-WebRequest "https://github.com/perfree/deskglaze/releases/download/$VERSION/DeskGlaze-$VERSION-$nom.zip" -OutFile $zip
if ((Get-FileHash $zip -Algorithm SHA256).Hash -ne $EMPREINTE) { throw 'DeskGlaze : ce n''est pas le fichier vérifié' }; Dire "DeskGlaze $VERSION ($nom), fichier vérifié"
$ici = Join-Path ([IO.Path]::GetTempPath()) 'deskglaze'; Expand-Archive $zip $ici -Force; $exe = (Get-ChildItem $ici -Recurse -Filter deskglaze.exe | Select-Object -First 1).FullName
$cfg = Join-Path $env:APPDATA 'DeskGlaze'; New-Item -ItemType Directory -Force "$cfg/plugins", "$cfg/lyrics" | Out-Null; Copy-Item "$PSScriptRoot/../gadgets/cyberos-musique" "$cfg/plugins/" -Recurse -Force
# Paroles inventées pour l'essai
Set-Content "$cfg/lyrics/Atelier 204 - Néon lent.lrc" -Encoding utf8 -Value '[00:00.00]♪', '[00:04.00]La pluie descend en rangs serrés', '[00:16.00]sur la ville qui s''endort', '[00:28.00]Un néon reste éveillé', '[00:40.00]il écrit ton nom dehors', '[00:52.00]Baisse encore la lumière', '[01:04.00]garde un feu pour la nuit'
function Regler-Bureau([string[]]$plus) { Set-Content "$cfg/config.ini" -Encoding utf8 -Value (@('lang=6', 'update=0', 'admin=0', 'own_toasts=0', 'tray_host=0', 'plugin=cyberos-musique') + $plus) }
function Fermer { Start-Process $exe '--quit'; Start-Sleep 6; if (Get-Process deskglaze -ErrorAction SilentlyContinue) { Dire 'DeskGlaze ne s''est pas fermé tout seul'; Stop-Process -Name deskglaze -Force; Start-Sleep 2 } }

$bilan = [ordered]@{}; Ouvrir-Bureau; Degager; $bilan.repos = Cout 'dwm' 10
$j = Start-Process powershell.exe -PassThru -WindowStyle Hidden -ArgumentList '-NoProfile', '-ExecutionPolicy', 'Bypass', '-File', "$PSScriptRoot\jouer.ps1", '-Duree', '400'; $presence = Presence
foreach ($n in 1..30) { Start-Sleep 1; if (Test-Path "$env:TEMP\jouer.txt") { break } }; Dire "lecteur d'essai : $(Get-Content "$env:TEMP\jouer.txt" -ErrorAction SilentlyContinue)"

Dire "`n== Le gadget seul"; Regler-Bureau 'dock=0', 'bar=0', 'hide_taskbar=0'
Start-Process $exe; Start-Sleep 18; Degager; $bilan.gadgetVivant = [bool](Get-Process deskglaze -ErrorAction SilentlyContinue); Dire "DeskGlaze en marche : $($bilan.gadgetVivant)"; Photo 'b1_gadget'
$lu = @(powershell.exe -NoProfile -ExecutionPolicy Bypass -File "$PSScriptRoot\lire_ecran.ps1" -Image "$Sortie\b1_gadget.jpg" 2>&1 | ForEach-Object { "$_" }); Dire "texte lu à l'écran : $($lu -join ' | ')"; $bilan.gadgetLisible = ($lu -join ' ') -match 'Musique et paroles' -and ($lu -join ' ') -match 'Atelier 204'; Dire "le gadget montre le morceau : $($bilan.gadgetLisible)"
$bilan.gadget = @(Cout 'deskglaze', 'dwm' 20); Tableau $bilan.gadget; Fermer

Dire "`n== Bureau complet : fond animé, barre, Dock en verre liquide, gadget"; Regler-Bureau 'dock=1', 'bar=1', 'hide_taskbar=1', 'style=1', 'bar_style=1', 'live_wallpaper=1'
$f = Start-Process (Join-Path $Moteur 'cyberos_fond.exe') -ArgumentList '--scene', 'cerisiers' -WorkingDirectory $Moteur -PassThru; Start-Sleep 6; Start-Process $exe; Start-Sleep 20; Degager; Photo 'b2_bureau_complet'
$lu = @(powershell.exe -NoProfile -ExecutionPolicy Bypass -File "$PSScriptRoot\lire_ecran.ps1" -Image "$Sortie\b2_bureau_complet.jpg" 2>&1 | ForEach-Object { "$_" }); Dire "texte lu à l'écran : $($lu -join ' | ')"; Dire "fond visible : $(100 - (Ecart "$Moteur/scenes/cerisiers/fond.jpg" 'b2_bureau_complet' 90)) % des points ressemblent au fond choisi"
$bilan.complet = @(Cout 'cyberos_fond', 'deskglaze', 'dwm' 20); Tableau $bilan.complet; $bilan.completVivant = -not $f.HasExited -and [bool](Get-Process deskglaze -ErrorAction SilentlyContinue)
Start-Process (Join-Path $Moteur 'cyberos_fond.exe') -ArgumentList '--arret' -WorkingDirectory $Moteur; Start-Sleep 3; Start-Process (Join-Path $Moteur 'cyberos_fond.exe') -ArgumentList '--scene', 'bus' -WorkingDirectory $Moteur; Start-Sleep 8; Photo 'b3_autre_fond'
Start-Process (Join-Path $Moteur 'cyberos_fond.exe') -ArgumentList '--arret' -WorkingDirectory $Moteur; Fermer; if (-not $j.HasExited) { Stop-Process -Id $j.Id -Force }; Start-Sleep 3; Photo 'b4_remis_comme_avant'
if (Test-Path "$cfg/log.txt") { Copy-Item "$cfg/log.txt" "$Sortie/deskglaze_journal.txt" }; if (Test-Path "$cfg/config.ini") { Copy-Item "$cfg/config.ini" "$Sortie/deskglaze_config.txt" }
Stop-Job $presence; if (Test-Path "$Sortie/deskglaze_journal.txt") { Dire "`n== Journal de DeskGlaze"; Get-Content "$Sortie/deskglaze_journal.txt" -Encoding utf8 | Select-Object -First 40 | ForEach-Object { Dire "    $_" } }
$bilan | ConvertTo-Json -Depth 5 | Set-Content "$Sortie/bilan.json" -Encoding utf8
if (-not $bilan.gadgetVivant -or -not $bilan.gadgetLisible -or -not $bilan.completVivant) { Dire 'AU MOINS UN ESSAI A ÉCHOUÉ'; exit 1 }; Dire 'Le bureau complet a tourné.'

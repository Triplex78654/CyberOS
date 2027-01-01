# Premier lancement du moteur de fonds animés sur un vrai Windows : fenêtre, bureau, plein écran, explorateur relancé, arrêt.
param([string]$Moteur = "$PSScriptRoot/../moteur", [string]$Sortie = "$PSScriptRoot/../resultats")
$Moteur = (Resolve-Path $Moteur).Path; New-Item -ItemType Directory -Force $Sortie | Out-Null; $Sortie = (Resolve-Path $Sortie).Path
. "$PSScriptRoot/commun.ps1"
$exe = Join-Path $Moteur 'cyberos_fond.exe'; $bilan = [ordered]@{}
function Lancer([string[]]$a) { Start-Process -FilePath $exe -ArgumentList $a -WorkingDirectory $Moteur -PassThru }
function Attendre($p, $s) { if ($p.WaitForExit($s * 1000)) { $p.ExitCode } else { Stop-Process -Id $p.Id -Force; 'bloqué' } }
function Ranger($nom) { foreach ($f in 'mesures.txt', 'journal.txt') { $c = Join-Path $Moteur $f; if (Test-Path $c) { Copy-Item $c "$Sortie/$nom`_$f" -Force; Dire "--- $nom, $f"; Get-Content $c -Encoding utf8 | ForEach-Object { Dire "    $_" } } } }

Dire "Écran en 1920 x 1080 : $([Ecran]::Regler(1920, 1080))"; Start-Sleep 2
if (-not (Get-Process explorer -ErrorAction SilentlyContinue)) { Start-Process explorer; Start-Sleep 8 }
Systeme; $presence = Presence; Ouvrir-Bureau; Set-Content "$([Environment]::GetFolderPath('Desktop'))/Essai.txt" 'essai'; Degager; Photo '1_avant'
$bilan.repos = Cout 'dwm' 10

Dire "`n== Dans une fenêtre"
$p = Lancer '--fenetre', '--scene', 'cerisiers', '--essai', '12'; Start-Sleep 9; Photo '2_fenetre'; $bilan.fenetre = Attendre $p 60; Dire "code de sortie : $($bilan.fenetre)"; Ranger 'fenetre'

Dire "`n== Derrière les icônes, essai chronométré"
$p = Lancer '--scene', 'bus', '--essai', '20'; Start-Sleep 12; Degager; Photo '3_bureau'; $bilan.bureau = Attendre $p 90; Dire "code de sortie : $($bilan.bureau)"; Ranger 'bureau'

Dire "`n== Utilisation normale"
$p = Lancer '--scene', 'cerisiers'; Start-Sleep 10; $bilan.vivant = -not $p.HasExited; Dire "toujours en marche : $($bilan.vivant)"; Dire ([Ecran]::Couches()); Photo '4_normal'; Start-Sleep 2; Photo '4_normal_plus_tard'
$bilan.visible = Ecart '1_avant' '4_normal'; $bilan.fidele = 100 - (Ecart "$Moteur/scenes/cerisiers/fond.jpg" '4_normal' 90); $bilan.bouge = Ecart '4_normal' '4_normal_plus_tard' 12
Dire "image : $($bilan.visible) % de l'écran a changé, $($bilan.fidele) % des points ressemblent au fond choisi, $($bilan.bouge) % ont bougé en 2 secondes"
$bilan.normal = @(Cout 'cyberos_fond', 'dwm' 20); Tableau $bilan.normal; Dire 'Sans carte graphique, le processeur dessine tout : ce chiffre ne vaut pas pour un vrai PC.'

Dire "`n== Vidéo en boucle"
# Notre vidéo d'essai dure 3 secondes : quatre couleurs connues et un carré blanc qui traverse. On vérifie les couleurs, le mouvement, et que ça bouge encore après la fin.
if (-not (Get-Item "$env:WINDIR/System32/mfreadwrite.dll" -ErrorAction SilentlyContinue)) { Dire 'lecteur multimédia absent : installation'; try { Install-WindowsFeature Server-Media-Foundation | Out-Null } catch { Dire "    $_" } }
Attendre (Lancer '--arret') 15 | Out-Null; [void]$p.WaitForExit(10000); New-Item -ItemType Directory -Force "$Moteur/videos" | Out-Null; Copy-Item "$PSScriptRoot/video/essai.mp4" "$Moteur/videos/Essai-video.1280x720.mp4"
$p = Lancer '--scene', 'essai-video'; Start-Sleep 12; Degager; Photo '4_video'; Start-Sleep 1; Photo '4_video_plus_tard'
function Couleur($nom, $fx, $fy) { $i = [System.Drawing.Image]::FromFile("$Sortie/$nom.jpg"); $m = New-Object System.Drawing.Bitmap $i; $c = $m.GetPixel([int]($fx * $m.Width), [int]($fy * $m.Height)); $i.Dispose(); $m.Dispose(); , @($c.R, $c.G, $c.B) }
$bonnes = 0; foreach ($x in @(0.42, 0.25, 200, 40, 60), @(0.58, 0.25, 40, 170, 80), @(0.42, 0.72, 40, 70, 200), @(0.58, 0.72, 210, 170, 40)) { $c = Couleur '4_video' $x[0] $x[1]; $d = [math]::Abs($c[0] - $x[2]) + [math]::Abs($c[1] - $x[3]) + [math]::Abs($c[2] - $x[4]); Dire "    attendu $($x[2]),$($x[3]),$($x[4]) ; vu $($c -join ',')"; if ($d -lt 36) { $bonnes++ } }
$bilan.videoCouleurs = $bonnes; $bilan.videoBouge = Ecart '4_video' '4_video_plus_tard' 40; Dire "vidéo : $bonnes couleurs justes sur 4, $($bilan.videoBouge) % de l'écran a bougé en 1 seconde, après 4 boucles"
$bilan.video = @(Cout 'cyberos_fond' 15); Tableau $bilan.video; $bilan.videoBonne = $bonnes -eq 4 -and $bilan.videoBouge -gt 0.3 -and -not $p.HasExited; Dire "vidéo correcte : $($bilan.videoBonne)"
if (-not $bilan.videoBonne) { Dire "texte lu : $(Lire '4_video')"; Ranger 'video' }
Attendre (Lancer '--arret') 15 | Out-Null; [void]$p.WaitForExit(10000); Remove-Item "$Moteur/videos" -Recurse -Force; $p = Lancer '--scene', 'cerisiers'; Start-Sleep 8

Dire "`n== Plein écran : le fond doit se mettre en pause"
$f = Start-Process pwsh -PassThru -WindowStyle Hidden -ArgumentList '-NoProfile', '-Command', 'Add-Type -AssemblyName System.Windows.Forms; $w=New-Object Windows.Forms.Form; $w.FormBorderStyle=0; $w.WindowState=2; $w.TopMost=$true; $w.BackColor=[Drawing.Color]::Black; $t=New-Object Windows.Forms.Timer; $t.Interval=25000; $t.add_Tick({$w.Close()}); $t.Start(); $w.add_Shown({$w.Activate()}); [Windows.Forms.Application]::Run($w)'
Start-Sleep 9; Photo '5_plein_ecran'; $bilan.pleinEcran = @(Cout 'cyberos_fond' 8); Tableau $bilan.pleinEcran; if (-not $f.WaitForExit(30000)) { Stop-Process -Id $f.Id -Force }
Start-Sleep 5; $bilan.reprise = @(Cout 'cyberos_fond' 6); Dire 'après le plein écran :'; Tableau $bilan.reprise

Dire "`n== Explorateur relancé"
Stop-Process -Name explorer -Force; Start-Sleep 12; if (-not (Get-Process explorer -ErrorAction SilentlyContinue)) { Start-Process explorer; Start-Sleep 8 }
$bilan.apresExplorateur = -not $p.HasExited; Dire "toujours en marche : $($bilan.apresExplorateur)"; Degager; Dire ([Ecran]::Couches()); Photo '6_explorateur'

Dire "`n== Personne devant le PC pendant 2 minutes"
Stop-Job $presence; Start-Sleep 132; $bilan.absence = @(Cout 'cyberos_fond' 8); Tableau $bilan.absence; $presence = Presence; Start-Sleep 4; $bilan.retour = @(Cout 'cyberos_fond' 6); Dire 'après le retour de la souris :'; Tableau $bilan.retour

Dire "`n== Arrêt"
[void](Attendre (Lancer '--arret') 15); $bilan.arret = $p.WaitForExit(10000); Dire "fermé proprement : $($bilan.arret)"; Start-Sleep 2; Degager; Photo '7_apres_arret'; $bilan.remis = Ecart '1_avant' '7_apres_arret'; Dire "le bureau d'avant est revenu : $($bilan.remis) % de différence"; Ranger 'normal'
if ($bilan.remis -ge 8) { Dire 'ce qui diffère (# = différent) :'; Carte '1_avant' '7_apres_arret'; Dire "fenêtres visibles : $([Ecran]::Fenetres())"; foreach ($n in '1_avant', '6_explorateur', '7_apres_arret') { Dire "texte lu sur $n : $(Lire $n)" } }
$bilan | ConvertTo-Json -Depth 5 | Set-Content "$Sortie/bilan.json" -Encoding utf8
$pauses = $bilan.pleinEcran[0].processeur -lt 3 -and $bilan.absence[0].processeur -lt 3 -and $bilan.normal[0].processeur -gt 3 -and $bilan.reprise[0].processeur -gt 3 -and $bilan.retour[0].processeur -gt 3; Dire "pauses et reprises correctes : $pauses"; Stop-Job $presence
$image = $bilan.visible -gt 50 -and $bilan.fidele -gt 70 -and $bilan.bouge -gt 0.3 -and $bilan.remis -lt 8; Dire "image correcte : $image"
if (-not $pauses -or -not $image -or -not $bilan.videoBonne -or $bilan.fenetre -ne 0 -or $bilan.bureau -ne 0 -or -not $bilan.vivant -or -not $bilan.apresExplorateur -or -not $bilan.arret) { Dire 'AU MOINS UN ESSAI A ÉCHOUÉ'; exit 1 }
Dire 'Tous les essais du moteur sont passés.'

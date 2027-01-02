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
Systeme; $presence = Presence; $silence = Start-ThreadJob $CHASSER; Ouvrir-Bureau; Set-Content "$([Environment]::GetFolderPath('Desktop'))/Essai.txt" 'essai'; Degager 4; Photo '1_avant'
$bilan.repos = Cout 'dwm' 10

Dire "`n== Dans une fenêtre"
$p = Lancer '--fenetre', '--scene', 'cerisiers', '--essai', '12'; Start-Sleep 9; Photo '2_fenetre'; $bilan.fenetre = Attendre $p 60; Dire "code de sortie : $($bilan.fenetre)"; Ranger 'fenetre'

Dire "`n== Derrière les icônes, essai chronométré"
$p = Lancer '--scene', 'bus', '--essai', '20'; Start-Sleep 12; Degager; Photo '3_bureau'; $bilan.bureau = Attendre $p 90; Dire "code de sortie : $($bilan.bureau)"; Ranger 'bureau'

Dire "`n== Utilisation normale"
$p = Lancer '--scene', 'cerisiers'; Start-Sleep 10; $bilan.vivant = -not $p.HasExited; Dire "toujours en marche : $($bilan.vivant)"; Dire ([Ecran]::Couches()); Degager; Photo '4_normal'; Start-Sleep 2; Photo '4_normal_plus_tard'
$bilan.visible = Ecart '1_avant' '4_normal'; $bilan.fidele = 100 - (Ecart "$Moteur/scenes/cerisiers/fond.jpg" '4_normal' 90); $bilan.bouge = Ecart '4_normal' '4_normal_plus_tard' 12
Dire "image : $($bilan.visible) % de l'écran a changé, $($bilan.fidele) % des points ressemblent au fond choisi, $($bilan.bouge) % ont bougé en 2 secondes"
if ($bilan.fidele -le 70) { Dire 'ce qui ne ressemble pas au fond (#) :'; Carte "$Moteur/scenes/cerisiers/fond.jpg" '4_normal' 90; Dire "texte lu : $(Lire '4_normal')"; Dire "fenêtres visibles : $([Ecran]::Fenetres())" }
$bilan.normal = @(Cout 'cyberos_fond', 'dwm' 20); Tableau $bilan.normal; Dire 'Sans carte graphique, le processeur dessine tout : ce chiffre ne vaut pas pour un vrai PC.'

Dire "`n== Mes fonds : image animée"
# Trois fichiers à nous : une image animée sortie de l'outil « Animer une image », une photo couchée de quatre couleurs, une vidéo de 3 secondes avec les mêmes couleurs et un carré blanc qui traverse.
function Fermer { Attendre (Lancer '--arret') 15 | Out-Null; [void]$p.WaitForExit(10000) }
function Couleur($nom, $fx, $fy) { $i = [System.Drawing.Image]::FromFile("$Sortie/$nom.jpg"); $m = New-Object System.Drawing.Bitmap $i; $c = $m.GetPixel([int]($fx * $m.Width), [int]($fy * $m.Height)); $i.Dispose(); $m.Dispose(); , @($c.R, $c.G, $c.B) }
function Couleurs($nom, $miroir) { $n = 0; foreach ($x in @(0.42, 0.25, 200, 40, 60), @(0.58, 0.25, 40, 170, 80), @(0.42, 0.72, 40, 70, 200), @(0.58, 0.72, 210, 170, 40)) { $c = Couleur $nom $(if ($miroir) { 1 - $x[0] } else { $x[0] }) $x[1]; $d = [math]::Abs($c[0] - $x[2]) + [math]::Abs($c[1] - $x[3]) + [math]::Abs($c[2] - $x[4]); Dire "    attendu $($x[2]),$($x[3]),$($x[4]) ; vu $($c -join ',')"; if ($d -lt 36) { $n++ } }; $n }
# Une fenêtre de Windows peut passer devant juste au moment de la capture : trois essais avant de conclure
function Voir($nom, $miroir) { foreach ($i in 1..3) { Degager | Out-Null; Photo $nom | Out-Null; $v = Couleurs $nom $miroir; if ($v -eq 4) { break }; Dire "    essai $i : $v sur 4, fenêtres : $([Ecran]::Fenetres())"; Start-Sleep 4 }; $v }
Fermer; New-Item -ItemType Directory -Force "$Moteur/mes-fonds" | Out-Null; Copy-Item "$PSScriptRoot/fonds/*.jpg" "$Moteur/mes-fonds"
$p = Lancer '--scene', 'essai-anime'; Start-Sleep 10; Degager; Photo '4_anime'; Start-Sleep 2; Photo '4_anime_plus_tard'
$bilan.animeFidele = 100 - (Ecart "$PSScriptRoot/fonds/Essai-anime.jpg" '4_anime' 90); $bilan.animeBouge = Ecart '4_anime' '4_anime_plus_tard' 12; $bilan.animeBonne = $bilan.animeFidele -gt 70 -and $bilan.animeBouge -gt 0.3 -and -not $p.HasExited
Dire "image animée : $($bilan.animeFidele) % des points ressemblent à l'image, $($bilan.animeBouge) % ont bougé en 2 secondes, correcte : $($bilan.animeBonne)"; if (-not $bilan.animeBonne) { Carte "$PSScriptRoot/fonds/Essai-anime.jpg" '4_anime' 90 }; Fermer

Dire "`n== Mes fonds : photo de téléphone couchée, image fixe"
$p = Lancer '--scene', 'essai-photo'; Start-Sleep 8; $bilan.photoCouleurs = Voir '4_photo'; $bilan.photo = @(Cout 'cyberos_fond' 10); Tableau $bilan.photo
$bilan.photoBonne = $bilan.photoCouleurs -eq 4 -and $bilan.photo[0].processeur -lt 1; Dire "photo redressée : $($bilan.photoCouleurs) couleurs à leur place sur 4, $($bilan.photo[0].processeur) % d'un cœur, correcte : $($bilan.photoBonne)"; Fermer

Dire "`n== Mes fonds : ajouter une vidéo par le menu"
if (-not (Get-Item "$env:WINDIR/System32/mfreadwrite.dll" -ErrorAction SilentlyContinue)) { Dire 'lecteur multimédia absent : installation'; try { Install-WindowsFeature Server-Media-Foundation | Out-Null } catch { Dire "    $_" } }
$video = "$env:TEMP\Ma vidéo d'essai.mp4"; Copy-Item "$PSScriptRoot/video/essai.mp4" $video -Force
$p = Lancer '--scene', 'cerisiers'; Start-Sleep 8; [void][Ecran]::Menu(); Start-Sleep 2; foreach ($k in 0x28, 0x27, 0x26) { [Ecran]::Touche($k); Start-Sleep -Milliseconds 700 }; Photo '4_menu'; Dire "texte du menu : $(Lire '4_menu')"
[Ecran]::Touche(0x0D); Start-Sleep 5; Photo '4_choisir'; Dire "fichier à ajouter : $([Ecran]::Choisir('Ajouter un fond', $video))"; Start-Sleep 9
$bilan.menuCopie = Test-Path "$Moteur/mes-fonds/Ma vidéo d'essai.mp4"; $reglage = @(Get-Content "$Moteur/reglages.txt" -Encoding utf8 -ErrorAction SilentlyContinue | Where-Object { $_ -match '^ecran1' }); Dire "copiée dans mes-fonds : $($bilan.menuCopie) ; réglage gardé : $reglage"
if (-not $bilan.menuCopie) { Dire "le menu n'a pas répondu : la vidéo est posée à la main"; Fermer; Copy-Item $video "$Moteur/mes-fonds"; $p = Lancer '--scene', 'ma-vid-o-d-essai'; Start-Sleep 9 }
$bilan.videoCouleurs = Voir '4_video'; Photo '4_video_plus_tard'
$bilan.videoBouge = Ecart '4_video' '4_video_plus_tard' 40; Dire "vidéo : $($bilan.videoCouleurs) couleurs justes sur 4, $($bilan.videoBouge) % de l'écran a bougé entre deux captures, après 3 boucles ou plus"
$bilan.video = @(Cout 'cyberos_fond' 15); Tableau $bilan.video; $bilan.videoBonne = $bilan.videoCouleurs -eq 4 -and $bilan.videoBouge -gt 0.3 -and -not $p.HasExited; Dire "vidéo correcte : $($bilan.videoBonne)"
if (-not $bilan.videoBonne) { Dire "texte lu : $(Lire '4_video')"; Ranger 'video' }

Dire "`n== Mes fonds : copie 1080p pour un écran de cette taille, puis copie abîmée"
# La copie est l'image en miroir : si l'écran la montre, c'est bien la copie qui est lue, et pas l'originale.
Fermer; New-Item -ItemType Directory -Force "$Moteur/mes-fonds/1080p" | Out-Null; $copie = "$Moteur/mes-fonds/1080p/Ma vidéo d'essai.mp4"; Copy-Item "$PSScriptRoot/video/copie.mp4" $copie
$p = Lancer '--scene', 'ma-vid-o-d-essai'; Start-Sleep 9; $bilan.copieCouleurs = Voir '4_copie' $true; Fermer
Set-Content $copie 'pas une vidéo'; $p = Lancer '--scene', 'ma-vid-o-d-essai'; Start-Sleep 9; $bilan.copieAbimee = Voir '4_copie_abimee'
$bilan.copieBonne = $bilan.copieCouleurs -eq 4 -and $bilan.copieAbimee -eq 4; Dire "copie lue : $($bilan.copieCouleurs) couleurs justes sur 4 ; copie abîmée, l'originale revient : $($bilan.copieAbimee) sur 4 ; correct : $($bilan.copieBonne)"; if (-not $bilan.copieBonne) { Ranger 'copie' }
Fermer; Remove-Item "$Moteur/mes-fonds" -Recurse -Force; Remove-Item "$Moteur/reglages.txt" -ErrorAction SilentlyContinue; $p = Lancer '--scene', 'cerisiers'; Start-Sleep 8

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
[void](Attendre (Lancer '--arret') 15); $bilan.arret = $p.WaitForExit(10000); Dire "fermé proprement : $($bilan.arret)"; Start-Sleep 2; foreach ($i in 1..4) { Degager 2; Photo '7_apres_arret'; $bilan.remis = Ecart '1_avant' '7_apres_arret'; if ($bilan.remis -lt 8) { break }; Dire "    $($bilan.remis) % de différence, fenêtres : $([Ecran]::Fenetres())"; Start-Sleep 5 }; Dire "le bureau d'avant est revenu : $($bilan.remis) % de différence"; Ranger 'normal'
if ($bilan.remis -ge 8) { Dire 'ce qui diffère (# = différent) :'; Carte '1_avant' '7_apres_arret'; Dire "fenêtres visibles : $([Ecran]::Fenetres())"; foreach ($n in '1_avant', '6_explorateur', '7_apres_arret') { Dire "texte lu sur $n : $(Lire $n)" } }
$bilan | ConvertTo-Json -Depth 5 | Set-Content "$Sortie/bilan.json" -Encoding utf8
$pauses = $bilan.pleinEcran[0].processeur -lt 3 -and $bilan.absence[0].processeur -lt 3 -and $bilan.normal[0].processeur -gt 3 -and $bilan.reprise[0].processeur -gt 3 -and $bilan.retour[0].processeur -gt 3; Dire "pauses et reprises correctes : $pauses"; Stop-Job $presence
$image = $bilan.visible -gt 50 -and $bilan.fidele -gt 70 -and $bilan.bouge -gt 0.3 -and $bilan.remis -lt 8; Dire "image correcte : $image"
if (-not $pauses -or -not $image -or -not $bilan.animeBonne -or -not $bilan.photoBonne -or -not $bilan.menuCopie -or -not $bilan.videoBonne -or -not $bilan.copieBonne -or $bilan.fenetre -ne 0 -or $bilan.bureau -ne 0 -or -not $bilan.vivant -or -not $bilan.apresExplorateur -or -not $bilan.arret) { Dire 'AU MOINS UN ESSAI A ÉCHOUÉ'; exit 1 }
Dire 'Tous les essais du moteur sont passés.'

# La barre et les gadgets sur un vrai Windows : présents, lisibles, cliquables, discrets en plein écran, et tout est rendu à la fin, même si le programme est tué.
param([string]$Moteur = "$PSScriptRoot/../moteur", [string]$Sortie = "$PSScriptRoot/../resultats")
$Moteur = (Resolve-Path $Moteur).Path; New-Item -ItemType Directory -Force $Sortie | Out-Null; $Sortie = (Resolve-Path $Sortie).Path
. "$PSScriptRoot/commun.ps1"
Add-Type @'
using System; using System.Text; using System.Collections.Generic; using System.Runtime.InteropServices;
public static class Bureau {
  delegate bool Rappel(IntPtr f, IntPtr p); public struct RECT { public int g, h, d, b; }
  [DllImport("user32.dll")] static extern bool EnumWindows(Rappel r, IntPtr l); [DllImport("user32.dll")] static extern bool EnumChildWindows(IntPtr p, Rappel r, IntPtr l);
  [DllImport("user32.dll", CharSet=CharSet.Unicode)] static extern int GetClassName(IntPtr f, StringBuilder s, int n); [DllImport("user32.dll", CharSet=CharSet.Unicode)] static extern int GetWindowText(IntPtr f, StringBuilder s, int n);
  [DllImport("user32.dll")] static extern bool IsWindowVisible(IntPtr f); [DllImport("user32.dll")] static extern bool IsIconic(IntPtr f); [DllImport("user32.dll")] static extern bool GetWindowRect(IntPtr f, out RECT r);
  [DllImport("user32.dll")] static extern bool SystemParametersInfo(int a, int b, out RECT r, int c); [DllImport("user32.dll")] static extern bool SetCursorPos(int x, int y); [DllImport("user32.dll")] static extern void mouse_event(uint f, int x, int y, uint d, UIntPtr e);
  [DllImport("user32.dll")] static extern IntPtr GetForegroundWindow(); [DllImport("user32.dll")] static extern IntPtr WindowFromPoint(POINT p); struct POINT { public int x, y; } [DllImport("dwmapi.dll")] static extern int DwmGetWindowAttribute(IntPtr f, int a, out int v, int n);
  static string Nom(IntPtr f) { var c = new StringBuilder(256); GetClassName(f, c, 256); return c.ToString(); }
  // Toutes les fenêtres d'une classe, même dans une autre : « visible gauche haut largeur hauteur titre »
  public static string[] Trouver(string classe) { var l = new List<string>(); Rappel voir = (f, p) => { if (Nom(f) == classe) { RECT r; GetWindowRect(f, out r); var t = new StringBuilder(256); GetWindowText(f, t, 256); int c = 0; DwmGetWindowAttribute(f, 14, out c, 4);
      l.Add((IsWindowVisible(f) && !IsIconic(f) && c == 0 ? 1 : 0) + " " + r.g + " " + r.h + " " + (r.d - r.g) + " " + (r.b - r.h) + " " + t); } return true; }; EnumWindows((f, p) => { voir(f, p); EnumChildWindows(f, voir, IntPtr.Zero); return true; }, IntPtr.Zero); return l.ToArray(); }
  public static int Visibles(string classe) { int n = 0; foreach (var s in Trouver(classe)) if (s[0] == '1') n++; return n; }
  public static string Place() { RECT r; SystemParametersInfo(0x30, 0, out r, 0); return r.g + " " + r.h + " " + (r.d - r.g) + " " + (r.b - r.h); }
  public static string Devant() { var f = GetForegroundWindow(); var t = new StringBuilder(256); GetWindowText(f, t, 256); return Nom(f) + " « " + t + " »"; }
  public static string Sous(int x, int y) { POINT p; p.x = x; p.y = y; return Nom(WindowFromPoint(p)); }
  public static void Aller(int x, int y) { SetCursorPos(x, y); mouse_event(1, 1, 0, 0, UIntPtr.Zero); mouse_event(1, -1, 0, 0, UIntPtr.Zero); }
  public static void Cliquer(int x, int y) { Aller(x, y); System.Threading.Thread.Sleep(450); mouse_event(2, 0, 0, 0, UIntPtr.Zero); System.Threading.Thread.Sleep(90); mouse_event(4, 0, 0, 0, UIntPtr.Zero); }
  public static void Glisser(int x, int y, int a, int b) { Aller(x, y); System.Threading.Thread.Sleep(300); mouse_event(2, 0, 0, 0, UIntPtr.Zero); for (int i = 1; i <= 12; i++) { System.Threading.Thread.Sleep(40); SetCursorPos(x + (a - x) * i / 12, y + (b - y) * i / 12); } System.Threading.Thread.Sleep(200); mouse_event(4, 0, 0, 0, UIntPtr.Zero); }
}
'@
$exe = Join-Path $Moteur 'cyberos_fond.exe'; $bilan = [ordered]@{}; $ratés = [System.Collections.Generic.List[string]]::new()
function Lancer([string[]]$a) { if ($a) { Start-Process -FilePath $exe -ArgumentList $a -WorkingDirectory $Moteur -PassThru } else { Start-Process -FilePath $exe -WorkingDirectory $Moteur -PassThru } }
function Attendre($p, $s) { if ($p.WaitForExit($s * 1000)) { $p.ExitCode } else { Stop-Process -Id $p.Id -Force; 'bloqué' } }
function Verifier($nom, [bool]$ok, $detail = '') { $bilan[$nom] = $ok; if (-not $ok) { $ratés.Add($nom) }; Dire "$(if ($ok) { '  ok  ' } else { ' RATÉ ' }) $nom $detail" }
function Jusqua([scriptblock]$t, [int]$s = 10) { foreach ($i in 1..($s * 2)) { if (& $t) { return $true }; Start-Sleep -Milliseconds 500 }; $false }
function Journal { $c = "$Moteur/journal.txt"; if (Test-Path $c) { Get-Content $c -Encoding utf8 | Select-Object -Last 25 | ForEach-Object { Dire "    $_" } } }
# La plaque de la barre : elle change de largeur quand une appli s'ouvre
function Placer { $r = (@([Bureau]::Trouver('CYBEROS Barre') | ForEach-Object { , ($_ -split ' ', 6) } | Sort-Object { [int]$_[3] })[0]); $script:bx = [int]$r[1]; $script:by = [int]$r[2]; $script:bl = [int]$r[3]; $script:bh = [int]$r[4]; $script:u = $script:bh / 64.0; $script:my = [int]($script:by + $script:bh / 2) }
function Point($nom, $x, $y) { $i = [System.Drawing.Image]::FromFile("$Sortie/$nom.jpg"); $m = New-Object System.Drawing.Bitmap $i; $r = $g = $b = 0; foreach ($u in -4..4) { foreach ($v in -4..4) { $c = $m.GetPixel($x + $u, $y + $v); $r += $c.R; $g += $c.G; $b += $c.B } }; $i.Dispose(); $m.Dispose(); [math]::Round(($r + $g + $b) / 243) }

Dire "Écran en 1920 x 1080 : $([Ecran]::Regler(1920, 1080))"; Start-Sleep 2
if (-not (Get-Process explorer -ErrorAction SilentlyContinue)) { Start-Process explorer; Start-Sleep 8 }
# La machine d'essai ouvre sans cesse une fenêtre « wsl.exe » au premier plan : on la ferme dès qu'elle arrive
$calme = Start-ThreadJob { while ($true) { Stop-Process -Name wsl -Force -ErrorAction SilentlyContinue; Start-Sleep -Milliseconds 700 } }
Systeme; $presence = Presence; Ouvrir-Bureau; 1..3 | ForEach-Object { Set-Content "$([Environment]::GetFolderPath('Desktop'))/Essai $_.txt" 'essai' }; Degager 4
$place0 = [Bureau]::Place(); $tache0 = [Bureau]::Visibles('Shell_TrayWnd'); $icones0 = [Bureau]::Visibles('SysListView32'); Photo '1_avant'; Dire "avant : place libre $place0, barre de Windows $tache0, icônes $icones0, devant $([Bureau]::Devant())"

Dire "`n== Mise en place"
$j = Start-Process powershell.exe -PassThru -WindowStyle Hidden -ArgumentList '-NoProfile', '-ExecutionPolicy', 'Bypass', '-File', "$PSScriptRoot\jouer.ps1", '-Duree', '900'; foreach ($n in 1..30) { Start-Sleep 1; if (Test-Path "$env:TEMP\jouer.txt") { break } }; Dire "morceau d'essai : $(Get-Content "$env:TEMP\jouer.txt" -ErrorAction SilentlyContinue)"
Set-Content "$Moteur/reglages.txt" "ecran1 = cerisiers`r`nbarre = 1`r`ngadgets = 1`r`nsans_icones = 1`r`nparoles = 0" -Encoding utf8
$p = Lancer; Start-Sleep 14; Degager 2; Start-Sleep 2; Placer; Photo '2_interface'; Journal; Dire "plaque de la barre : $bx,$by $bl x $bh, échelle $([math]::Round($u, 3))"
Verifier 'toujours en marche' (-not $p.HasExited)
Verifier 'barre présente' ([Bureau]::Visibles('CYBEROS Barre') -eq 2) "($(([Bureau]::Trouver('CYBEROS Barre')) -join ' / '))"
Verifier 'barre de Windows cachée' ([Bureau]::Visibles('Shell_TrayWnd') -eq 0)
Verifier 'icônes du bureau cachées' ([Bureau]::Visibles('SysListView32') -eq 0)
$g = [Bureau]::Trouver('CYBEROS Gadget'); Verifier 'gadgets posés' (@($g | Where-Object { $_[0] -eq '1' }).Count -ge 8) "($($g.Count) cartes)"
$place1 = [Bureau]::Place(); $h1 = [int]($place1 -split ' ')[3]; Verifier 'place réservée au-dessus de la barre' ($h1 -lt 1020 -and $h1 -gt 940) "($place1)"
Dire "applis de la barre :"; Get-Content "$Moteur/barre.txt" -Encoding utf8 | ForEach-Object { Dire "    $_" }
$texte = Lire '2_interface'; Dire "texte lu : $texte"; Verifier 'textes lisibles' (@('Semaine', 'Processeur', 'Projet', 'Lecture' | Where-Object { $texte -match $_ }).Count -ge 3); Verifier 'musique de Windows lue' ($texte -match 'Atelier')
function Tuile([int]$n) { Placer; [int]($bx + (9 + 104 + 13 + 52 * $n + 26) * $u) }
$dedans = Point '2_interface' ([int]((48 + 300) * $u)) ([int]((48 + 20) * $u)); $avant = Point '1_avant' ([int]((48 + 300) * $u)) ([int]((48 + 20) * $u)); $dehors = Point '2_interface' ([int]((48 + 334 + 30) * $u)) ([int]((48 + 20) * $u)); $barre = Point '2_interface' ($bx + [int](118 * $u)) $my; $sous = Point '2_interface' ($bx - 90) $my
Verifier 'verre visible' ($dedans -lt $dehors - 20 -and $barre -lt $sous - 10) "(carte $dedans, à côté $dehors ; barre $barre, à côté $sous ; avant $avant)"

Dire "`n== Clics"
[Bureau]::Aller((Tuile 1), $my); Start-Sleep 2; Photo '3_survol'; $t = Lire '3_survol'; $ex = Tuile 1; $ec = [math]::Abs((Point '3_survol' ($ex - 30) ([int]($by - 23 * $u))) - (Point '2_interface' ($ex - 30) ([int]($by - 23 * $u)))); Verifier 'étiquette au survol' ($t -match 'Explorateur' -or $ec -gt 25) "(écart de lumière $ec ; sous la souris : $([Bureau]::Sous((Tuile 1), $my)))"
Verifier 'la souris traverse la marge' ([Bureau]::Sous((Tuile 1), $by - 12) -notmatch 'CYBEROS Barre') "($([Bureau]::Sous((Tuile 1), $by - 12)))"
[Bureau]::Cliquer((Tuile 1), $my); Verifier 'ouvre l''explorateur' (Jusqua { [Bureau]::Visibles('CabinetWClass') -ge 1 } 15) "(devant : $([Bureau]::Devant()))"
Start-Sleep 3; Photo '4_explorateur'; [Bureau]::Cliquer((Tuile 1), $my); Verifier 'range la fenêtre' (Jusqua { [Bureau]::Visibles('CabinetWClass') -eq 0 } 8) "(devant : $([Bureau]::Devant()))"
[Bureau]::Cliquer((Tuile 1), $my); Verifier 'remontre la fenêtre' (Jusqua { [Bureau]::Visibles('CabinetWClass') -ge 1 } 8)
[Bureau]::Cliquer((Tuile 3), $my); Verifier 'ouvre les Réglages' (Jusqua { @(Get-Process SystemSettings -ErrorAction SilentlyContinue).Count -ge 1 } 20) "(devant : $([Bureau]::Devant()))"; Start-Sleep 3; Photo '5_reglages'
Get-Process SystemSettings -ErrorAction SilentlyContinue | Stop-Process -Force; Degager 2
$jour = ([int](Get-Date).DayOfWeek + 6) % 7; [Bureau]::Cliquer([int]((48 + 137 + 26.6 * $jour) * $u), [int]((500 + 69) * $u)); Start-Sleep 2; $s = @(Get-Content "$Moteur/semaine.txt" -Encoding utf8 -ErrorAction SilentlyContinue | Where-Object { $_ -match '^Projet' }); Verifier 'un cœur se coche' (@($s -match 'x').Count -gt 0) "($s ; sous la souris : $([Bureau]::Sous([int]((48 + 137 + 26.6 * $jour) * $u), [int]((500 + 69) * $u))))"
[Bureau]::Glisser([int]((48 + 290) * $u), [int]((48 + 130) * $u), [int]((48 + 590) * $u), [int]((48 + 330) * $u)); Start-Sleep 2; $s = @(Get-Content "$Moteur/gadgets.txt" -Encoding utf8 -ErrorAction SilentlyContinue | Where-Object { $_ -match '^horloge' }); Verifier 'un gadget se déplace' (@($s -match '= 1 [23][0-9]{2} 2[0-9]{2}').Count -gt 0) "($s)"; Photo '6_deplace'
[Bureau]::Cliquer((Tuile 0), $my); Start-Sleep 3; $vu = [Bureau]::Visibles('SysListView32'); if (-not $vu) { [Bureau]::Cliquer((Tuile 0), $my); Start-Sleep 3; $vu = [Bureau]::Visibles('SysListView32') }; Photo '7_icones'; Verifier 'Bureau remontre les icônes' ($vu -ge 1) "(devant : $([Bureau]::Devant()))"
[Bureau]::Cliquer((Tuile 0), $my); Verifier 'et les gadgets reviennent' (Jusqua { [Bureau]::Visibles('SysListView32') -eq 0 } 6)

Dire "`n== Ce que ça coûte"
Degager 2; $bilan.avec = @(Cout 'cyberos_fond', 'dwm' 15); Tableau $bilan.avec; Dire 'Sans carte graphique, le processeur dessine tout : ce chiffre ne vaut pas pour un vrai PC.'

Dire "`n== Plein écran"
$f = Start-Process pwsh -PassThru -WindowStyle Hidden -ArgumentList '-NoProfile', '-Command', 'Add-Type -AssemblyName System.Windows.Forms; $w=New-Object Windows.Forms.Form; $w.FormBorderStyle=0; $w.WindowState=2; $w.BackColor=[Drawing.Color]::Black; $t=New-Object Windows.Forms.Timer; $t.Interval=22000; $t.add_Tick({$w.Close()}); $t.Start(); $w.add_Shown({$w.Activate()}); [Windows.Forms.Application]::Run($w)'
Start-Sleep 9; Photo '8_plein_ecran'; Verifier 'barre cachée en plein écran' ([Bureau]::Visibles('CYBEROS Barre') -eq 0) "(devant : $([Bureau]::Devant()))"; $bilan.plein = @(Cout 'cyberos_fond' 6); Tableau $bilan.plein; Verifier 'rien à payer en plein écran' ($bilan.plein[0].processeur -lt 3)
if (-not $f.WaitForExit(30000)) { Stop-Process -Id $f.Id -Force }; Verifier 'barre revenue après' (Jusqua { [Bureau]::Visibles('CYBEROS Barre') -eq 2 } 8)

Dire "`n== Explorateur relancé"
Stop-Process -Name explorer -Force; Start-Sleep 14; if (-not (Get-Process explorer -ErrorAction SilentlyContinue)) { Start-Process explorer; Start-Sleep 8 }; Degager 2; Start-Sleep 3
Verifier 'tout revient' (-not $p.HasExited -and [Bureau]::Visibles('CYBEROS Barre') -eq 2 -and [Bureau]::Visibles('Shell_TrayWnd') -eq 0 -and [Bureau]::Visibles('SysListView32') -eq 0 -and [Bureau]::Visibles('CYBEROS Gadget') -ge 8) "(barre $([Bureau]::Visibles('CYBEROS Barre')), Windows $([Bureau]::Visibles('Shell_TrayWnd')), icônes $([Bureau]::Visibles('SysListView32')), gadgets $([Bureau]::Visibles('CYBEROS Gadget')))"; Photo '9_explorateur'

Dire "`n== Programme tué : le garde doit tout rendre"
Stop-Process -Id $p.Id -Force; Verifier 'barre de Windows rendue' (Jusqua { [Bureau]::Visibles('Shell_TrayWnd') -ge 1 } 8); Verifier 'icônes rendues' (Jusqua { [Bureau]::Visibles('SysListView32') -ge 1 } 5); Start-Sleep 2; Verifier 'plus aucun exemplaire' (@(Get-Process cyberos_fond -ErrorAction SilentlyContinue).Count -eq 0)

Dire "`n== Arrêt normal"
$p = Lancer; Start-Sleep 12; Verifier 'relancé' ([Bureau]::Visibles('CYBEROS Barre') -eq 2); [void](Attendre (Lancer '--arret') 15); Verifier 'fermé proprement' ($p.WaitForExit(12000)); Start-Sleep 4; Degager 3; $place2 = [Bureau]::Place()
Verifier 'bureau d''avant' ([Bureau]::Visibles('Shell_TrayWnd') -ge 1 -and [Bureau]::Visibles('SysListView32') -ge 1 -and $place2 -eq $place0) "(place $place2, avant $place0)"; Photo '10_apres'; $e = Ecart '1_avant' '10_apres'; Dire "$e % de l'écran diffère d'avant"; Journal
Dire "`n== Mise en place sur un PC, puis retour en arrière"
# Le même dossier que sur un vrai PC : les fonds tournent déjà seuls, puis les deux scripts font le reste
$pc = Join-Path $env:TEMP 'CYBEROS'; Copy-Item $Moteur $pc -Recurse -Force; New-Item -ItemType Directory -Force "$pc/outils" | Out-Null; Copy-Item "$PSScriptRoot/pc/*.ps1" "$pc/outils"; Copy-Item "$pc/watts.exe" "$pc/outils" -ErrorAction SilentlyContinue; Copy-Item "$pc/cyberos_fond.exe" "$pc/cyberos_apercu.exe"; Remove-Item "$pc/gadgets.txt", "$pc/semaine.txt", "$pc/barre.txt" -ErrorAction SilentlyContinue
Set-Content "$pc/reglages.txt" 'ecran1 = cerisiers' -Encoding utf8; $q = Start-Process -FilePath "$pc/cyberos_fond.exe" -WorkingDirectory $pc -PassThru; Start-Sleep 8; Verifier 'fonds seuls : barre de Windows en place' (-not $q.HasExited -and [Bureau]::Visibles('Shell_TrayWnd') -ge 1 -and [Bureau]::Visibles('CYBEROS Barre') -eq 0)
$m = Start-Process powershell.exe -PassThru -WindowStyle Hidden -ArgumentList '-NoProfile', '-ExecutionPolicy', 'Bypass', '-File', "`"$pc\outils\nouveau_bureau.ps1`""; $fini = $m.WaitForExit(150000); Get-Content "$pc/mesures/journal_nouveau.txt" -Encoding utf8 -ErrorAction SilentlyContinue | Where-Object { $_ -match '^  |^\d\.' } | ForEach-Object { Dire "    $_" }
$n = Get-Content "$pc/mesures/nouveau.json" -Raw -Encoding utf8 -ErrorAction SilentlyContinue | ConvertFrom-Json; Verifier 'mise en place terminée' ($fini -and $n -and $n.remplace -and -not $n.ancienRemis)
Verifier 'le nouveau bureau est là' ([Bureau]::Visibles('CYBEROS Barre') -eq 2 -and [Bureau]::Visibles('Shell_TrayWnd') -eq 0 -and [Bureau]::Visibles('SysListView32') -eq 0); Verifier 'caché pendant le plein écran' ($n.vuPlein.barres -eq 0 -and $n.vuReprise.barres -eq 2) "($($n.vuPlein.barres) puis $($n.vuReprise.barres))"; Photo '11_mise_en_place'
$m = Start-Process powershell.exe -PassThru -WindowStyle Hidden -ArgumentList '-NoProfile', '-ExecutionPolicy', 'Bypass', '-File', "`"$pc\outils\revenir.ps1`""; [void]$m.WaitForExit(60000); Start-Sleep 4
Verifier 'retour en arrière' ([Bureau]::Visibles('CYBEROS Barre') -eq 0 -and [Bureau]::Visibles('Shell_TrayWnd') -ge 1 -and [Bureau]::Visibles('SysListView32') -ge 1 -and @(Get-Process cyberos_fond -ErrorAction SilentlyContinue).Count -ge 1) "(moteurs $(@(Get-Process cyberos_fond -ErrorAction SilentlyContinue).Count), réglages : $((Get-Content "$pc/reglages.txt" -Encoding utf8) -join ' ; '))"
# Un moteur abîmé : le script doit remettre l'ancien tout seul
Copy-Item "$env:SystemRoot/System32/where.exe" "$pc/cyberos_apercu.exe" -Force; $m = Start-Process powershell.exe -PassThru -WindowStyle Hidden -ArgumentList '-NoProfile', '-ExecutionPolicy', 'Bypass', '-File', "`"$pc\outils\nouveau_bureau.ps1`""; [void]$m.WaitForExit(150000); $n = Get-Content "$pc/mesures/nouveau.json" -Raw -Encoding utf8 | ConvertFrom-Json
Verifier 'moteur abîmé : l''ancien est remis' ($n.ancienRemis -and [Bureau]::Visibles('Shell_TrayWnd') -ge 1 -and [Bureau]::Visibles('SysListView32') -ge 1 -and @(Get-Process cyberos_fond -ErrorAction SilentlyContinue).Count -ge 1) "(moteurs $(@(Get-Process cyberos_fond -ErrorAction SilentlyContinue).Count))"
[void](Attendre (Start-Process -FilePath "$pc/cyberos_fond.exe" -ArgumentList '--arret' -WorkingDirectory $pc -PassThru) 15)
Stop-Process -Id $j.Id -Force -ErrorAction SilentlyContinue; Stop-Job $presence, $calme; $bilan | ConvertTo-Json -Depth 5 | Set-Content "$Sortie/bilan.json" -Encoding utf8; Remove-Item "$Moteur/reglages.txt", "$Moteur/gadgets.txt", "$Moteur/semaine.txt", "$Moteur/barre.txt" -ErrorAction SilentlyContinue
if ($ratés.Count) { Dire "AU MOINS UN ESSAI A ÉCHOUÉ : $($ratés -join ', ')"; exit 1 }
Dire 'Tous les essais de la barre et des gadgets sont passés.'

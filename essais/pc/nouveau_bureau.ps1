# CYBEROS : met en place le nouveau bureau (barre en verre et gadgets), puis mesure ce qu'il coûte.
# À ranger dans le dossier « outils », à côté du moteur. Le nouveau moteur attend sous le nom cyberos_apercu.exe ; l'ancien est gardé dans outils\anciens.
# Rien n'est réglé dans Windows : la barre des tâches et les icônes du bureau sont seulement cachées, et reviennent dès que le moteur s'arrête.
# Pour revenir en arrière : double-clic sur Revenir.cmd. Ou clic droit sur la loupe de la barre, puis « Barre et gadgets ».
param([int]$Paroles = 0)  # 1 : cherche les paroles sur LRCLIB, qui reçoit alors le titre, l'artiste et la durée du morceau
$ErrorActionPreference = 'Continue'; $racine = Split-Path $PSScriptRoot; $m = Join-Path $racine 'mesures'; New-Item -ItemType Directory -Force $m | Out-Null
Start-Transcript -Path (Join-Path $m 'journal_nouveau.txt') -Force | Out-Null
Add-Type @"
using System; using System.Text; using System.Runtime.InteropServices;
public static class Vue {
  delegate bool R(IntPtr f, IntPtr p); [DllImport("user32.dll")] static extern bool EnumWindows(R r, IntPtr l); [DllImport("user32.dll")] static extern bool EnumChildWindows(IntPtr p, R r, IntPtr l);
  [DllImport("user32.dll", CharSet=CharSet.Unicode)] static extern int GetClassName(IntPtr f, StringBuilder s, int n); [DllImport("user32.dll")] static extern bool IsWindowVisible(IntPtr f);
  public static int Nombre(string c) { int n = 0; R v = (f, p) => { var s = new StringBuilder(256); GetClassName(f, s, 256); if (s.ToString() == c && IsWindowVisible(f)) n++; return true; }; EnumWindows((f, p) => { v(f, p); EnumChildWindows(f, v, IntPtr.Zero); return true; }, IntPtr.Zero); return n; }
}
"@
# Temps passé par la carte graphique pour chaque programme, comme dans le Gestionnaire des tâches mais sans arrondi
function Carte {
  $r = @{ heure = [Diagnostics.Stopwatch]::GetTimestamp() }
  Get-CimInstance Win32_PerfRawData_GPUPerformanceCounters_GPUEngine -ErrorAction SilentlyContinue | ForEach-Object { if ($_.Name -match '^pid_(\d+)_.*engtype_(.+)$') { $r["$($Matches[1])|$($Matches[2])"] += [double]$_.RunningTime } }
  $r
}
function Part($a, $b, $id, $motif) { $d = ($b.heure - $a.heure) / [Diagnostics.Stopwatch]::Frequency; $s = 0.0; foreach ($k in $b.Keys) { if ($k -ne 'heure') { $p, $t = $k -split '\|'; if ($p -eq "$id" -and $t -match $motif) { $s += $b[$k] - [double]$a[$k] } } }; [math]::Round($s / 1e7 / $d * 100, 2) }
# Puissance de la carte pendant ce temps, si le pilote la donne : watts.exe pour AMD, nvidia-smi pour NVIDIA
$lecteur = @($PSScriptRoot | ForEach-Object { Join-Path $_ 'watts.exe' } | Where-Object { Test-Path $_ })[0]; $nvidia = (Get-Command nvidia-smi.exe -ErrorAction SilentlyContinue).Source
function Puissance([int]$s) {
  if ($lecteur) { $j = & $lecteur $s 2>$null | ConvertFrom-Json; if ($j.watts) { return $j } }
  if ($nvidia) { $v = @(foreach ($i in 1..$s) { Start-Sleep 1; $x = ((& $nvidia '--query-gpu=power.draw,clocks.gr,clocks.mem' '--format=csv,noheader,nounits') | Select-Object -First 1) -split ','; if ($x.Count -eq 3) { , ($x | ForEach-Object { [double]($_.Trim()) }) } }); if ($v.Count) { return [pscustomobject]@{ watts = [math]::Round(($v | ForEach-Object { $_[0] } | Measure-Object -Average).Average, 2); puceMHz = [math]::Round(($v | ForEach-Object { $_[1] } | Measure-Object -Average).Average); memoireMHz = [math]::Round(($v | ForEach-Object { $_[2] } | Measure-Object -Average).Average) } } }
  Start-Sleep $s
}
$exe = Join-Path $racine 'cyberos_fond.exe'; $dwm = @(Get-Process dwm -ErrorAction SilentlyContinue)[0].Id; $r = [ordered]@{ date = (Get-Date -Format 'yyyy-MM-dd HH:mm') }
function Etat($nom, [int]$s) {
  $p.Refresh(); $c = $p.TotalProcessorTime.TotalMilliseconds; $h = [Diagnostics.Stopwatch]::StartNew(); $a = Carte; $w = Puissance $s; $b = Carte; $p.Refresh()
  $o = [pscustomobject]@{ etat = $nom; watts = $w.watts; memoireMHz = $w.memoireMHz; carte3d = Part $a $b $p.Id '^3D|Compute|Copy'; carteVideo = Part $a $b $p.Id 'Video'; bureau = Part $a $b $dwm '.'; processeur = [math]::Round(($p.TotalProcessorTime.TotalMilliseconds - $c) / $h.ElapsedMilliseconds * 100, 2); memoireMo = [math]::Round($p.PrivateMemorySize64 / 1MB, 1) }
  Write-Host ('  {0,-26} {1} W   carte {2} %   puce vidéo {3} %   assemblage de l''écran {4} %   processeur {5} % d''un coeur   {6} Mo' -f $nom, $o.watts, $o.carte3d, $o.carteVideo, $o.bureau, $o.processeur, $o.memoireMo); $o
}
function Poser($de) { foreach ($i in 1..10) { try { Copy-Item $de $exe -Force -ErrorAction Stop; return $true } catch { Start-Sleep 1 } }; $false }
function Regler($cle, $valeur) { $f = Join-Path $racine 'reglages.txt'; $l = @(Get-Content $f -Encoding UTF8 -ErrorAction SilentlyContinue | Where-Object { $_ -notmatch "^$cle\s*=" }); [IO.File]::WriteAllLines($f, [string[]]($l + "$cle = $valeur")) }
function Vu($nom) { $v = [pscustomobject]@{ moment = $nom; barres = [Vue]::Nombre('CYBEROS Barre'); gadgets = [Vue]::Nombre('CYBEROS Gadget'); barreWindows = [Vue]::Nombre('Shell_TrayWnd') + [Vue]::Nombre('Shell_SecondaryTrayWnd'); icones = [Vue]::Nombre('SysListView32') }; Write-Host "  $nom : $($v.barres) fenêtres de barre, $($v.gadgets) gadgets, barre de Windows visible $($v.barreWindows), icônes visibles $($v.icones)"; $v }
$r.avant = Vu 'avant'; $p = @(Get-Process cyberos_fond -ErrorAction SilentlyContinue | Sort-Object StartTime)[0]
if ($p) { Write-Host '1. Les fonds seuls'; $r.fonds = Etat 'fonds seuls' 10; Start-Process -FilePath $exe -ArgumentList '--arret' -WorkingDirectory $racine -Wait; if (-not $p.WaitForExit(15000)) { Write-Host '  le moteur ne répond pas : je le ferme'; Stop-Process -Id $p.Id -Force }; Start-Sleep 2 }
Write-Host '2. Le nouveau bureau'; $ancien = Join-Path $PSScriptRoot 'anciens'; New-Item -ItemType Directory -Force $ancien | Out-Null; $garde = Join-Path $ancien "cyberos_fond_$(Get-Date -Format 'MMdd_HHmmss').exe"; Copy-Item $exe $garde -Force; $nouveau = Join-Path $racine 'cyberos_apercu.exe'
$r.remplace = Poser $nouveau; if (-not $r.remplace) { Write-Host '  le moteur n''a pas pu être remplacé' }
Regler 'barre' 1; Regler 'gadgets' 1; Regler 'sans_icones' 1; Regler 'chat' 1; Regler 'paroles' $Paroles
$p = Start-Process -FilePath $exe -WorkingDirectory $racine -PassThru; Start-Sleep 12
$r.apres = Vu 'en place'
if ($p.HasExited -or -not $r.remplace -or $r.apres.barres -eq 0) {
  # Quelque chose ne va pas : on remet tout de suite l'ancien moteur et l'ancien bureau
  Write-Host '  le nouveau bureau ne s''est pas affiché : je remets l''ancien'; Get-Content (Join-Path $racine 'journal.txt') -Encoding UTF8 -ErrorAction SilentlyContinue | ForEach-Object { Write-Host "  $_" }
  Start-Process -FilePath $exe -ArgumentList '--arret' -WorkingDirectory $racine -Wait; if (-not $p.WaitForExit(10000)) { Stop-Process -Id $p.Id -Force; Start-Sleep 3 }
  [void](Poser $garde); Regler 'barre' 0; Regler 'gadgets' 0; Regler 'sans_icones' 0; $p = Start-Process -FilePath $exe -WorkingDirectory $racine -PassThru; Start-Sleep 6; $r.ancienRemis = $true; $r.retour = Vu 'ancien bureau'
} else {
  $r.bureau = Etat 'nouveau bureau' 14
  Write-Host '3. Un programme en plein écran, pendant 13 secondes'
  $f = Start-Process powershell.exe -PassThru -WindowStyle Hidden -ArgumentList '-NoProfile', '-Command', 'Add-Type -AssemblyName System.Windows.Forms; $w=New-Object Windows.Forms.Form; $w.FormBorderStyle=0; $w.WindowState=2; $w.TopMost=$true; $w.BackColor=[Drawing.Color]::Black; $t=New-Object Windows.Forms.Timer; $t.Interval=13000; $t.add_Tick({$w.Close()}); $t.Start(); $w.add_Shown({$w.Activate()}); [Windows.Forms.Application]::Run($w)'
  Start-Sleep 5; $r.vuPlein = Vu 'en plein écran'; $r.pleinEcran = Etat 'plein écran' 6; if (-not $f.WaitForExit(20000)) { Stop-Process -Id $f.Id -Force }
  Start-Sleep 4; $r.vuReprise = Vu 'après le plein écran'
}
Get-Content (Join-Path $racine 'journal.txt') -Encoding UTF8 | ForEach-Object { Write-Host "  $_" }; $r | ConvertTo-Json -Depth 4 | Set-Content (Join-Path $m 'nouveau.json') -Encoding UTF8
Stop-Transcript | Out-Null; Set-Content (Join-Path $m 'nouveau_fini.txt') (Get-Date -Format 'HH:mm:ss'); Write-Host "`nFini. Cette fenêtre se ferme dans 4 secondes."; Start-Sleep 4

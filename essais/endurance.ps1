# Endurance : le bureau complet tourne longtemps et se fait malmener sans arrêt (clics, glissers, menus, plein écran, écran qui change de taille, explorateur relancé).
# Chaque minute, on relève sa mémoire et ses objets : une fuite ou un plantage se voit tout de suite.
param([string]$Moteur = "$PSScriptRoot/../moteur", [string]$Sortie = "$PSScriptRoot/../resultats", [int]$Minutes = 45, [int]$Graine = 2027)
$Moteur = (Resolve-Path $Moteur).Path; New-Item -ItemType Directory -Force $Sortie | Out-Null; $Sortie = (Resolve-Path $Sortie).Path
. "$PSScriptRoot/commun.ps1"; . "$PSScriptRoot/fenetres.ps1"
$exe = Join-Path $Moteur 'cyberos_fond.exe'; $hasard = New-Object Random $Graine; $compte = @{}; $ratés = [System.Collections.Generic.List[string]]::new()
function Lancer([string[]]$a) { if ($a) { Start-Process -FilePath $exe -ArgumentList $a -WorkingDirectory $Moteur -PassThru } else { Start-Process -FilePath $exe -WorkingDirectory $Moteur -PassThru } }
function Verifier($nom, [bool]$ok, $detail = '') { if (-not $ok) { $ratés.Add($nom) }; Dire "$(if ($ok) { '  ok  ' } else { ' RATÉ ' }) $nom $detail" }
function Plaque { $r = (@([Bureau]::Trouver('CYBEROS Barre') | Where-Object { $_[0] -eq '1' } | ForEach-Object { , ($_ -split ' ', 6) } | Sort-Object { [int]$_[3] })[0]); if ($r) { [pscustomobject]@{ x = [int]$r[1]; y = [int]$r[2]; l = [int]$r[3]; h = [int]$r[4] } } }
function Cartes { @([Bureau]::Trouver('CYBEROS Gadget') | Where-Object { $_[0] -eq '1' } | ForEach-Object { , ($_ -split ' ', 6) }) }
function Ranger { Stop-Process -Name msedge, SystemSettings, WinStore.App, notepad, Copilot -Force -ErrorAction SilentlyContinue; try { (New-Object -ComObject Shell.Application).Windows() | ForEach-Object { $_.Quit() } } catch { } }
function Echap { [System.Windows.Forms.SendKeys]::SendWait('{ESC}'); Start-Sleep -Milliseconds 150; [System.Windows.Forms.SendKeys]::SendWait('{ESC}') }
function Releve($m) { $p.Refresh(); [pscustomobject]@{ minute = $m; memoireMo = [math]::Round($p.PrivateMemorySize64 / 1MB, 1); poignees = $p.HandleCount; fils = $p.Threads.Count; gdi = [Bureau]::Objets($p.Handle, 0); fenetres = [Bureau]::Objets($p.Handle, 1); secondesProcesseur = [math]::Round($p.TotalProcessorTime.TotalSeconds) } }
function Faire($nom) { $compte[$nom] = 1 + [int]$compte[$nom] }

Dire "Écran en 1920 x 1080 : $([Ecran]::Regler(1920, 1080))"; Start-Sleep 2; if (-not (Get-Process explorer -ErrorAction SilentlyContinue)) { Start-Process explorer; Start-Sleep 8 }
Systeme; $presence = Presence; $silence = Start-ThreadJob $CHASSER; Ouvrir-Bureau; Degager 3
$j = Start-Process powershell.exe -PassThru -WindowStyle Hidden -ArgumentList '-NoProfile', '-ExecutionPolicy', 'Bypass', '-File', "$PSScriptRoot\jouer.ps1", '-Duree', "$(60 * $Minutes + 600)"
Set-Content "$Moteur/reglages.txt" "ecran1 = cerisiers`r`nbarre = 1`r`ngadgets = 1`r`nsans_icones = 1`r`nparoles = 0" -Encoding utf8
$debut = Get-Date; $p = Lancer; Start-Sleep 20; [void]$p.Handle; Verifier 'démarré' (-not $p.HasExited -and [Bureau]::Visibles('CYBEROS Barre') -eq 2)
$releves = [System.Collections.Generic.List[object]]::new(); $releves.Add((Releve 0)); $tailles = @(@(1600, 900), @(1280, 720), @(2560, 1440), @(1920, 1080)); $fin = (Get-Date).AddMinutes($Minutes); $min = 0
while ((Get-Date) -lt $fin -and -not $p.HasExited) {
  $b = Plaque; $c = Cartes; $z = $hasard.Next(100)
  try {
    if ($z -lt 30 -and $b) { [Bureau]::Aller($b.x + $hasard.Next(8, $b.l - 8), $b.y + [int]($b.h / 2)); Faire 'survols' }
    elseif ($z -lt 42 -and $b) { [Bureau]::Cliquer($b.x + $hasard.Next(130, [math]::Max(131, $b.l - 110)), $b.y + [int]($b.h / 2)); Faire 'clics sur la barre' }
    elseif ($z -lt 62 -and $c.Count) { $g = $c[$hasard.Next($c.Count)]; [Bureau]::Cliquer([int]$g[1] + $hasard.Next(4, [int]$g[3] - 4), [int]$g[2] + $hasard.Next(4, [int]$g[4] - 4)); Faire 'clics sur les gadgets' }
    elseif ($z -lt 72 -and $c.Count) { $g = $c[$hasard.Next($c.Count)]; $x = [int]$g[1] + 20; $y = [int]$g[2] + 12; [Bureau]::Glisser($x, $y, $hasard.Next(40, 1240), $hasard.Next(40, 620)); Faire 'gadgets déplacés' }
    elseif ($z -lt 77 -and $c.Count) { $g = $c[$hasard.Next($c.Count)]; [Bureau]::CliquerDroit([int]$g[1] + 20, [int]$g[2] + 20); Start-Sleep -Milliseconds 500; Echap; Faire 'menus ouverts' }
    elseif ($z -lt 82 -and $b) { [Bureau]::CliquerDroit($b.x + $hasard.Next(8, $b.l - 8), $b.y + [int]($b.h / 2)); Start-Sleep -Milliseconds 500; Echap; Faire 'menus ouverts' }
    elseif ($z -lt 87 -and $b) { [Bureau]::Roulette($b.x + $b.l - 40, $b.y + [int]($b.h / 2), $hasard.Next(-3, 4)); Faire 'tours de molette' }
    elseif ($z -lt 92) { Ranger; Faire 'rangements' }
    else { Start-Sleep -Milliseconds 800 }
  } catch { Dire "    action $z : $_" }
  Start-Sleep -Milliseconds $hasard.Next(120, 500)
  $m = [int][math]::Floor(((Get-Date) - $debut).TotalMinutes)
  if ($m -gt $min) {
    $min = $m; $r = Releve $m; $releves.Add($r); Dire ('  {0,2} min   {1,6} Mo   {2,5} poignées   {3,3} fils   {4,4} objets graphiques   {5,4} fenêtres et menus' -f $r.minute, $r.memoireMo, $r.poignees, $r.fils, $r.gdi, $r.fenetres)
    if ($m % 4 -eq 0) { $t = $tailles[($m / 4) % 4]; $k = [Ecran]::Regler($t[0], $t[1]); Faire 'changements de taille'; Dire "    écran en $($t -join ' x ') : $k"; Start-Sleep 5 }
    if ($m % 5 -eq 0) { Ranger; $f = Start-Process pwsh -PassThru -WindowStyle Hidden -ArgumentList '-NoProfile', '-Command', 'Add-Type -AssemblyName System.Windows.Forms; $w=New-Object Windows.Forms.Form; $w.FormBorderStyle=0; $w.WindowState=2; $t=New-Object Windows.Forms.Timer; $t.Interval=8000; $t.add_Tick({$w.Close()}); $t.Start(); $w.add_Shown({$w.Activate()}); [Windows.Forms.Application]::Run($w)'; Start-Sleep 7; $v = [Bureau]::Visibles('CYBEROS Barre'); if ($v) { Dire "    plein écran : barre encore là ($v), devant $([Bureau]::Devant())" }; if (-not $f.WaitForExit(20000)) { Stop-Process -Id $f.Id -Force }; Faire 'passages en plein écran'; Start-Sleep 3 }
    if ($m % 11 -eq 0) { Stop-Process -Name explorer -Force; Start-Sleep 12; if (-not (Get-Process explorer -ErrorAction SilentlyContinue)) { Start-Process explorer; Start-Sleep 8 }; Faire 'explorateur relancé' }
    if ($m % 7 -eq 0) { Remove-Item "$Moteur/gadgets.txt" -ErrorAction SilentlyContinue }
  }
}
Dire "`n== Après $min minutes"; Dire "actions : $(($compte.GetEnumerator() | Sort-Object Name | ForEach-Object { "$($_.Value) $($_.Name)" }) -join ', ')"
Verifier 'jamais planté' (-not $p.HasExited) "$(if ($p.HasExited) { "(code $($p.ExitCode))" })"
Ranger; [void][Ecran]::Regler(1920, 1080); Start-Sleep 6; Degager 2; Start-Sleep 8; $r = Releve ($min + 1); $releves.Add($r); $d = $releves[[math]::Min(3, $releves.Count - 1)]
Dire "début : $($d.memoireMo) Mo, $($d.poignees) poignées, $($d.gdi) objets, $($d.fenetres) fenêtres ; fin : $($r.memoireMo) Mo, $($r.poignees) poignées, $($r.gdi) objets, $($r.fenetres) fenêtres"
Verifier 'mémoire stable' ($r.memoireMo -lt $d.memoireMo + 25); Verifier 'poignées stables' ($r.poignees -lt $d.poignees + 120); Verifier 'objets stables' ($r.gdi -lt $d.gdi + 60 -and $r.fenetres -lt $d.fenetres + 40)
Verifier 'barre et gadgets toujours là' ([Bureau]::Visibles('CYBEROS Barre') -eq 2 -and (Cartes).Count -ge 6) "(barre $([Bureau]::Visibles('CYBEROS Barre')), gadgets $((Cartes).Count), barre de Windows $([Bureau]::Visibles('Shell_TrayWnd')))"
$e = @(Get-WinEvent -FilterHashtable @{ LogName = 'Application'; StartTime = $debut; Id = 1000, 1002 } -ErrorAction SilentlyContinue | Where-Object { $_.Message -match 'cyberos_fond|explorer\.exe|dwm\.exe' }); Verifier 'aucune erreur notée par Windows' ($e.Count -eq 0) "($($e.Count)) $(($e | Select-Object -First 2 | ForEach-Object { ($_.Message -split "`n")[0] }) -join ' ; ')"
$k = Lancer '--arret'; [void]$k.WaitForExit(15000); Verifier 'fermé proprement' ($p.WaitForExit(15000)); Start-Sleep 4; Verifier 'bureau de Windows rendu' ([Bureau]::Visibles('Shell_TrayWnd') -ge 1 -and [Bureau]::Visibles('SysListView32') -ge 1)
if (Test-Path "$Moteur/journal.txt") { Get-Content "$Moteur/journal.txt" -Encoding utf8 | Group-Object | Sort-Object Count -Descending | Select-Object -First 14 | ForEach-Object { Dire "    $($_.Count) x $($_.Name)" } }
Stop-Process -Id $j.Id -Force -ErrorAction SilentlyContinue; Stop-Job $presence, $silence; $releves | ConvertTo-Json | Set-Content "$Sortie/endurance.json" -Encoding utf8
if ($ratés.Count) { Dire "AU MOINS UN ESSAI A ÉCHOUÉ : $($ratés -join ', ')"; exit 1 }
Dire "Endurance réussie : $min minutes."

<# CyberOS : mesure les images par seconde d'un vrai jeu, sans rien mettre dedans.
   PresentMon (Intel, gratuit, code ouvert) lit ce que Windows note déjà pour chaque image : aucun crochet, aucune injection.

   .\mesurer_jeu.ps1 -Quoi "mon Windows"     lance ton jeu, mets-toi toujours au même endroit, puis appuie sur F10 : 60 secondes sont mesurées
   .\mesurer_jeu.ps1 -Quoi "CyberOS"         la même chose, plus tard, sur l'autre système ou avec l'autre réglage
   .\mesurer_jeu.ps1 -Tableau                toutes tes mesures, côte à côte
   -Simple : seulement le rythme des images, sans la carte graphique ni l'écran (pour une machine virtuelle)

   Fais au moins trois mesures de chaque : deux mesures du même réglage ne donnent jamais le même chiffre, et c'est cet écart qui dit si un gain est vrai. #>
[CmdletBinding()] param([string]$Quoi, [int]$Secondes = 60, [string]$Touche = 'F10', [switch]$Maintenant, [switch]$Simple, [switch]$Tableau, [string]$Dossier = (Join-Path ([Environment]::GetFolderPath('MyDocuments')) 'CYBEROS\mesures_jeux'), [string]$PresentMon)
$ErrorActionPreference = 'Stop'; if (-not $PresentMon) { $PresentMon = Join-Path $PSScriptRoot 'PresentMon.exe' }; $POINT = [Globalization.CultureInfo]::InvariantCulture; $liste = Join-Path $Dossier 'mesures.csv'; New-Item -ItemType Directory -Force $Dossier | Out-Null
$VERSION = '2.6.1'; $ADRESSE = "https://github.com/GameTechDev/PresentMon/releases/download/v$VERSION/PresentMon-$VERSION-x64.exe"; $EMPREINTE = '809c339627136cb618b1c702a330045614d90bed42a9a4c74f0d817d8142845a'
function Nombre($x) { $d = 0.0; if ([double]::TryParse([string]$x, [Globalization.NumberStyles]::Float, $POINT, [ref]$d)) { $d } else { [double]::NaN } }
function Moyenne($l) { ($l | Measure-Object -Average).Average }

# Un fichier de PresentMon : une ligne par image. Le jeu est le programme qui en a présenté le plus
function Resumer([string]$csv) {
  $t = New-Object IO.StreamReader $csv; $c = $t.ReadLine().Split(','); $i = @{}; for ($k = 0; $k -lt $c.Count; $k++) { $i[$c[$k].Trim()] = $k }
  $col = { param($noms) foreach ($n in $noms) { if ($i.ContainsKey($n)) { return $i[$n] } }; -1 }
  $app = & $col 'Application'; $im = & $col 'MsBetweenPresents', 'FrameTime'; $cpu = & $col 'MsCPUBusy', 'CPUBusy'; $gpu = & $col 'MsGPUBusy', 'GPUBusy'; $lat = & $col 'DisplayLatency', 'MsUntilDisplayed'; if ($app -lt 0 -or $im -lt 0) { throw "colonnes inconnues : $($c -join ', ')" }
  $p = @{}; while ($null -ne ($l = $t.ReadLine())) { $v = $l.Split(','); $x = Nombre $v[$im]; if ([double]::IsNaN($x) -or $x -le 0) { continue }; $n = $v[$app]; if ($n -match '^(dwm|explorer|cyberos_|ShellHost|SearchHost|StartMenu|msedgewebview2|steamwebhelper)') { continue }
    if (-not $p[$n]) { $p[$n] = @{ t = [Collections.Generic.List[double]]::new(); c = [Collections.Generic.List[double]]::new(); g = [Collections.Generic.List[double]]::new(); l = [Collections.Generic.List[double]]::new() } }; $q = $p[$n]; $q.t.Add($x)
    foreach ($w in @(@('c', $cpu), @('g', $gpu), @('l', $lat))) { if ($w[1] -ge 0) { $y = Nombre $v[$w[1]]; if (-not [double]::IsNaN($y)) { $q[$w[0]].Add($y) } } } }
  $t.Close(); if (-not $p.Count) { throw 'aucune image mesurée' }; $nom = ($p.Keys | Sort-Object { $p[$_].t.Count } -Descending)[0]; $q = $p[$nom]; $s = $q.t.ToArray(); [Array]::Sort($s); $n = $s.Count; $total = ($s | Measure-Object -Sum).Sum
  $pires = { param($part) $k = [math]::Max(1, [int][math]::Floor($n * $part)); 1000 / (Moyenne $s[($n - $k)..($n - 1)]) }; $med = $s[[int][math]::Floor($n / 2)]; $saccades = 0; foreach ($x in $s) { if ($x -gt [math]::Max($med * 2.5, $med + 4)) { $saccades++ } }
  $ms = $total / $n; [pscustomobject][ordered]@{ jeu = $nom; images = $n; secondes = [math]::Round($total / 1000, 1); parSeconde = [math]::Round(1000 / $ms, 1); un = [math]::Round((& $pires .01), 1); dixieme = [math]::Round((& $pires .001), 1); saccades = [math]::Round($saccades / ($total / 60000), 1)
    processeurMs = $(if ($q.c.Count) { [math]::Round((Moyenne $q.c), 2) }); carteMs = $(if ($q.g.Count) { [math]::Round((Moyenne $q.g), 2) }); retardMs = $(if ($q.l.Count) { [math]::Round((Moyenne $q.l), 1) }); limite = $(if (-not $q.g.Count) { '?' } elseif ((Moyenne $q.g) -gt $ms * .93) { 'carte graphique' } else { 'processeur' }) }
}

if ($Tableau) {
  if (-not (Test-Path $liste)) { Write-Host 'Aucune mesure pour le moment.'; return }; $m = @(Import-Csv $liste -Delimiter ';' -Encoding UTF8)
  foreach ($j in $m | Group-Object jeu) {
    Write-Host "`n$($j.Name)"; $g = @($j.Group | Group-Object quoi | ForEach-Object { $a = @($_.Group | ForEach-Object { Nombre $_.parSeconde }); $b = @($_.Group | ForEach-Object { Nombre $_.un }); [pscustomobject]@{ quoi = $_.Name; n = $a.Count; moy = Moyenne $a; un = Moyenne $b; ecart = (($a | Measure-Object -Maximum).Maximum - ($a | Measure-Object -Minimum).Minimum); ecartUn = (($b | Measure-Object -Maximum).Maximum - ($b | Measure-Object -Minimum).Minimum); saccades = Moyenne @($_.Group | ForEach-Object { Nombre $_.saccades }) } })
    $g | ForEach-Object { Write-Host ('  {0,-34} {1,6:n1} images/s   1 % les plus lentes {2,6:n1}   saccades {3,5:n1} par minute   {4} mesure(s), écart {5:n1}' -f $_.quoi, $_.moy, $_.un, $_.saccades, $_.n, $_.ecart) }
    for ($k = 1; $k -lt $g.Count; $k++) { foreach ($z in @(@('moy', 'ecart', 'images par seconde'), @('un', 'ecartUn', '1 % les plus lentes'))) { $d = $g[$k].($z[0]) - $g[0].($z[0]); $bruit = [math]::Max($g[0].($z[1]), $g[$k].($z[1])); $ok = $g[0].n -ge 3 -and $g[$k].n -ge 3
      Write-Host ("  {0} par rapport à {1}, {2} : {3:+0.0;-0.0} %, {4}" -f $g[$k].quoi, $g[0].quoi, $z[2], ($d / $g[0].($z[0]) * 100), $(if (-not $ok) { 'pas assez de mesures pour conclure (il en faut trois de chaque)' } elseif ([math]::Abs($d) -le $bruit) { 'pas prouvé : plus petit que l''écart entre deux mesures du même réglage' } else { 'vrai écart' })) } } }
  return
}

if (-not $Quoi) { throw 'Dis ce que tu mesures, par exemple : -Quoi "mon Windows"' }
if (-not (Test-Path $PresentMon)) {
  Write-Host "Il manque PresentMon $VERSION, l'outil gratuit d'Intel qui compte les images (980 Ko) :`n$ADRESSE"; if ((Read-Host 'Le télécharger maintenant ? (oui/non)') -notmatch '^o') { return }
  [Net.ServicePointManager]::SecurityProtocol = 'Tls12'; $ProgressPreference = 'SilentlyContinue'; Invoke-WebRequest $ADRESSE -OutFile $PresentMon -UseBasicParsing; if ((Get-FileHash $PresentMon).Hash -ne $EMPREINTE) { Remove-Item $PresentMon; throw 'Le fichier reçu n''est pas celui attendu : il est effacé.' }
}
$sg = Get-AuthenticodeSignature $PresentMon; if ($sg.Status -ne 'Valid' -or $sg.SignerCertificate.Subject -notmatch 'Intel') { throw "Ce PresentMon n'est pas celui d'Intel ($($sg.Status))." }
if (-not ([Security.Principal.WindowsPrincipal][Security.Principal.WindowsIdentity]::GetCurrent()).IsInRole([Security.Principal.WindowsBuiltInRole]::Administrator)) { throw 'Ouvre PowerShell en administrateur : Windows ne montre ses notes sur les images qu''à un administrateur.' }
$csv = Join-Path $Dossier "images_$(Get-Date -Format yyyyMMdd_HHmmss).csv"; $a = @('--timed', $Secondes, '--output_file', "`"$csv`"", '--no_console_stats', '--stop_existing_session', '--session_name', 'CyberOS', '--terminate_after_timed'); if ($Maintenant) { $a += '--delay', '3' } else { $a += '--hotkey', $Touche }; if ($Simple) { $a += '--no_track_display', '--no_track_gpu', '--no_track_input' }; $err = Join-Path $env:TEMP 'cyberos_presentmon.txt'
$pm = Start-Process $PresentMon -ArgumentList $a -PassThru -WindowStyle Hidden -RedirectStandardError $err; Start-Sleep 1; if ($pm.HasExited) { throw "PresentMon s'est arrêté tout de suite (code $($pm.ExitCode)) : $((Get-Content $err -Raw))" }
Write-Host $(if ($Maintenant) { "Mesure de $Secondes secondes en cours" } else { "Prêt. Dans ton jeu, appuie sur $Touche : un bip au début, deux bips à la fin." }); $vu = $false
while (-not $pm.HasExited) { Start-Sleep -Milliseconds 300; if (-not $vu -and (Get-ChildItem $Dossier -Filter "$([IO.Path]::GetFileNameWithoutExtension($csv))*.csv")) { $vu = $true; try { [console]::Beep(880, 180) } catch { } } }; try { [console]::Beep(660, 140); [console]::Beep(990, 200) } catch { }
$f = Get-ChildItem $Dossier -Filter "$([IO.Path]::GetFileNameWithoutExtension($csv))*.csv" | Sort-Object Length -Descending | Select-Object -First 1; if (-not $f) { throw "PresentMon n'a vu aucune image. $((Get-Content $err -Raw))" }
$r = Resumer $f.FullName; $o = Get-CimInstance Win32_OperatingSystem; $v = Get-ItemProperty 'HKLM:\SOFTWARE\Microsoft\Windows NT\CurrentVersion'; $cg = Get-CimInstance Win32_VideoController | Sort-Object AdapterRAM -Descending | Select-Object -First 1; $nv = 'C:\CYBEROS\installation\niveau.txt'
$r | Add-Member date (Get-Date -Format 'yyyy-MM-dd HH:mm'); $r | Add-Member quoi $Quoi; $r | Add-Member windows "$($v.CurrentBuild).$($v.UBR)$(if (Test-Path $nv) { ', CyberOS ' + (Get-Content $nv -Raw).Trim() })"; $r | Add-Member carte "$($cg.Name) $($cg.DriverVersion)"; $r | Add-Member programmes (Get-Process).Count; $r | Add-Member memoireLibreMo ([math]::Round($o.FreePhysicalMemory / 1KB)); $r | Add-Member modeJeu ([bool](Get-Process cyberos_jeu -ErrorAction SilentlyContinue))
$r | Select-Object date, quoi, jeu, parSeconde, un, dixieme, saccades, processeurMs, carteMs, retardMs, limite, images, secondes, windows, carte, programmes, memoireLibreMo, modeJeu | ForEach-Object { $x = $_; foreach ($p in $x.PSObject.Properties) { if ($p.Value -is [double]) { $p.Value = $p.Value.ToString($POINT) } }; $x } | Export-Csv $liste -Append -NoTypeInformation -Delimiter ';' -Encoding UTF8
Write-Host ("{0} : {1} images par seconde, 1 % les plus lentes {2}, {3} saccades par minute. Limité par : {4}." -f $r.jeu, $r.parSeconde, $r.un, $r.saccades, $r.limite); Write-Host "Noté dans $liste. Pour comparer : .\mesurer_jeu.ps1 -Tableau"

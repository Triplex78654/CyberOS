<# CYBEROS, mesurer les fonds sur ce PC. Chaque fond tourne quelques secondes dans une fenêtre qui remplit l'écran, puis se ferme.
   Rien n'est installé ni réglé. Le résultat va dans le dossier « mesures », à côté du moteur.

   .\mesurer.ps1                          trois fonds fournis, puis les tiens (six au plus)
   .\mesurer.ps1 -Fonds bus,cerisiers     seulement ceux-là
   .\mesurer.ps1 -Secondes 20             plus long, donc plus précis
   .\mesurer.ps1 -Ecran 2                 sur le deuxième écran #>
[CmdletBinding()] param([string[]]$Fonds, [int]$Secondes = 12, [int]$Ecran = 1)
$ErrorActionPreference = 'Continue'; $ici = if (Test-Path (Join-Path $PSScriptRoot 'cyberos_fond.exe')) { $PSScriptRoot } else { Split-Path $PSScriptRoot }; $exe = Join-Path $ici 'cyberos_fond.exe'; $sortie = Join-Path $ici 'mesures'
if (-not (Test-Path $exe)) { throw "cyberos_fond.exe est introuvable, à côté de ce fichier ou juste au-dessus." }; New-Item -ItemType Directory -Force $sortie | Out-Null
if (-not $Fonds) { $Fonds = @('bus', 'cerisiers', 'etoiles') + @(Get-ChildItem (Join-Path $ici 'mes-fonds') -File -ErrorAction SilentlyContinue | Where-Object Extension -in '.mp4', '.jpg', '.png', '.webm' | Select-Object -First 6 | ForEach-Object { $_.FullName }) }

# Temps passé par la carte graphique pour chaque programme, comme dans le Gestionnaire des tâches mais sans arrondi
function Carte {
  $r = @{ heure = [Diagnostics.Stopwatch]::GetTimestamp() }
  Get-CimInstance Win32_PerfRawData_GPUPerformanceCounters_GPUEngine -ErrorAction SilentlyContinue | ForEach-Object { if ($_.Name -match '^pid_(\d+)_.*engtype_(.+)$') { $r["$($Matches[1])|$($Matches[2])"] += [double]$_.RunningTime } }
  $r
}
function Part($a, $b, $id, $motif) { $d = ($b.heure - $a.heure) / [Diagnostics.Stopwatch]::Frequency; $s = 0.0; foreach ($k in $b.Keys) { if ($k -ne 'heure') { $p, $t = $k -split '\|'; if ($p -eq "$id" -and $t -match $motif) { $s += $b[$k] - [double]$a[$k] } } }; [math]::Round($s / 1e7 / $d * 100, 2) }
# Puissance de la carte pendant ce temps, si le pilote la donne : watts.exe pour AMD, nvidia-smi pour NVIDIA
$lecteur = @($ici, $PSScriptRoot | ForEach-Object { Join-Path $_ 'watts.exe' } | Where-Object { Test-Path $_ })[0]; $nvidia = (Get-Command nvidia-smi.exe -ErrorAction SilentlyContinue).Source
function Puissance([int]$s) {
  if ($lecteur) { $j = & $lecteur $s 2>$null | ConvertFrom-Json; if ($j.watts) { return $j } }
  if ($nvidia) { $v = @(foreach ($i in 1..$s) { Start-Sleep 1; $x = ((& $nvidia '--query-gpu=power.draw,clocks.gr,clocks.mem' '--format=csv,noheader,nounits') | Select-Object -First 1) -split ','; if ($x.Count -eq 3) { , ($x | ForEach-Object { [double]($_.Trim()) }) } }); if ($v.Count) { return [pscustomobject]@{ watts = [math]::Round(($v | ForEach-Object { $_[0] } | Measure-Object -Average).Average, 2); puceMHz = [math]::Round(($v | ForEach-Object { $_[1] } | Measure-Object -Average).Average); memoireMHz = [math]::Round(($v | ForEach-Object { $_[2] } | Measure-Object -Average).Average) } } }
  Start-Sleep $s
}
function Cle($f) { if (-not (Test-Path $f)) { return $f }; $b = [IO.Path]::GetFileNameWithoutExtension($f) -replace '\.\d[^.]*$', ''; $k = ($b.ToLowerInvariant() -replace '[^a-z0-9]+', '-').TrimStart('-'); if ($k.Length -gt 24) { $k = $k.Substring(0, 24) }; $k = $k.TrimEnd('-'); if ($k) { $k } else { 'fond' } }

$dwm = @(Get-Process dwm -ErrorAction SilentlyContinue)[0].Id; $res = New-Object System.Collections.Generic.List[object]
Write-Host "CYBEROS : mesure des fonds, environ $([math]::Ceiling(($Fonds.Count * ($Secondes + 4) + 10) / 60)) min. Ne touche ni la souris ni le clavier."
$a = Carte; $w0 = Puissance 8; $b = Carte; $repos = Part $a $b $dwm '.'; Write-Host "Bureau seul, sans fond animé : $repos % de la carte pour assembler l'écran$(if ($w0) { ", $($w0.watts) W" })"
foreach ($f in $Fonds) {
  $cle = Cle $f; $nom = if (Test-Path $f) { Split-Path $f -Leaf } else { $f }; Remove-Item (Join-Path $ici 'mesures.txt') -ErrorAction SilentlyContinue
  $p = Start-Process -FilePath $exe -ArgumentList '--fenetre', '--agrandie', '--ecran', $Ecran, '--scene', $cle, '--essai', $Secondes -WorkingDirectory $ici -PassThru; Start-Sleep 3
  $a = Carte; $w = Puissance ($Secondes - 5); $b = Carte; if (-not $p.WaitForExit(20000)) { Stop-Process -Id $p.Id -Force }
  $t = Get-Content (Join-Path $ici 'mesures.txt') -Raw -Encoding UTF8 -ErrorAction SilentlyContinue; if (-not $t) { Write-Host "  $nom : pas de mesure"; continue }
  $lu = { param($m) if ($t -match $m) { [double]($Matches[1] -replace ',', '.') } }; $c = if ($t -match 'calculé en (\d+ x \d+)') { $Matches[1] }; $vrai = if ($t -match 'Écran 1 : ([^,]+),') { $Matches[1] }
  $o = [pscustomobject]@{ fond = $nom; cle = $vrai; taille = $c; imagesParSeconde = & $lu 'Images par seconde : ([\d.]+)'; dessinMs = & $lu 'par image : ([\d.]+) ms'; dessinPourcent = & $lu 'soit ([\d.]+) %'; carte3d = Part $a $b $p.Id '^3D|Compute|Copy'; carteVideo = Part $a $b $p.Id 'Video'; bureau = Part $a $b $dwm '.'; processeur = & $lu 'Processeur : ([\d.]+)'; memoireMo = & $lu 'privée : ([\d.]+)'; watts = $w.watts; puceMHz = $w.puceMHz; memoireMHz = $w.memoireMHz }
  $res.Add($o); Write-Host ('  {0,-38} {1,-12} {2,5} img/s   carte {3,5} %   puce vidéo {4,5} %   processeur {5,5} % d''un coeur   {6,5} Mo   {7}' -f $nom, $o.taille, $o.imagesParSeconde, $o.carte3d, $o.carteVideo, $o.processeur, $o.memoireMo, $(if ($w) { "$($w.watts) W" }))
}
if ($w0) { $w1 = Puissance 8; Write-Host "Bureau seul, de nouveau : $($w1.watts) W" }
$g = Get-CimInstance Win32_VideoController | Where-Object { $_.PNPDeviceID -like 'PCI\*' } | ForEach-Object { "$($_.Name), pilote $($_.DriverVersion)" }
[pscustomobject]@{ date = (Get-Date -Format 'yyyy-MM-dd HH:mm'); cartes = @($g); secondes = $Secondes; ecran = $Ecran; bureauAuRepos = $repos; repos = $w0; reposApres = $w1; fonds = $res } | ConvertTo-Json -Depth 4 | Set-Content (Join-Path $sortie "mesures_ecran$Ecran.json") -Encoding UTF8
Write-Host "`nFini. Résultat dans $sortie"

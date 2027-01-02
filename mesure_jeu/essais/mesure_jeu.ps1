# Essai de mesurer_jeu.ps1 : un faux jeu en Direct3D présente des images à un rythme connu, et la mesure doit le retrouver.
param([string]$Fabrique = 'fabrique', [string]$Sortie = 'resultats')
$ErrorActionPreference = 'Stop'; $ProgressPreference = 'SilentlyContinue'; $rates = 0; New-Item -ItemType Directory -Force $Sortie | Out-Null; $Sortie = (Resolve-Path $Sortie).Path; $Fabrique = (Resolve-Path $Fabrique).Path; $S = (Resolve-Path "$PSScriptRoot\..\mesurer_jeu.ps1").Path
function Noter($ok, $t) { if (-not $ok) { $script:rates++ }; Write-Host "$(if ($ok) { '  ok   ' } else { '  RATÉ ' })$t" }
$u = [regex]::Match([IO.File]::ReadAllText($S), "VERSION = '([\d.]+)'").Groups[1].Value; $pm = "$Fabrique\PresentMon.exe"; Invoke-WebRequest "https://github.com/GameTechDev/PresentMon/releases/download/v$u/PresentMon-$u-x64.exe" -OutFile $pm; $g = Get-AuthenticodeSignature $pm
Write-Host "  PresentMon $u : $((Get-Item $pm).Length) octets, SHA-256 $((Get-FileHash $pm).Hash.ToLower()), signature $($g.Status), $($g.SignerCertificate.Subject)"
$env:PSModulePath = [Environment]::GetEnvironmentVariable('PSModulePath', 'Machine')
$mesurer = { param($quoi, $ips, $lente, $plus) $j = Start-Process "$Fabrique\fauxjeu3d.exe" -ArgumentList $ips, 30, $lente -PassThru; Start-Sleep 3; $s = (& $plus 2>&1 | ForEach-Object { "$_" }); $s | ForEach-Object { Write-Host "    $_" }; if (-not $j.HasExited) { Stop-Process $j -Force }; Start-Sleep 1 }
$d = "$Sortie\mesures"
foreach ($i in 1..3) { & $mesurer 'cent' 100 0 { & powershell.exe -NoProfile -ExecutionPolicy Bypass -File $S -Quoi 'cent' -Secondes 10 -Maintenant -Simple -Dossier $d -PresentMon $pm } }
foreach ($i in 1..3) { & $mesurer 'cent vingt' 120 100 { & powershell.exe -NoProfile -ExecutionPolicy Bypass -File $S -Quoi 'cent vingt' -Secondes 10 -Maintenant -Simple -Dossier $d -PresentMon $pm } }
Add-Type 'using System; using System.Runtime.InteropServices; public static class T { [DllImport("user32.dll")] static extern void keybd_event(byte k, byte s, uint f, UIntPtr x); public static void Taper(byte k) { keybd_event(k, 0, 0, UIntPtr.Zero); System.Threading.Thread.Sleep(60); keybd_event(k, 0, 2, UIntPtr.Zero); } }'
& $mesurer 'touche' 90 0 { $p = Start-Process powershell.exe -ArgumentList '-NoProfile', '-ExecutionPolicy', 'Bypass', '-File', "`"$S`"", '-Quoi', 'touche', '-Secondes', '8', '-Simple', '-Dossier', "`"$d`"", '-PresentMon', "`"$pm`"" -PassThru -NoNewWindow; Start-Sleep 7; [T]::Taper(0x79); if (-not $p.WaitForExit(40000)) { Stop-Process $p -Force; 'la touche n''a pas lancé la mesure' } }
$m = @(Import-Csv "$d\mesures.csv" -Delimiter ';' -Encoding UTF8); $m | Format-Table quoi, jeu, parSeconde, un, dixieme, saccades, processeurMs, carteMs, retardMs, limite, images, secondes -AutoSize | Out-String -Width 220 | Write-Host
$c = @($m | Where-Object quoi -eq 'cent'); $v = @($m | Where-Object quoi -eq 'cent vingt'); Noter ($c.Count -eq 3 -and @($c | Where-Object { [math]::Abs([double]$_.parSeconde - 100) -lt 2 -and $_.jeu -eq 'fauxjeu3d.exe' }).Count -eq 3) "100 images par seconde retrouvées : $($c.parSeconde -join ', ')"
$att = 120 * 100 / 103; Noter (@($v | Where-Object { [math]::Abs([double]$_.parSeconde - $att) -lt 3 }).Count -eq 3) ("120 images par seconde avec une image lente sur cent, attendu {0:n1} : {1}" -f $att, ($v.parSeconde -join ', ')); Noter (@($v | Where-Object { [double]$_.saccades -gt 50 }).Count -eq 3) "images lentes vues : $($v.saccades -join ', ') par minute"
Noter (@($m | Where-Object quoi -eq 'touche').Count -eq 1) 'mesure lancée par la touche F10'
Write-Host '--- tableau'; & powershell.exe -NoProfile -ExecutionPolicy Bypass -File $S -Tableau -Dossier $d
Write-Host $(if ($rates) { "$rates contrôle(s) raté(s)" } else { 'tout est bon' }); if ($rates) { exit 1 }

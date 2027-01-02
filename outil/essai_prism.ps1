# Essai sur un Windows jetable : ce que l'installation de Prism change, ce qu'il prend en mémoire, et ce qu'il gagne sur un serveur qui bride
$ErrorActionPreference = 'Continue'; $OutputEncoding = [Console]::OutputEncoding = [Text.Encoding]::UTF8
function Etat {
  $v = { param($c) @((Get-ItemProperty $c -ErrorAction SilentlyContinue).PSObject.Properties | Where-Object { $_.Name -notlike 'PS*' } | ForEach-Object { "$c $($_.Name)=$($_.Value)" }) }
  [pscustomobject]@{
    demarrage = @(& $v 'HKCU:\Software\Microsoft\Windows\CurrentVersion\Run') + @(& $v 'HKLM:\Software\Microsoft\Windows\CurrentVersion\Run')
    services = @(Get-Service | ForEach-Object Name); taches = @(Get-ScheduledTask | ForEach-Object { $_.TaskPath + $_.TaskName }); parefeu = @(Get-NetFirewallRule | ForEach-Object DisplayName)
    classes = @(Get-ChildItem 'HKCU:\Software\Classes' -ErrorAction SilentlyContinue | ForEach-Object PSChildName); logiciels = @(Get-ChildItem 'HKCU:\Software' | ForEach-Object PSChildName)
    navigateurs = @(Get-ChildItem 'HKCU:\Software\Mozilla\NativeMessagingHosts', 'HKCU:\Software\Google\Chrome\NativeMessagingHosts', 'HKCU:\Software\Microsoft\Edge\NativeMessagingHosts' -ErrorAction SilentlyContinue | ForEach-Object Name)
  }
}
function Ecart($a, $b, $mot) { foreach ($k in $a.PSObject.Properties.Name) { Compare-Object (@($a.$k) + '-') (@($b.$k) + '-') | ForEach-Object { "$mot $k : $($_.SideIndicator) $($_.InputObject)" } } }
$a = Etat
powershell.exe -NoProfile -ExecutionPolicy Bypass -File "$PSScriptRoot\installer_prism.ps1" -Dossier "$PWD\mesures" -Essai; "code $LASTEXITCODE"
Ecart $a (Etat) 'change'
$d = "$env:LOCALAPPDATA\Prism"; Get-ChildItem $d -Recurse -File | ForEach-Object { "  $($_.FullName.Replace($d, '')) $([math]::Round($_.Length / 1MB, 1)) Mo" }
$p = Start-Process "$d\prism.exe" -ArgumentList '--background' -PassThru; Start-Sleep 75
function Arbre($id) { $t = Get-CimInstance Win32_Process; $l = @($id); do { $n = $l.Count; $l = @(@($l) + @($t | Where-Object { $_.ParentProcessId -in $l } | ForEach-Object { [int]$_.ProcessId }) | Select-Object -Unique) } while ($l.Count -gt $n); Get-Process -Id $l -ErrorAction SilentlyContinue }
function Poids($nom) { $x = Arbre $p.Id; $c = ($x | Measure-Object CPU -Sum).Sum; Start-Sleep 10; $y = Arbre $p.Id; "$nom : $(@($y).Count) programmes ($((@($y) | ForEach-Object Name | Select-Object -Unique) -join ', ')), $([math]::Round(($y | Measure-Object PrivateMemorySize64 -Sum).Sum / 1MB)) Mo privés, $([math]::Round(($y | Measure-Object WorkingSet64 -Sum).Sum / 1MB)) Mo présents, processeur $([math]::Round((($y | Measure-Object CPU -Sum).Sum - $c) * 10, 2)) % d'un coeur" }
Poids 'en attente, sans fenêtre'
"connexions : $((Get-NetTCPConnection -OwningProcess @(Arbre $p.Id | ForEach-Object Id) -ErrorAction SilentlyContinue | Where-Object { $_.RemoteAddress -notin '0.0.0.0', '::', '127.0.0.1' } | ForEach-Object { "$($_.RemoteAddress):$($_.RemotePort)" } | Select-Object -Unique) -join ', ')"
"noms demandés : $((Get-DnsClientCache | ForEach-Object Entry | Select-Object -Unique) -join ', ')"
"entrées de démarrage après usage : $(@((Etat).demarrage | Where-Object { $_ -match 'prism' }).Count)"
$s = Start-Process python -ArgumentList "$PSScriptRoot\serveur.py" -PassThru -WindowStyle Hidden; Start-Sleep 4; $h = "$d\prism-native-host.exe"
foreach ($t in 'bride', 'libre') {
  $o = "$env:TEMP\simple.bin"; $c = [Diagnostics.Stopwatch]::StartNew(); curl.exe -s -o $o "http://127.0.0.1:8899/$t/essai.bin"; $x = $c.Elapsed.TotalSeconds; $taille = (Get-Item $o).Length / 1MB; "$t, une connexion : $([math]::Round($taille / $x, 1)) Mo/s ($([math]::Round($x, 1)) s)"
  foreach ($i in 1..3) { $c = [Diagnostics.Stopwatch]::StartNew(); $r = & $h add "http://127.0.0.1:8899/$t/essai$i.bin" --folder "$env:TEMP\prism_essai" --name "$t$i.bin" --wait 2>&1 | Select-Object -Last 2; $x = $c.Elapsed.TotalSeconds; $f = Get-Item "$env:TEMP\prism_essai\$t$i.bin" -ErrorAction SilentlyContinue; $meme = $f -and (Get-FileHash $f).Hash -eq (Get-FileHash $o).Hash; "$t, Prism essai $i : $([math]::Round($taille / $x, 1)) Mo/s ($([math]::Round($x, 1)) s), fichier identique : $meme ; $r" }
}
Poids 'après les téléchargements'
Stop-Process -Id $s.Id -Force; Get-Content "$env:APPDATA\Prism\logs\*" -ErrorAction SilentlyContinue | Where-Object { $_ -match 'ERROR|WARN' } | Select-Object -First 12
'désinstallation'; Arbre $p.Id | Stop-Process -Force; $un = Get-ChildItem $d -Filter '*ninst*.exe' | Select-Object -First 1; Start-Process $un.FullName -ArgumentList '/S' -Wait; Start-Sleep 8; Ecart $a (Etat) 'reste'; "dossier restant : $(Test-Path $d)"
exit 0

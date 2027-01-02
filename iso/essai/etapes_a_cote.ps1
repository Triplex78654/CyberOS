# Essai de a_cote.ps1 : un Windows d'origine reçoit CyberOS dans un fichier, démarre dessus, revient, puis enlève tout. Appelé par etapes.ps1.
function Demarrage { (& bcdedit.exe /enum /v) -join "`n" }
function Choix { [regex]::Matches((Demarrage), '(?m)^description\s+(.+)$') | ForEach-Object { $_.Groups[1].Value.Trim() } }
if ($mode -eq 'dedans') {
  # Dans CyberOS, démarré depuis le fichier
  Serie (@("=== CyberOS démarré depuis le fichier : $((Get-CimInstance Win32_OperatingSystem).Caption), disque $((Get-Partition -DriveLetter C | Get-Disk).BusType), $([math]::Round((Get-Volume C).Size / 1GB)) Go") + @(Get-Content $JOURNAL -Encoding UTF8) + @(& "$racine\installation\controle.ps1") + @("choix au démarrage : $((Choix) -join ' | ')"))
  Start-Sleep 20; & shutdown.exe /r /t 3; return
}
if ($Installer) {
  Serie "=== Windows d'origine prêt, choix au démarrage : $((Choix) -join ' | ')"; $avant = Demarrage; Set-Content "$ici\bcd_avant.txt" $avant -Encoding UTF8
  $a = New-ScheduledTaskAction -Execute powershell.exe -Argument "-NoProfile -ExecutionPolicy Bypass -WindowStyle Hidden -File $ici\etapes.ps1"; Register-ScheduledTask 'CYBEROS essai' -Action $a -Trigger (New-ScheduledTaskTrigger -AtStartup) -User SYSTEM -RunLevel Highest -Force | Out-Null
  $cd = Get-Volume | Where-Object { $_.DriveType -eq 'CD-ROM' -and $_.DriveLetter -and (Test-Path "$($_.DriveLetter):\sources\install.wim") -and -not (Test-Path "$($_.DriveLetter):\autounattend.xml") } | Select-Object -First 1; $env:CYBEROS_JETABLE = 'oui'
  foreach ($faire in $false, $true) { Serie "--- a_cote.ps1$(if ($faire) { ' -Faire' })"; $s = try { & "$racine\fabrique\a_cote.ps1" -Iso "$($cd.DriveLetter):\" -Compte Joueur -Niveau cyberos -TailleGo 50 -Faire:$faire *>&1 | ForEach-Object { "$_" } } catch { "ÉCHEC : $($_.Exception.Message)" }; Serie @($s) }
  Serie "choix au démarrage : $((Choix) -join ' | ') ; fichier : $([math]::Round((Get-Item C:\CyberOS\CyberOS.vhdx -ErrorAction SilentlyContinue).Length / 1GB, 1)) Go"; & shutdown.exe /r /t 5; return
}
# Retour sur le Windows d'origine, au démarrage
Start-Sleep 60; Serie "=== Retour sur le Windows d'origine ; fichier : $([math]::Round((Get-Item C:\CyberOS\CyberOS.vhdx).Length / 1GB, 1)) Go"
$s = try { & "$racine\fabrique\a_cote.ps1" -Enlever *>&1 | ForEach-Object { "$_" } } catch { "ÉCHEC : $($_.Exception.Message)" }; Serie @($s)
$net = { param($x) ($x -replace '\s+', ' ').Trim() }; $b = (& $net (Get-Content "$ici\bcd_avant.txt" -Raw -Encoding UTF8)) -eq (& $net (Demarrage)); Serie "$(if ($b) { '  ok   ' } else { '  RATÉ ' })démarrage identique à celui d'avant"; if (-not $b) { Serie (@('--- avant') + @((Get-Content "$ici\bcd_avant.txt" -Encoding UTF8)) + @('--- après') + @((Demarrage) -split "`n")) }
Serie "$(if (-not (Test-Path C:\CyberOS\CyberOS.vhdx)) { '  ok   ' } else { '  RATÉ ' })fichier effacé"; Serie 'FIN'; Start-Sleep 3; & shutdown.exe /s /t 3

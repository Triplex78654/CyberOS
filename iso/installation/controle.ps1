# Contrôle après installation : tout ce que la recette promet est-il vraiment en place, et la sécurité est-elle intacte ?
#   controle.ps1          à lancer dans la session, en administrateur. Ne change rien.
. "$PSScriptRoot\commun.ps1"
$niveau = Niveau; $rang = $RANG[$niveau]; $b = [System.Collections.Generic.List[string]]::new(); function Noter($ok, $t) { $b.Add("$(if ($ok) { '  ok   ' } else { '  RATÉ ' })$t") }
if ($rang) {
  foreach ($q in @(@('machine', 'réglages du PC'), @('session', 'réglages de la session'))) { $l = @($RECETTE.($q[0]) | Where-Object niveau -le $rang); $m = @($l | Where-Object { -not (Bonne $_) }); Noter (-not $m.Count) "$($q[1]) : $($l.Count - $m.Count) sur $($l.Count) $(($m | ForEach-Object { $_.nom }) -join ', ')" }
  $e = @{}; $RECETTE.applis.retirer | ForEach-Object { $e[$_] = 1 }; $x = @(Get-AppxPackage -AllUsers | Where-Object { $e[$_.Name] } | ForEach-Object Name | Sort-Object -Unique); Noter (-not $x.Count) "applis à enlever encore là : $($x.Count) $($x -join ', ')"
  $x = @($RECETTE.services | Where-Object { $_.niveau -le $rang -and $_.demarrage -eq 4 } | Where-Object { (Get-Service $_.nom -ErrorAction SilentlyContinue).Status -eq 'Running' } | ForEach-Object nom); Noter (-not $x.Count) "services à couper encore en marche : $($x.Count) $($x -join ', ')"
}
if (Test-Path (Join-Path (Split-Path $PSScriptRoot) 'jeu\cyberos_jeu.exe')) { Noter ([bool](Get-Process cyberos_jeu -ErrorAction SilentlyContinue)) 'mode jeu en marche'; Noter (Test-Path (Join-Path (Split-Path $PSScriptRoot) 'jeu\cyberos_lanceur.exe')) 'recherche de CyberOS en place' }
$w = (& icacls.exe (Split-Path $PSScriptRoot)) -join ' '; if ($rang) { Noter ($w -notmatch '(Users|Utilisateurs)[^:]*:[^ ]*\((M|F|W)\)') 'dossier CyberOS protégé contre les modifications' }
$p = Get-MpComputerStatus; Noter $p.RealTimeProtectionEnabled 'Defender protège en temps réel'
Noter (@(Get-NetFirewallProfile | Where-Object { "$($_.Enabled)" -ne 'True' }).Count -eq 0) 'pare-feu actif partout'
Noter ((Get-ItemProperty 'HKLM:\SOFTWARE\Microsoft\Windows\CurrentVersion\Policies\System').EnableLUA -eq 1) 'contrôle de compte actif'
$d = Get-CimInstance -Namespace root\Microsoft\Windows\DeviceGuard -ClassName Win32_DeviceGuard -ErrorAction SilentlyContinue
$sb = try { Confirm-SecureBootUEFI } catch { $false }; $b.Add("  info démarrage sécurisé : $sb ; TPM : $((Get-Tpm -ErrorAction SilentlyContinue).TpmPresent) ; isolation (VBS) : $($d.VirtualizationBasedSecurityStatus) ; intégrité de la mémoire : $($d.SecurityServicesRunning -contains 2)")
$sc = (Get-ItemProperty 'HKLM:\SOFTWARE\Microsoft\Windows\CurrentVersion\Explorer' -ErrorAction SilentlyContinue).SmartScreenEnabled; Noter ($sc -ne 'Off') "SmartScreen non coupé ($sc)"
$b.Add("  info Contrôle intelligent des applications : $($p.SmartAppControlState)")
$u = try { $s = (New-Object -ComObject Microsoft.Update.Session).CreateUpdateSearcher(); "répond, $($s.Search('IsInstalled=0').Updates.Count) mise(s) à jour proposée(s)" } catch { "échec : $($_.Exception.Message)" }; Noter ($u -like 'répond*') "Windows Update $u"
foreach ($a in 'Microsoft.WindowsStore', 'Microsoft.SecHealthUI') { Noter ([bool](Get-AppxPackage -AllUsers $a)) "$a présent" }
$b.Add("  info Xbox : $([bool](Get-AppxPackage -AllUsers Microsoft.GamingApp)) ; applis : $(@(Get-AppxPackage -AllUsers | Where-Object { -not $_.IsFramework } | ForEach-Object Name | Sort-Object -Unique).Count) ; tâches actives : $(@(Get-ScheduledTask | Where-Object State -ne 'Disabled').Count)")
$b

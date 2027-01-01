<# CYBEROS, vérifier le PC : ce qui peut freiner les jeux, et les protections que les anti-triche demandent.
   Lecture seule : ce script ne change rien, n'envoie rien et n'a pas besoin des droits d'administrateur.

   .\verifier.ps1                              montre le résultat
   .\verifier.ps1 -Fichier verification.json   garde aussi le résultat dans un fichier #>
[CmdletBinding()] param([string]$Fichier)
$ErrorActionPreference = 'SilentlyContinue'
$lignes = New-Object System.Collections.Generic.List[object]
function Noter($partie, $sujet, $etat, $vu, $conseil = '') { $lignes.Add([pscustomobject]@{ partie = $partie; sujet = $sujet; etat = $etat; vu = $vu; conseil = $conseil }) }
function Valeur($cle, $nom) { try { Get-ItemPropertyValue -LiteralPath $cle -Name $nom -ErrorAction Stop } catch { $null } }

# --- mémoire : la vitesse réglée, et celle que la référence de la barrette annonce
$VITESSES = 2400, 2666, 2800, 2933, 3000, 3200, 3333, 3400, 3466, 3600, 3733, 3800, 3866, 4000, 4133, 4266, 4400, 4600, 4800, 5000, 5200, 5600, 6000, 6200, 6400, 6600, 6800, 7000, 7200, 7600, 7800, 8000, 8200, 8400
function Annoncee([string]$ref) {
  if ($ref -match '^(?:KF|HX)[45](\d\d)C' -or $ref -match '^BL\d+G(\d\d)C') { $v = 100 * [int]$Matches[1]; if ($v -in $VITESSES) { return $v } }      # Kingston et Crucial abrègent : 36 pour 3600
  foreach ($m in [regex]::Matches($ref, '(?<!\d)\d{4}(?!\d)')) { if ([int]$m.Value -in $VITESSES) { return [int]$m.Value } }
}
$barrettes = @(Get-CimInstance Win32_PhysicalMemory)
if ($barrettes.Count) {
  $reglee = [int]($barrettes | ForEach-Object { $_.ConfiguredClockSpeed } | Where-Object { $_ } | Measure-Object -Minimum).Minimum
  $annonce = [int]($barrettes | ForEach-Object { Annoncee "$($_.PartNumber)".Trim() } | Where-Object { $_ } | Measure-Object -Minimum).Minimum
  $vu = "$([math]::Round(($barrettes | Measure-Object Capacity -Sum).Sum / 1GB)) Go, $($barrettes.Count) barrette(s)"
  if (-not $reglee) { Noter 'Jeux' 'Mémoire' 'inconnu' "$vu, vitesse non donnée" }
  elseif ($annonce -and $reglee -lt $annonce - 50) { Noter 'Jeux' 'Mémoire' 'à voir' "$vu, réglées à $reglee alors que leur référence annonce $annonce" 'Dans le BIOS, active le profil XMP (DOCP chez Asus, EXPO en DDR5).' }
  elseif ($annonce) { Noter 'Jeux' 'Mémoire' 'bien' "$vu, à leur vitesse : $reglee" }
  else { Noter 'Jeux' 'Mémoire' 'inconnu' "$vu, réglées à $reglee" 'Compare avec la vitesse écrite sur la boîte. Si elle est plus haute, active le profil XMP dans le BIOS.' }
  if ($barrettes.Count -eq 1) { Noter 'Jeux' 'Double canal' 'à voir' 'une seule barrette' 'Deux barrettes identiques travaillent ensemble, et ça aide les jeux.' }
} else { Noter 'Jeux' 'Mémoire' 'inconnu' 'Windows ne donne pas le détail' }

# --- carte graphique : pilote, et accès direct à toute sa mémoire (Resizable BAR, « SAM » chez AMD)
foreach ($g in @(Get-CimInstance Win32_VideoController | Where-Object { $_.PNPDeviceID -like 'PCI\*' })) {
  Noter 'Jeux' 'Carte graphique' 'info' "$($g.Name), pilote $($g.DriverVersion) du $(if ($g.DriverDate) { $g.DriverDate.ToString('dd/MM/yyyy') })"
  $plage = (Get-CimInstance Win32_PnPEntity -Filter "DeviceID='$($g.PNPDeviceID -replace '\\', '\\')'" | Get-CimAssociatedInstance -ResultClassName Win32_DeviceMemoryAddress | ForEach-Object { ([uint64]$_.EndingAddress - [uint64]$_.StartingAddress + 1) / 1MB } | Measure-Object -Maximum).Maximum
  if (-not $plage) { Noter 'Jeux' 'Resizable BAR' 'inconnu' 'Windows ne donne pas le détail' }
  elseif ($plage -ge 1024) { Noter 'Jeux' 'Resizable BAR' 'bien' "actif, $([math]::Round($plage / 1024)) Go visibles" }
  else { Noter 'Jeux' 'Resizable BAR' 'à voir' "coupé, $([math]::Round($plage)) Mo visibles" 'Dans le BIOS : Above 4G Decoding et Resizable BAR. Le gain est petit et dépend du jeu : compare avant et après.' }
  if ($g.Name -match 'Radeon.*RX') { Noter 'Jeux' 'Anti-Lag 2' 'info' 'ne se lit pas depuis Windows' 'Dans CS2 : Paramètres, Vidéo avancée, active AMD Radeon Anti-Lag 2.' }
  if ($g.Name -match 'GeForce') { Noter 'Jeux' 'Reflex' 'info' 'ne se lit pas depuis Windows' 'Dans CS2 : Paramètres, Vidéo avancée, active NVIDIA Reflex.' }
}

# --- écrans : la fréquence choisie, et la plus haute possible à cette taille
Add-Type @'
using System; using System.Collections.Generic; using System.Runtime.InteropServices;
public static class CyberosEcrans {
  [StructLayout(LayoutKind.Sequential, CharSet=CharSet.Unicode)] public struct MODE { [MarshalAs(UnmanagedType.ByValTStr, SizeConst=32)] public string a; public short b, c, taille, d; public int e, f, g, h, i; public short j, k, l, m, n; [MarshalAs(UnmanagedType.ByValTStr, SizeConst=32)] public string o; public short p; public int bits, largeur, hauteur, q, hz, r, s, t, u, v, w, x, y; }
  [StructLayout(LayoutKind.Sequential, CharSet=CharSet.Unicode)] public struct APPAREIL { public int taille; [MarshalAs(UnmanagedType.ByValTStr, SizeConst=32)] public string nom; [MarshalAs(UnmanagedType.ByValTStr, SizeConst=128)] public string texte; public int etat; [MarshalAs(UnmanagedType.ByValTStr, SizeConst=128)] public string id; [MarshalAs(UnmanagedType.ByValTStr, SizeConst=128)] public string cle; }
  [DllImport("user32.dll", CharSet=CharSet.Unicode)] static extern bool EnumDisplayDevices(string n, uint i, ref APPAREIL a, uint f);
  [DllImport("user32.dll", CharSet=CharSet.Unicode)] static extern bool EnumDisplaySettings(string n, int i, ref MODE m);
  public static List<int[]> Lire() {
    var r = new List<int[]>();
    for (uint i = 0; i < 32; i++) {
      var a = new APPAREIL(); a.taille = Marshal.SizeOf(typeof(APPAREIL)); if (!EnumDisplayDevices(null, i, ref a, 0)) break; if ((a.etat & 1) == 0) continue;
      var m = new MODE(); m.taille = (short)Marshal.SizeOf(typeof(MODE)); if (!EnumDisplaySettings(a.nom, -1, ref m)) continue;
      int l = m.largeur, h = m.hauteur, hz = m.hz, max = m.hz; for (int k = 0; EnumDisplaySettings(a.nom, k, ref m); k++) if (m.largeur == l && m.hauteur == h && m.hz > max) max = m.hz;
      r.Add(new int[] { l, h, hz, max });
    }
    return r;
  }
}
'@
$n = 0; foreach ($e in [CyberosEcrans]::Lire()) { $n++; if ($e[3] -gt $e[2] + 2) { Noter 'Jeux' "Écran $n" 'à voir' "$($e[0]) x $($e[1]) à $($e[2]) Hz, alors qu'il peut monter à $($e[3]) Hz" 'Paramètres, Système, Affichage, Affichage avancé.' } else { Noter 'Jeux' "Écran $n" 'bien' "$($e[0]) x $($e[1]) à $($e[2]) Hz, son maximum à cette taille" } }

# --- réglages de Windows pour les jeux
if ((Valeur 'HKCU:\Software\Microsoft\GameBar' 'AutoGameModeEnabled') -eq 0) { Noter 'Jeux' 'Mode Jeu' 'à voir' 'coupé' 'Paramètres, Jeux, Mode Jeu.' } else { Noter 'Jeux' 'Mode Jeu' 'bien' 'actif' }
if ("$(Valeur 'HKCU:\Software\Microsoft\DirectX\UserGpuPreferences' 'DirectXUserGlobalSettings')" -match 'SwapEffectUpgradeEnable=1') { Noter 'Jeux' 'Jeux fenêtrés' 'bien' 'optimisations actives' } else { Noter 'Jeux' 'Jeux fenêtrés' 'à voir' 'optimisations pas activées' 'Paramètres, Système, Affichage, Graphismes : active « Optimisations pour les jeux fenêtrés ». Moins de délai dans les jeux DirectX 10 et 11 en fenêtre.' }
$hags = Valeur 'HKLM:\SYSTEM\CurrentControlSet\Control\GraphicsDrivers' 'HwSchMode'; Noter 'Jeux' 'Planification par la carte' 'info' $(if ($hags -eq 2) { 'active' } elseif ($hags) { 'coupée' } else { 'réglage de Windows' })
$plan = (powercfg.exe /getactivescheme) -join ' '; if ($plan -match '([0-9a-f]{8}-[0-9a-f-]{27})\s*\((.+)\)') { $id = $Matches[1]; $nom = $Matches[2]; if ($id -like 'a1841308*') { Noter 'Jeux' 'Alimentation' 'à voir' $nom 'Ce plan bride le processeur : prends « Utilisation normale ».' } else { Noter 'Jeux' 'Alimentation' 'info' $nom } }
$d = Get-CimInstance Win32_LogicalDisk -Filter "DeviceID='$env:SystemDrive'"; if ($d.Size) { $libre = [math]::Round($d.FreeSpace / 1GB); $part = 100 * $d.FreeSpace / $d.Size; if ($part -lt 10) { Noter 'Jeux' 'Disque de Windows' 'à voir' "$libre Go libres, $([math]::Round($part)) %" 'Un disque presque plein ralentit : libère de la place.' } else { Noter 'Jeux' 'Disque de Windows' 'bien' "$libre Go libres, $([math]::Round($part)) %" } }

# --- protections que les anti-triche demandent (Vanguard, FACEIT, tournois Fortnite)
$sb = Valeur 'HKLM:\SYSTEM\CurrentControlSet\Control\SecureBoot\State' 'UEFISecureBootEnabled'; if ($sb -eq 1) { Noter 'Anti-triche' 'Démarrage sécurisé' 'bien' 'actif' } else { Noter 'Anti-triche' 'Démarrage sécurisé' 'à voir' 'coupé ou absent' 'Dans le BIOS : Secure Boot. Certains jeux refusent de démarrer sans lui. Note ta clé BitLocker avant.' }
$tpm = @(Get-PnpDevice -Class SecurityDevices -Status OK | Where-Object FriendlyName -match '2\.0'); if ($tpm.Count) { Noter 'Anti-triche' 'TPM 2.0' 'bien' 'présent' } else { Noter 'Anti-triche' 'TPM 2.0' 'à voir' 'pas trouvé' 'Dans le BIOS : fTPM (AMD) ou PTT (Intel).' }
$dg = Get-CimInstance -Namespace root\Microsoft\Windows\DeviceGuard -ClassName Win32_DeviceGuard
if ($dg) {
  $vbs = $dg.VirtualizationBasedSecurityStatus -eq 2; $hvci = $dg.SecurityServicesRunning -contains 2
  Noter 'Anti-triche' 'Isolation du noyau' $(if ($hvci) { 'bien' } else { 'info' }) $(if ($hvci) { 'active, avec l''intégrité de la mémoire' } elseif ($vbs) { 'active, sans l''intégrité de la mémoire' } else { 'coupée' }) $(if ($hvci) { 'Laisse-la : la couper fait gagner peu, et FACEIT peut la demander.' } else { 'Sécurité Windows, Sécurité de l''appareil. Elle protège, et FACEIT peut la demander.' })
  if ($dg.AvailableSecurityProperties -contains 3) { Noter 'Anti-triche' 'IOMMU' 'bien' 'disponible' } else { Noter 'Anti-triche' 'IOMMU' 'à voir' 'pas trouvé' 'Dans le BIOS : IOMMU (AMD) ou VT-d (Intel).' }
}
$mp = Get-MpComputerStatus; if ($mp) { if ($mp.RealTimeProtectionEnabled) { Noter 'Anti-triche' 'Defender' 'bien' 'protection en temps réel active' } else { Noter 'Anti-triche' 'Defender' 'info' 'protection en temps réel coupée' 'Normal si tu as un autre antivirus.' } }

# --- services que des serveurs de jeu (RP, Minecraft) regardent pendant un contrôle de PC : coupés, ils peuvent passer pour une façon de cacher quelque chose
$coupes = @(foreach ($s in 'PcaSvc', 'DPS', 'SysMain', 'DiagTrack', 'EventLog', 'bam', 'DusmSvc', 'Schedule') { if ((Valeur "HKLM:\SYSTEM\CurrentControlSet\Services\$s" 'Start') -eq 4) { $s } })
if ($coupes.Count) { Noter 'Anti-triche' 'Contrôles de PC' 'à voir' "services coupés : $($coupes -join ', ')" 'Des serveurs de jeu les vérifient pendant un partage d''écran. Seulement utile si tu joues sur un serveur qui fait ces contrôles.' } else { Noter 'Anti-triche' 'Contrôles de PC' 'bien' 'les services que des serveurs vérifient ne sont pas coupés' }

# --- résultat
$COULEUR = @{ 'bien' = 'Green'; 'à voir' = 'Yellow'; 'inconnu' = 'DarkGray'; 'info' = 'Gray' }
Write-Host "`nCYBEROS, vérification du PC. Rien n'a été modifié."
$w = Get-CimInstance Win32_OperatingSystem; Write-Host "$($w.Caption), version $(Valeur 'HKLM:\SOFTWARE\Microsoft\Windows NT\CurrentVersion' 'DisplayVersion'), $("$((Get-CimInstance Win32_Processor | Select-Object -First 1).Name)".Trim())"
foreach ($p in 'Jeux', 'Anti-triche') { Write-Host "`n$p"; foreach ($l in $lignes | Where-Object partie -eq $p) { Write-Host ('  {0,-8} {1,-27} {2}' -f $l.etat, $l.sujet, $l.vu) -ForegroundColor $COULEUR[$l.etat]; if ($l.conseil) { Write-Host (' ' * 12 + $l.conseil) } } }
$avoir = @($lignes | Where-Object etat -eq 'à voir').Count; Write-Host "`n$(if ($avoir) { "$avoir point(s) à voir." } else { 'Rien à signaler.' })"
if ($Fichier) { $lignes | ConvertTo-Json -Depth 3 | Set-Content -LiteralPath $Fichier -Encoding UTF8; Write-Host "Résultat gardé dans $Fichier" }

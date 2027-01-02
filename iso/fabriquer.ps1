<# CyberOS : fabrique TON ISO à partir de l'ISO officielle de Windows 11. Aucun droit d'administrateur, aucun téléchargement.

   .\fabriquer.ps1 -Iso C:\Users\toi\Downloads\Win11_26H2_French_x64.iso -Compte Alex
   .\fabriquer.ps1 -Iso ... -Compte Alex -Niveau maximum       va plus loin, mais enlève la recherche de Windows, l'impression et l'index
   .\fabriquer.ps1 -Iso ... -SansCompte                         laisse Windows te demander ton compte Microsoft

   L'ISO officielle n'est jamais modifiée : ses fichiers sont repris tels quels, signés par Microsoft. On ajoute seulement
   un fichier de réponses et un dossier CYBEROS. Le disque où installer Windows t'est toujours demandé : rien ne s'efface tout seul.
   L'ISO obtenue contient Windows : elle est pour toi, ne la partage pas. Ce script, lui, se partage librement. #>
[CmdletBinding()] param([string]$Iso, [string]$Sortie = 'CyberOS.iso', [ValidateSet('origine', 'cyberos', 'maximum')][string]$Niveau = 'cyberos', [string]$Compte, [switch]$SansCompte, [string]$Langue, [string]$Preparer, [switch]$MachineJetable)
$ErrorActionPreference = 'Stop'; $ici = $PSScriptRoot
$CLAVIERS = @{ 'fr-FR' = '040c:0000040c'; 'fr-BE' = '080c:0000080c'; 'fr-CH' = '100c:0000100c'; 'fr-CA' = '0c0c:00001009'; 'en-US' = '0409:00000409'; 'en-GB' = '0809:00000809'; 'de-DE' = '0407:00000407'; 'es-ES' = '0c0a:0000040a'; 'it-IT' = '0410:00000410' }
$HEURES = @{ 'fr-FR' = 'Romance Standard Time'; 'fr-BE' = 'Romance Standard Time'; 'es-ES' = 'Romance Standard Time'; 'fr-CH' = 'W. Europe Standard Time'; 'de-DE' = 'W. Europe Standard Time'; 'it-IT' = 'W. Europe Standard Time'; 'en-GB' = 'GMT Standard Time' }

function Ajouts([string]$vers) {
  # Ce que l'ISO gagne : autounattend.xml, et un dossier que Windows copie dans C:\CYBEROS pendant l'installation
  $cible = Join-Path $vers '$OEM$/$1/CYBEROS/installation'; New-Item -ItemType Directory -Force $cible | Out-Null
  Copy-Item (Join-Path $ici 'installation/*') $cible -Recurse -Force; Set-Content (Join-Path $cible 'niveau.txt') $Niveau -Encoding ascii
  $m = @((Join-Path $ici '../mesure_jeu'), (Join-Path $ici 'mesure')) | Where-Object { Test-Path (Join-Path $_ 'mesurer_jeu.ps1') } | Select-Object -First 1; if ($m) { $q = Join-Path $vers '$OEM$/$1/CYBEROS/mesure'; New-Item -ItemType Directory -Force $q | Out-Null; Get-ChildItem $m -File | Copy-Item -Destination $q }
  $x = [IO.File]::ReadAllText((Join-Path $ici 'autounattend.xml')); $e = [Security.SecurityElement]
  $disque = ''; $session = ''; $comptes = ''; $apres = 'powershell.exe -NoProfile -ExecutionPolicy Bypass -WindowStyle Hidden -File C:\CYBEROS\installation\session.ps1'
  if ($MachineJetable) {
    # Essais seulement : efface le premier disque sans rien demander. Refusé partout ailleurs que dans une machine virtuelle marquée pour ça
    if ($env:CYBEROS_JETABLE -ne 'oui') { throw 'Option réservée aux machines jetables des essais.' }
    $disque = [IO.File]::ReadAllText((Join-Path $ici 'essai/disque.xml')); $script:Compte = 'Joueur'; $session = '<AutoLogon><Username>Joueur</Username><Enabled>true</Enabled><LogonCount>99</LogonCount><Password><Value>Essai-2027</Value><PlainText>true</PlainText></Password></AutoLogon>'
    $d = Join-Path $vers '$OEM$/$1/CYBEROS/essai'; New-Item -ItemType Directory -Force $d | Out-Null; Copy-Item (Join-Path $ici 'essai/*') $d -Recurse -Force; Copy-Item (Join-Path $ici 'outils/releve.exe') $d
    if ($env:CYBEROS_RAPIDE -eq 'oui') { Set-Content (Join-Path $d 'rapide.txt') 'oui' -Encoding ascii }
    if ($env:CYBEROS_ESSAI) { Set-Content (Join-Path $d 'mode.txt') $env:CYBEROS_ESSAI -Encoding ascii; $q = Join-Path $vers '$OEM$/$1/CYBEROS/fabrique'; New-Item -ItemType Directory -Force $q | Out-Null; foreach ($n in 'a_cote.ps1', 'fabriquer.ps1', 'autounattend.xml', 'installation', 'essai', 'outils') { Copy-Item (Join-Path $ici $n) $q -Recurse -Force } }
  }
  if ($Compte -and -not $SansCompte) {
    if ($Compte -notmatch '^[\p{L}\p{N} _-]{1,20}$') { throw "Nom de compte refusé par Windows : $Compte" }
    $comptes = "<UserAccounts><LocalAccounts><LocalAccount wcm:action=`"add`"><Name>$($e::Escape($Compte))</Name><DisplayName>$($e::Escape($Compte))</DisplayName><Group>Administrators</Group><Password><Value>$(if ($MachineJetable) { 'Essai-2027' })</Value><PlainText>true</PlainText></Password></LocalAccount></LocalAccounts></UserAccounts>"
  }
  $commandes = @($apres); if ($MachineJetable) { $commandes += 'powershell.exe -NoProfile -ExecutionPolicy Bypass -File C:\CYBEROS\essai\etapes.ps1 -Installer' }
  $n = 0; $liste = ($commandes | ForEach-Object { $n++; "<SynchronousCommand wcm:action=`"add`"><Order>$n</Order><CommandLine>$($e::Escape($_))</CommandLine></SynchronousCommand>" }) -join ''
  $r = [ordered]@{ '{{LANGUE}}' = $Langue; '{{CLAVIER}}' = $CLAVIERS[$Langue]; '{{HEURE}}' = $(if ($HEURES[$Langue]) { $HEURES[$Langue] } else { 'Romance Standard Time' }); '{{DISQUE}}' = $disque; '{{COMPTES}}' = $comptes; '{{SESSION}}' = $session; '{{COMMANDES}}' = $liste; '{{SANSNUAGE}}' = $(if ($comptes) { '<HideOnlineAccountScreens>true</HideOnlineAccountScreens><HideWirelessSetupInOOBE>true</HideWirelessSetupInOOBE>' }) }
  foreach ($k in $r.Keys) { $x = $x.Replace($k, [string]$r[$k]) }
  [void][xml]$x; [IO.File]::WriteAllText((Join-Path $vers 'autounattend.xml'), $x, (New-Object Text.UTF8Encoding $false))
}

if ($Preparer) { if (-not $Langue) { $Langue = 'fr-FR' }; New-Item -ItemType Directory -Force $Preparer | Out-Null; Ajouts (Resolve-Path $Preparer).Path; Write-Host "Ajouts prêts dans $Preparer (niveau $Niveau)"; return }

if (-not $Iso) { throw 'Indique ton ISO officielle : -Iso chemin. Elle se télécharge sur https://www.microsoft.com/software-download/windows11' }
if (-not $Compte -and -not $SansCompte) { $Compte = Read-Host 'Nom de ton compte sur CyberOS' }
$Iso = (Resolve-Path $Iso).Path; $Sortie = $ExecutionContext.SessionState.Path.GetUnresolvedProviderPathFromPSPath($Sortie)
Write-Host '1. Contrôle de l''ISO officielle'; $image = Mount-DiskImage $Iso -PassThru; try {
  $l = ($image | Get-Volume).DriveLetter + ':\'
  foreach ($f in 'setup.exe', 'sources\setup.exe', 'efi\boot\bootx64.efi') { $s = Get-AuthenticodeSignature (Join-Path $l $f); if ($s.Status -ne 'Valid' -or $s.SignerCertificate.Subject -notmatch 'O=Microsoft Corporation') { throw "Cette ISO n'est pas celle de Microsoft : $f n'est pas signé correctement ($($s.Status))." } }
  if (Test-Path (Join-Path $l 'autounattend.xml')) { throw 'Cette ISO contient déjà un fichier de réponses : prends l''ISO officielle, sans modification.' }
  if (-not (Test-Path (Join-Path $l 'sources\install.wim')) -and -not (Test-Path (Join-Path $l 'sources\install.esd'))) { throw 'Ce n''est pas une ISO d''installation de Windows.' }
  if (-not $Langue) { $ini = Join-Path $l 'sources\lang.ini'; $Langue = if (Test-Path $ini) { [regex]::Match([IO.File]::ReadAllText($ini), '(?im)^\s*([a-z]{2}-[a-z]{2})\s*=').Groups[1].Value } else { 'fr-FR' } }; $Langue = [Globalization.CultureInfo]::GetCultureInfo($Langue).Name
  if (-not $CLAVIERS[$Langue]) { throw "Langue pas encore prévue : $Langue" }; Write-Host "   ISO officielle, signée Microsoft, langue $Langue"
  Write-Host "2. Ajout de CyberOS, niveau $Niveau"; $t = Join-Path ([IO.Path]::GetTempPath()) "cyberos_$([guid]::NewGuid().ToString('N'))"; Ajouts $t
  Write-Host '3. Écriture de l''ISO (quelques minutes)'
  . (Join-Path $ici 'outils\ecrire_iso.ps1')
  Ecrire-Iso -Dossiers $l, "$t\" -AmorceBios (Join-Path $l 'boot\etfsboot.com') -AmorceUefi (Join-Path $l 'efi\microsoft\boot\efisys.bin') -Sortie $Sortie -Nom 'CYBEROS'
  Remove-Item $t -Recurse -Force
} finally { Dismount-DiskImage $Iso | Out-Null }
Write-Host "Prêt : $Sortie ($([math]::Round((Get-Item $Sortie).Length / 1GB, 2)) Go). Pour toi seulement : cette ISO contient Windows."

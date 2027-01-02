<# Essayer CyberOS sur ton vrai PC SANS toucher à ton Windows : CyberOS tient dans un seul fichier, et un choix apparaît au démarrage.
   C'est la vraie machine, avec la vraie carte graphique : on peut y mesurer les jeux, puis comparer avec ton Windows.

   .\a_cote.ps1 -Iso D:\officielle.iso -Compte Alex          montre ce qui va se passer, sans rien changer
   .\a_cote.ps1 -Iso D:\officielle.iso -Compte Alex -Faire   le fait (administrateur)
   .\a_cote.ps1 -Enlever                                     efface tout et remet le démarrage d'avant (administrateur)

   CyberOS finit de s'installer au premier redémarrage, puis ton Windows redevient celui qui démarre tout seul.
   Aucune partition n'est créée, réduite ou effacée. -Iso accepte aussi le lecteur d'une ISO déjà ouverte ou d'une clé (E:\). #>
[CmdletBinding()] param([string]$Iso, [string]$Compte, [ValidateSet('origine', 'cyberos', 'maximum')][string]$Niveau = 'cyberos', [string]$Dossier = "$env:SystemDrive\CyberOS", [int]$TailleGo = 100, [string]$Edition, [switch]$Faire, [switch]$Enlever)
$ErrorActionPreference = 'Stop'; $ici = $PSScriptRoot; $fichier = Join-Path $Dossier 'CyberOS.vhdx'; $memo = Join-Path $Dossier 'avant.json'; $HIBER = 'HKLM:\SYSTEM\CurrentControlSet\Control\Session Manager\Power'
$admin = ([Security.Principal.WindowsPrincipal][Security.Principal.WindowsIdentity]::GetCurrent()).IsInRole([Security.Principal.WindowsBuiltInRole]::Administrator)
function Lancer($exe, [string[]]$a) { $s = & $exe @a 2>&1 | ForEach-Object { "$_" }; if ($LASTEXITCODE) { throw "$exe $($a -join ' ') : code $LASTEXITCODE`n$($s -join "`n")" }; $s }
function Champ($qui, $nom) { [regex]::Match((Lancer bcdedit.exe @('/enum', $qui, '/v')) -join "`n", "(?m)^$nom\s+(\{[0-9a-f-]{36}\}|\d+)").Groups[1].Value }
# Remet le démarrage exactement comme noté avant : par défaut, délai, reprise, et plus aucune trace de l'entrée ajoutée
function Remettre($m) {
  & bcdedit.exe /default $m.defaut | Out-Null; & bcdedit.exe /timeout $m.delai | Out-Null; if ($m.reprise) { & bcdedit.exe /set '{bootmgr}' resumeobject $m.reprise | Out-Null }
  if ($m.entree) { $x = try { Champ $m.entree 'resumeobject' } catch { $null }; & bcdedit.exe /delete $m.entree /cleanup | Out-Null; if ($x -and $x -ne $m.reprise) { & bcdedit.exe /delete $x /f 2>$null | Out-Null } }
  if ($null -ne $m.demarrageRapide) { Set-ItemProperty $HIBER HiberbootEnabled ([int]$m.demarrageRapide) -Type DWord }
}

if ($Enlever) {
  if (-not $admin) { throw 'Ouvre PowerShell en administrateur.' }; if (-not (Test-Path $memo)) { throw "Rien à enlever : $memo n'existe pas." }
  $m = Get-Content $memo -Raw -Encoding UTF8 | ConvertFrom-Json; if ($env:SystemDrive -ne $m.lecteur -or -not (Test-Path $fichier)) { throw 'Démarre d''abord sur ton Windows habituel.' }
  Remettre $m
  Dismount-DiskImage $fichier -ErrorAction SilentlyContinue | Out-Null; Remove-Item $fichier -Force; Remove-Item $memo -Force; Write-Host 'CyberOS est enlevé. Ton démarrage est comme avant.'; return
}

# 1. Contrôles, sans rien changer
if (-not $Iso) { throw 'Indique l''ISO officielle de Windows 11 : -Iso chemin' }; $Iso = (Resolve-Path $Iso).Path; $ouverte = Test-Path (Join-Path $Iso 'sources\boot.wim'); $pb = @()
$libre = [math]::Floor((Get-PSDrive ($Dossier.Substring(0, 1))).Free / 1GB); if ($libre -lt $TailleGo + 30) { $pb += "il faut $($TailleGo + 30) Go libres, il y en a $libre" }
if (-not (Test-Path 'HKLM:\SYSTEM\CurrentControlSet\Control\SecureBoot\State')) { $pb += 'ce PC ne démarre pas en UEFI' }
$bl = try { (New-Object -ComObject Shell.Application).NameSpace("$($Dossier.Substring(0, 2))\").Self.ExtendedProperty('System.Volume.BitLockerProtection') } catch { $null }; if ($bl -in 1, 3, 5) { $pb += 'le disque est chiffré par BitLocker : Windows ne sait pas démarrer un fichier posé sur un disque chiffré. Choisis un autre disque interne avec -Dossier D:\CyberOS, ou installe depuis une clé' }
if (Test-Path $fichier) { $pb += "$fichier existe déjà : enlève-le d'abord avec -Enlever" }
Write-Host "CyberOS à côté de ton Windows`n  fichier : $fichier, $TailleGo Go au plus ($libre Go libres)`n  au démarrage : un choix pendant 8 secondes, puis ton Windows habituel`n  démarrage rapide de ton Windows : coupé, pour que les deux systèmes ne se gênent pas`n  pour tout enlever : .\a_cote.ps1 -Enlever"
if ($pb) { $pb | ForEach-Object { Write-Host "  PROBLÈME : $_" -ForegroundColor Yellow }; if ($Faire) { throw 'Arrêt avant tout changement.' }; return }
if (-not $Faire) { Write-Host "`nRien n'a été changé. Ajoute -Faire pour le faire."; return }
if (-not $admin) { throw 'Ouvre PowerShell en administrateur.' }; if (-not $Compte) { $Compte = Read-Host 'Nom de ton compte sur CyberOS' }

# 2. État d'avant, noté avant le moindre changement
New-Item -ItemType Directory -Force $Dossier | Out-Null; $avant = [ordered]@{ date = (Get-Date -Format s); lecteur = $env:SystemDrive; defaut = (Champ '{bootmgr}' 'default'); delai = [int](Champ '{bootmgr}' 'timeout'); reprise = (Champ '{bootmgr}' 'resumeobject'); demarrageRapide = (Get-ItemProperty $HIBER -ErrorAction SilentlyContinue).HiberbootEnabled; entree = $null }
if (-not $avant.defaut) { throw 'Impossible de lire le démarrage actuel : arrêt avant tout changement.' }; $avant | ConvertTo-Json | Set-Content $memo -Encoding UTF8; & bcdedit.exe /export (Join-Path $Dossier 'demarrage_avant.bcd') | Out-Null   # copie de secours du démarrage
$monte = $false; $iso2 = $null
try {
  # 3. Le fichier, puis Windows et CyberOS dedans
  $l = [char[]](86..90) | Where-Object { -not (Test-Path "${_}:\") } | Select-Object -First 1; $s = Join-Path $env:TEMP 'cyberos_disque.txt'
  Set-Content $s "create vdisk file=`"$fichier`" maximum=$($TailleGo * 1024) type=expandable`r`nselect vdisk file=`"$fichier`"`r`nattach vdisk`r`nconvert gpt noerr`r`ncreate partition primary`r`nformat fs=ntfs label=CyberOS quick`r`nassign letter=$l" -Encoding ascii
  Write-Host '1. Création du fichier'; Lancer diskpart.exe @('/s', $s) | Out-Null; $monte = $true; Remove-Item $s; if ((Get-Volume -DriveLetter $l).FileSystemLabel -ne 'CyberOS') { throw 'le disque du fichier n''est pas celui attendu' }
  Write-Host '2. Copie de Windows depuis l''ISO officielle (5 à 15 minutes)'; if ($ouverte) { $i = $Iso } else { $iso2 = Mount-DiskImage $Iso -PassThru; $i = ($iso2 | Get-Volume).DriveLetter + ':\' }
  foreach ($f in 'setup.exe', 'efi\boot\bootx64.efi') { $q = Get-AuthenticodeSignature (Join-Path $i $f); if ($q.Status -ne 'Valid' -or $q.SignerCertificate.Subject -notmatch 'O=Microsoft Corporation') { throw "Cette ISO n'est pas celle de Microsoft ($f)." } }
  $w = @('sources\install.wim', 'sources\install.esd' | ForEach-Object { Join-Path $i $_ } | Where-Object { Test-Path $_ })[0]; $images = @(Get-WindowsImage -ImagePath $w); $im = if ($Edition) { $images | Where-Object ImageName -eq $Edition } elseif ($images.Count -eq 1) { $images[0] } else {
    # La même édition que ce Windows (Famille, Professionnel…), sinon Famille
    $moi = (Get-ItemProperty 'HKLM:\SOFTWARE\Microsoft\Windows NT\CurrentVersion').EditionID; $x = $images | Where-Object { (Get-WindowsImage -ImagePath $w -Index $_.ImageIndex).EditionId -eq $moi } | Select-Object -First 1; if ($x) { $x } else { $images | Where-Object ImageName -match '(Famille|Home)$' | Select-Object -First 1 } }
  if (-not $im) { throw "Choisis une édition avec -Edition : $(($images | ForEach-Object ImageName) -join ', ')" }; Write-Host "   $($im.ImageName)"; if ($im.ImageName -match '(Famille|Home)') { Write-Host '   Attention : ce mode n''a jamais été essayé avec une édition Famille. Si CyberOS ne démarre pas, choisis ton Windows habituel, puis le choix 2 du menu.' -ForegroundColor Yellow }; Expand-WindowsImage -ImagePath $w -Index $im.ImageIndex -ApplyPath "${l}:\" | Out-Null
  Write-Host "3. Ajout de CyberOS, niveau $Niveau"; $t = Join-Path $env:TEMP "cyberos_$([guid]::NewGuid().ToString('N'))"; $ini = Join-Path $i 'sources\lang.ini'; $langue = if (Test-Path $ini) { [Globalization.CultureInfo]::GetCultureInfo([regex]::Match([IO.File]::ReadAllText($ini), '(?im)^\s*([a-z]{2}-[a-z]{2})\s*=').Groups[1].Value).Name } else { 'fr-FR' }
  & (Join-Path $ici 'fabriquer.ps1') -Preparer $t -Niveau $Niveau -Compte $Compte -Langue $langue -MachineJetable:($env:CYBEROS_JETABLE -eq 'oui'); Set-Content (Join-Path $t '$OEM$\$1\CYBEROS\installation\defaut.txt') $avant.defaut -Encoding ascii; Copy-Item (Join-Path $t '$OEM$\$1\CYBEROS') "${l}:\CYBEROS" -Recurse -Force; if ($env:CYBEROS_JETABLE -eq 'oui') { Set-Content "${l}:\CYBEROS\essai\mode.txt" 'dedans' -Encoding ascii }; New-Item -ItemType Directory -Force "${l}:\Windows\Panther" | Out-Null; Copy-Item (Join-Path $t 'autounattend.xml') "${l}:\Windows\Panther\unattend.xml" -Force; Remove-Item $t -Recurse -Force
  # Le fichier garde sa vraie taille au démarrage au lieu de gonfler au maximum
  Lancer reg.exe @('load', 'HKLM\CYBEROS_SYS', "${l}:\Windows\System32\config\SYSTEM") | Out-Null; try { Lancer reg.exe @('add', 'HKLM\CYBEROS_SYS\ControlSet001\Services\FsDepends\Parameters', '/v', 'VirtualDiskExpandOnMount', '/t', 'REG_DWORD', '/d', '4', '/f') | Out-Null } finally { [gc]::Collect(); Start-Sleep 1; Lancer reg.exe @('unload', 'HKLM\CYBEROS_SYS') | Out-Null }
  # 4. Le choix au démarrage. CyberOS passe devant le temps de finir son installation (deux redémarrages), puis rend la place lui-même (session.ps1)
  Write-Host '4. Choix au démarrage'; Lancer bcdboot.exe @("${l}:\Windows", '/l', $langue) | Out-Null; $e = Champ '{bootmgr}' 'default'; if ($e -eq $avant.defaut) { throw 'le nouveau choix de démarrage n''a pas été créé' }; $avant.entree = $e; $avant | ConvertTo-Json | Set-Content $memo -Encoding UTF8
  Lancer bcdedit.exe @('/set', $e, 'description', 'CyberOS') | Out-Null; Lancer bcdedit.exe @('/timeout', '8') | Out-Null; if (Test-Path $HIBER) { Set-ItemProperty $HIBER HiberbootEnabled 0 -Type DWord }
  Write-Host "`nPrêt. Redémarre : CyberOS finit de s'installer tout seul. Ensuite, un choix s'affiche 8 secondes à chaque démarrage, et ton Windows habituel part si tu ne touches à rien."
} catch {
  Write-Host "Échec : $($_.Exception.Message)`nJe remets tout comme avant." -ForegroundColor Yellow; Remettre (Get-Content $memo -Raw -Encoding UTF8 | ConvertFrom-Json)
  if ($monte) { Dismount-DiskImage $fichier -ErrorAction SilentlyContinue | Out-Null; Remove-Item $fichier -Force -ErrorAction SilentlyContinue }; Remove-Item $memo -Force -ErrorAction SilentlyContinue; throw
} finally { if ($iso2) { Dismount-DiskImage $Iso | Out-Null }; if ($monte -and (Test-Path $fichier)) { Dismount-DiskImage $fichier -ErrorAction SilentlyContinue | Out-Null } }

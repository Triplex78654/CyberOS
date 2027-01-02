# Vérifie l'ISO fabriquée : tous les fichiers de Microsoft sont là, identiques, et seuls nos ajouts sont en plus.
param([Parameter(Mandatory)][string]$Officielle, [Parameter(Mandatory)][string]$Nouvelle)
$ErrorActionPreference = 'Stop'; $rate = 0; function Noter($ok, $t) { if (-not $ok) { $script:rate++ }; "$(if ($ok) { '  ok   ' } else { '  RATÉ ' })$t" }
# Amorçage, lu dans le fichier : une entrée pour les vieux PC, une pour l'UEFI
$f = [IO.File]::OpenRead($Nouvelle); $b = New-Object byte[] 2048; $f.Position = 17 * 2048; [void]$f.Read($b, 0, 2048); Noter ([Text.Encoding]::ASCII.GetString($b, 7, 23) -eq 'EL TORITO SPECIFICATION') 'amorçage El Torito'
$f.Position = [long][BitConverter]::ToUInt32($b, 71) * 2048; [void]$f.Read($b, 0, 2048); $f.Close(); Noter ($b[0] -eq 1 -and $b[32] -eq 0x88) 'entrée pour les vieux PC'; Noter ($b[64] -in 0x90, 0x91 -and $b[65] -eq 0xEF -and $b[96] -eq 0x88) 'entrée UEFI'
$a = Mount-DiskImage $Officielle -PassThru; $c = Mount-DiskImage $Nouvelle -PassThru
try {
  $x = ($a | Get-Volume).DriveLetter + ':\'; $v = $c | Get-Volume; $y = $v.DriveLetter + ':\'; Noter ($v.FileSystemLabel -eq 'CYBEROS') "nom du disque : $($v.FileSystemLabel)"
  $l = @(Get-ChildItem $x -Recurse -File -Force); $n = @(Get-ChildItem $y -Recurse -File -Force); $diff = @(); $manque = @()
  foreach ($q in $l) { $r = $q.FullName.Substring($x.Length); $z = Join-Path $y $r; if (-not (Test-Path -LiteralPath $z)) { $manque += $r; continue }; if ((Get-FileHash -LiteralPath $q.FullName).Hash -ne (Get-FileHash -LiteralPath $z).Hash) { $diff += $r } }
  Noter (-not $manque.Count) "fichiers de Microsoft présents : $($l.Count - $manque.Count) sur $($l.Count)"; Noter (-not $diff.Count) "fichiers de Microsoft identiques : $($l.Count - $manque.Count - $diff.Count) sur $($l.Count)"
  $la = @{}; $l | ForEach-Object { $la[$_.FullName.Substring($x.Length)] = 1 }; $plus = @($n | ForEach-Object { $_.FullName.Substring($y.Length) } | Where-Object { -not $la[$_] }); Noter (@($plus | Where-Object { $_ -ne 'autounattend.xml' -and $_ -notlike '$OEM$\$1\CYBEROS\*' }).Count -eq 0) "ajouts ($($plus.Count)) : $($plus -join ', ')"
  $t = Get-Content -LiteralPath (Join-Path $y 'autounattend.xml') -Raw; Noter ($t -notmatch 'DiskConfiguration|WillWipeDisk') 'aucun disque effacé tout seul'; Noter ($t -notmatch 'LabConfig|Bypass(TPM|SecureBoot|RAM)') 'protections de Windows non contournées'; Noter ($t -match '<Name>Alex</Name>' -and $t -match 'fr-FR') 'compte et langue'
} finally { Dismount-DiskImage $Officielle | Out-Null; Dismount-DiskImage $Nouvelle | Out-Null }
if ($rate) { "$rate contrôle(s) raté(s)"; exit 1 }; 'ISO bonne.'

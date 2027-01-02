# Fonctions partagées par machine.ps1, session.ps1 et controle.ps1
$ErrorActionPreference = 'Continue'; $ProgressPreference = 'SilentlyContinue'
$RECETTE = Get-Content "$PSScriptRoot\recette.json" -Raw -Encoding UTF8 | ConvertFrom-Json
$RANG = @{ origine = 0; cyberos = 2; maximum = 3 }
$JOURNAL = Join-Path (Split-Path $PSScriptRoot) 'journal_installation.txt'
function Dire($t) { Add-Content $JOURNAL "$(Get-Date -Format 'HH:mm:ss') $t" -Encoding UTF8; Write-Host $t }
function Niveau { $f = Join-Path $PSScriptRoot 'niveau.txt'; if (Test-Path $f) { (Get-Content $f -Raw).Trim() } else { 'cyberos' } }

# Registre sans passer par les lecteurs de PowerShell : la ruche du modèle de session se referme ainsi proprement
function Ouvrir([string]$cle, [bool]$ecrire, [string]$sessionVers) {
  $r, $reste = $cle -split '\\', 2
  $base = switch ($r.ToUpper()) { 'HKLM' { [Microsoft.Win32.Registry]::LocalMachine } 'HKU' { [Microsoft.Win32.Registry]::Users } 'HKCU' { if ($sessionVers) { $reste = "$sessionVers\$reste"; [Microsoft.Win32.Registry]::Users } else { [Microsoft.Win32.Registry]::CurrentUser } } }
  if ($ecrire) { $base.CreateSubKey($reste) } else { $base.OpenSubKey($reste) }
}
function Lire-Valeur($e, [string]$sessionVers) { $k = Ouvrir $e.cle $false $sessionVers; if ($k) { try { $k.GetValue($e.nom) } finally { $k.Close() } } }
function Ecrire-Valeur($e, [string]$sessionVers) {
  $k = Ouvrir $e.cle $true $sessionVers
  try { if ($e.type -eq 'DWord') { $k.SetValue($e.nom, [int]$e.valeur, [Microsoft.Win32.RegistryValueKind]::DWord) } else { $k.SetValue($e.nom, [string]$e.valeur, [Microsoft.Win32.RegistryValueKind]$e.type) } } finally { $k.Close() }
}
function Bonne($e, [string]$sessionVers) { $v = Lire-Valeur $e $sessionVers; $null -ne $v -and "$v" -eq "$($e.valeur)" }
function Poser($liste, [string]$sessionVers) {
  $ok = 0; $rates = @()
  foreach ($e in $liste) { try { if (-not (Bonne $e $sessionVers)) { Ecrire-Valeur $e $sessionVers }; if (Bonne $e $sessionVers) { $ok++ } else { $rates += "$($e.cle)\$($e.nom)" } } catch { $rates += "$($e.cle)\$($e.nom) : $($_.Exception.Message)" } }
  [pscustomobject]@{ ok = $ok; total = @($liste).Count; rates = $rates }
}

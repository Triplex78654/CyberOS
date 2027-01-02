# CYBEROS : installe Prism Download Manager, version officielle, pour les sites qui brident chaque téléchargement.
# L'empreinte du fichier est contrôlée avant de lancer quoi que ce soit. Aucun droit d'administrateur. Prism ne démarre pas avec Windows.
# Pour l'enlever : Paramètres, Applications, Prism, Désinstaller.
param([string]$Dossier = (Join-Path (Split-Path $PSScriptRoot) 'mesures'), [switch]$Essai)
$ErrorActionPreference = 'Stop'; $ProgressPreference = 'SilentlyContinue'; [Net.ServicePointManager]::SecurityProtocol = 'Tls12'
$version = '1.4.6'; $empreinte = '21dbbd835f2ec1616bfbe697952bbe9c7d86a667c36d93ba8dfaf40da8fe9411'
$adresse = "https://github.com/FortoGraphy/prism-download-manager/releases/download/v$version/Prism_${version}_x64-setup.exe"
New-Item -ItemType Directory -Force $Dossier | Out-Null; $note = Join-Path $Dossier 'prism.txt'; Set-Content $note "$(Get-Date -Format 'yyyy-MM-dd HH:mm')" -Encoding UTF8
function Dire($t) { Write-Host $t; Add-Content $note $t -Encoding UTF8 }
Add-Type @'
using System; using System.Runtime.InteropServices;
public static class Base {
  [DllImport("winsqlite3.dll", CharSet=CharSet.Unicode)] static extern int sqlite3_open16(string f, out IntPtr b); [DllImport("winsqlite3.dll")] static extern int sqlite3_close(IntPtr b); [DllImport("winsqlite3.dll")] static extern int sqlite3_busy_timeout(IntPtr b, int ms);
  [DllImport("winsqlite3.dll", CharSet=CharSet.Unicode)] static extern int sqlite3_prepare16_v2(IntPtr b, string q, int n, out IntPtr s, IntPtr r); [DllImport("winsqlite3.dll", CharSet=CharSet.Unicode)] static extern int sqlite3_bind_text16(IntPtr s, int i, string v, int n, IntPtr d);
  [DllImport("winsqlite3.dll")] static extern int sqlite3_step(IntPtr s); [DllImport("winsqlite3.dll")] static extern IntPtr sqlite3_column_text16(IntPtr s, int c); [DllImport("winsqlite3.dll")] static extern int sqlite3_finalize(IntPtr s);
  public static string Lire(string f, string q) { IntPtr b, s; string r = null; if (sqlite3_open16(f, out b) != 0) return null; sqlite3_busy_timeout(b, 5000); if (sqlite3_prepare16_v2(b, q, -1, out s, IntPtr.Zero) == 0) { if (sqlite3_step(s) == 100) r = Marshal.PtrToStringUni(sqlite3_column_text16(s, 0)); sqlite3_finalize(s); } sqlite3_close(b); return r; }
  public static int Ecrire(string f, string q, string v) { IntPtr b, s; int r = -1; if (sqlite3_open16(f, out b) != 0) return -1; sqlite3_busy_timeout(b, 5000); if (sqlite3_prepare16_v2(b, q, -1, out s, IntPtr.Zero) == 0) { sqlite3_bind_text16(s, 1, v, -1, (IntPtr)(-1)); r = sqlite3_step(s); sqlite3_finalize(s); } sqlite3_close(b); return r; }
}
'@
$la = Join-Path $env:LOCALAPPDATA 'Prism\prism.exe'; $base = Join-Path $env:APPDATA 'Prism\prism.db'
if (Test-Path $la) { Dire "Prism est déjà là, version $((Get-Item $la).VersionInfo.ProductVersion)" } else {
  $f = Join-Path $env:TEMP "Prism_${version}_x64-setup.exe"; $h = [Diagnostics.Stopwatch]::StartNew(); (New-Object Net.WebClient).DownloadFile($adresse, $f); Dire "téléchargé : $([math]::Round((Get-Item $f).Length / 1MB, 1)) Mo en $([math]::Round($h.Elapsed.TotalSeconds, 1)) s"
  if ((Get-FileHash $f -Algorithm SHA256).Hash -ne $empreinte) { Remove-Item $f; Dire "l'empreinte ne correspond pas : rien n'est installé"; exit 1 }; Dire 'empreinte conforme à la version officielle'
  $p = Start-Process $f -ArgumentList '/S' -PassThru -Wait; Remove-Item $f -ErrorAction SilentlyContinue; if (-not (Test-Path $la)) { Dire "l'installation a échoué, code $($p.ExitCode)"; exit 1 }; Dire "installé : version $((Get-Item $la).VersionInfo.ProductVersion), $([math]::Round((Get-ChildItem (Split-Path $la) -Recurse -File | Measure-Object Length -Sum).Sum / 1MB)) Mo"
}
# Premier démarrage, sans fenêtre, pour que Prism crée ses réglages ; puis on les complète, Prism fermé
$neuf = -not (Test-Path $base); $p = Start-Process $la -ArgumentList '--background' -PassThru; foreach ($i in 1..40) { Start-Sleep -Milliseconds 500; if ((Test-Path $base) -and $i -gt 12) { break } }
Get-Process prism, prism-native-host -ErrorAction SilentlyContinue | Where-Object { $_.Path -like "$(Split-Path $la)\*" } | Stop-Process -Force; Start-Sleep 2
function Meler($a, $b) { foreach ($k in $b.PSObject.Properties) { if ($a.PSObject.Properties[$k.Name] -and $k.Value -is [pscustomobject]) { Meler $a.($k.Name) $k.Value } else { $a | Add-Member -NotePropertyName $k.Name -NotePropertyValue $k.Value -Force } } }
$t = [Base]::Lire($base, "SELECT value FROM settings WHERE key='settings'"); $r = if ($t) { $t | ConvertFrom-Json } else { [pscustomobject]@{} }
Meler $r ('{"general":{"launchAtStartup":false},"capture":{"holdToCapture":true,"bypassKey":"alt"}}' | ConvertFrom-Json); if ($Essai) { Meler $r ('{"automation":{"enabled":true},"onboardingDone":true,"general":{"showCompletionDialog":false}}' | ConvertFrom-Json) }
$c = [Base]::Ecrire($base, "INSERT INTO settings(key, value) VALUES ('settings', ?1) ON CONFLICT(key) DO UPDATE SET value=excluded.value", ($r | ConvertTo-Json -Depth 20 -Compress)); $v = [Base]::Lire($base, "SELECT value FROM settings WHERE key='settings'") | ConvertFrom-Json
Dire "réglages : démarrage avec Windows $($v.general.launchAtStartup), prend la main seulement avec Alt $($v.capture.holdToCapture) (code $c)"
$d = (Get-ItemProperty 'HKCU:\Software\Microsoft\Windows\CurrentVersion\Run' -ErrorAction SilentlyContinue).PSObject.Properties | Where-Object { $_.Value -like '*prism.exe*' }; Dire "entrée de démarrage de Windows : $(if ($d) { $d.Name } else { 'aucune' })"; Dire 'fini'

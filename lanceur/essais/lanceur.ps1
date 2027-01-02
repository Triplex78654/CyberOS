# Essai de la recherche de CyberOS sur un Windows jetable (lancé par lanceur.yml) : ce qu'elle trouve, sa vitesse, la touche, et son silence pendant une partie.
param([string]$Fabrique = 'fabrique', [string]$Sortie = 'resultats')
$ErrorActionPreference = 'Stop'; $ProgressPreference = 'SilentlyContinue'; $rates = 0; New-Item -ItemType Directory -Force $Sortie | Out-Null; $Sortie = (Resolve-Path $Sortie).Path; $Fabrique = (Resolve-Path $Fabrique).Path
function Noter($ok, $t) { if (-not $ok) { $script:rates++ }; Write-Host "$(if ($ok) { '  ok   ' } else { '  RATÉ ' })$t" }
Add-Type @'
using System; using System.Runtime.InteropServices; using System.Diagnostics; using System.Threading;
public static class L { [DllImport("user32.dll")] static extern void keybd_event(byte k, byte s, uint f, UIntPtr x); [DllImport("user32.dll", CharSet = CharSet.Unicode)] static extern IntPtr FindWindowW(string c, string t); [DllImport("user32.dll")] static extern bool IsWindowVisible(IntPtr w); [DllImport("user32.dll")] static extern IntPtr GetForegroundWindow();
 [DllImport("user32.dll")] static extern bool PostMessageW(IntPtr w, uint m, IntPtr a, IntPtr b); [DllImport("user32.dll")] static extern uint GetWindowThreadProcessId(IntPtr w, out int p);
 public static IntPtr Fen() { return FindWindowW("CYBEROS_LANCEUR", null); } public static bool Visible() { IntPtr w = Fen(); return w != IntPtr.Zero && IsWindowVisible(w); } public static bool Devant() { return Fen() != IntPtr.Zero && GetForegroundWindow() == Fen(); } public static int Pid() { int p; GetWindowThreadProcessId(Fen(), out p); return p; }
 public static double Touche() { keybd_event(0x12, 0, 0, UIntPtr.Zero); keybd_event(0x20, 0, 0, UIntPtr.Zero); var s = Stopwatch.StartNew(); keybd_event(0x20, 0, 2, UIntPtr.Zero); keybd_event(0x12, 0, 2, UIntPtr.Zero); while (s.ElapsedMilliseconds < 4000) { if (Visible()) return s.Elapsed.TotalMilliseconds; Thread.Sleep(1); } return -1; }
 public static void Taper(string t) { foreach (char c in t) { PostMessageW(Fen(), 0x102, (IntPtr)c, IntPtr.Zero); Thread.Sleep(40); } } public static void Touche1(int k) { PostMessageW(Fen(), 0x100, (IntPtr)k, IntPtr.Zero); } }
'@
Get-Process WWAHost, wsl -ErrorAction SilentlyContinue | Stop-Process -Force
$T = "$env:RUNNER_TEMP\lan"; Remove-Item $T -Recurse -Force -ErrorAction SilentlyContinue; $J = "$T\steamapps\common\Faux Jeu"; New-Item -ItemType Directory -Force $T, $J, "$T\reglages" | Out-Null; Copy-Item "$Fabrique\cyberos_lanceur.exe", "$Fabrique\cyberos_jeu.exe" $T; Copy-Item "$Fabrique\fauxjeu.exe" $J
$env:CYBEROS_DOSSIER = "$T\reglages"; $env:CYBEROS_TEMPS = "$T\temps.txt"; $f = "$T\liste.txt"
# 1. Ce qu'elle trouve
foreach ($q in 'note', 'bloc', 'paint', 'pan', 'reglages', 'eteindre', 'maj', 'ecran', 'wifi', 'manette', '(12+3)*4,5', 'zzzz') { Start-Process "$T\cyberos_lanceur.exe" -ArgumentList '--liste', "`"$q`"", "`"$f`"" -Wait }
$l = Get-Content $f -Encoding UTF8; $l | ForEach-Object { Write-Host "  $_" }; $tx = $l -join "`n"
Noter ($tx -match '« note »[^\n]*\n\s+1\. (Notepad|Bloc-notes)') '« note » : le Bloc-notes en premier'; Noter ($tx -match '« reglages »[^\n]*\n\s+1\. Réglages') '« reglages », sans accent : Réglages'; Noter ($tx -match '« eteindre »[^\n]*\n\s+1\. Éteindre') '« eteindre » : Éteindre'; Noter ($tx -match '\n\s+1\. = 67,5') '(12+3)*4,5 = 67,5'
Noter ($tx -match '« maj »[^\n]*\n\s+1\. Windows Update') '« maj » : Windows Update'; Noter ($tx -match '« ecran »[^\n]*\n\s+1\. Affichage') '« ecran » : Affichage'; Noter ($tx -match '« manette »[^\n]*\n\s+1\. Bluetooth et appareils') '« manette » : Bluetooth et appareils'
$n = [int][regex]::Match($tx, '(\d+) applis lues').Groups[1].Value; Noter ($n -gt 10) "$n applis lues"
# 2. La touche
Start-Process "$T\cyberos_jeu.exe"; Start-Sleep 3; $ms = @(); foreach ($i in 1..5) { $x = [L]::Touche(); $ms += [math]::Round($x); Start-Sleep -Milliseconds 700; if ($i -eq 1) { $p = Get-Process -Id ([L]::Pid()); Start-Sleep 2; $p.Refresh(); Write-Host ("  ouverte : {0:n1} Mo réservés, {1:n1} Mo présents, {2:n0} ms de processeur, au premier plan : {3}" -f ($p.PrivateMemorySize64 / 1MB), ($p.WorkingSet64 / 1MB), $p.TotalProcessorTime.TotalMilliseconds, [L]::Devant()) }; [L]::Touche1(0x1B); Start-Sleep -Milliseconds 500 }
Noter (@($ms | Where-Object { $_ -lt 0 }).Count -eq 0) "Alt + Espace ouvre la recherche : $($ms -join ', ') ms"; Noter (-not (Get-Process cyberos_lanceur -ErrorAction SilentlyContinue)) 'fermée, elle ne tourne plus'
# 3. Taper, Entrée
Get-Process notepad -ErrorAction SilentlyContinue | Stop-Process -Force; [void][L]::Touche(); Start-Sleep 1; [L]::Taper('note'); Start-Sleep -Milliseconds 500; [L]::Touche1(0x0D); $ok = $false; foreach ($i in 1..40) { if (Get-Process notepad -ErrorAction SilentlyContinue) { $ok = $true; break }; Start-Sleep -Milliseconds 250 }; Noter $ok '« note » puis Entrée : le Bloc-notes s''ouvre'
Get-Process notepad -ErrorAction SilentlyContinue | Stop-Process -Force; Start-Sleep 1; Noter ((Get-Content "$T\reglages\applis.txt" -Encoding UTF8 | Where-Object { $_ -match '^1\t' }).Count -ge 1) 'l''appli ouverte remonte dans la liste'
[void][L]::Touche(); Start-Sleep 1; [L]::Taper('6*7'); [L]::Touche1(0x0D); Start-Sleep 1; Noter ((Get-Clipboard) -eq '42') "6*7 puis Entrée : copié ($(Get-Clipboard))"
# 4. Éteindre demande une confirmation
[void][L]::Touche(); Start-Sleep 1; [L]::Taper('eteindre'); [L]::Touche1(0x0D); Start-Sleep 1; Noter ([L]::Visible()) 'Éteindre : demande confirmation, rien ne se passe'; [L]::Touche1(0x1B); Start-Sleep 1
# 5. Pendant une partie, la touche est au jeu
$g = Start-Process "$J\fauxjeu.exe" -ArgumentList 'partie', 12, "`"$T\images.txt`"" -PassThru; Start-Sleep 4; $x = [L]::Touche(); Noter ($x -lt 0) 'pendant une partie, Alt + Espace ne l''ouvre pas'; $g.WaitForExit(); Start-Sleep 8; $x = [L]::Touche(); Noter ($x -gt 0) "après la partie, elle s'ouvre de nouveau ($([math]::Round($x)) ms)"; [L]::Touche1(0x1B)
Start-Process "$T\cyberos_jeu.exe" -ArgumentList '--arret' -Wait; Get-Content "$T\temps.txt" | Select-Object -First 8 | ForEach-Object { Write-Host "  $_" }; Get-Content "$T\reglages\jeu_journal.txt" -Encoding UTF8 -ErrorAction SilentlyContinue | ForEach-Object { Write-Host "  $_" }
Write-Host $(if ($rates) { "$rates contrôle(s) raté(s)" } else { 'tout est bon' }); if ($rates) { exit 1 }

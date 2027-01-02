# Essai du mode jeu sur un Windows jetable : un faux jeu, des programmes de fond qui occupent tous les cœurs, et un serveur d'IA à fermer puis à relancer.
param([string]$Fabrique = 'fabrique', [string]$Sortie = 'resultats')
$ErrorActionPreference = 'Stop'; $ProgressPreference = 'SilentlyContinue'; $rates = 0
New-Item -ItemType Directory -Force $Sortie | Out-Null; $Sortie = (Resolve-Path $Sortie).Path; $Fabrique = (Resolve-Path $Fabrique).Path; $res = "$Sortie\resultat.txt"
function Dire($t) { Add-Content $res $t -Encoding utf8; Write-Host $t }
function Noter($ok, $t) { if (-not $ok) { $script:rates++ }; Dire "$(if ($ok) { '  ok   ' } else { '  RATÉ ' })$t" }
Add-Type @'
using System; using System.Runtime.InteropServices;
public static class W { [StructLayout(LayoutKind.Sequential)] public struct S { public uint v, c, e; }
 [DllImport("kernel32.dll")] static extern bool GetProcessInformation(IntPtr h, int k, ref S s, int n); [DllImport("user32.dll")] static extern bool PostMessageW(IntPtr w, uint m, IntPtr a, IntPtr b);
 [DllImport("kernel32.dll")] static extern bool GetProcessDefaultCpuSets(IntPtr h, uint[] v, int n, out int k); public static int Coeurs(IntPtr h) { int k; GetProcessDefaultCpuSets(h, new uint[64], 64, out k); return k; }
 public static bool Efficace(IntPtr h) { var s = new S { v = 1 }; GetProcessInformation(h, 4, ref s, 12); return (s.c & 1) == 1 && (s.e & 1) == 1; }
 [DllImport("user32.dll")] static extern IntPtr GetForegroundWindow(); [DllImport("user32.dll")] static extern uint GetWindowThreadProcessId(IntPtr w, out int p); public static int QuiDevant() { int p; GetWindowThreadProcessId(GetForegroundWindow(), out p); return p; }
 public static void Devant(IntPtr w) { PostMessageW(w, 0x8000, IntPtr.Zero, IntPtr.Zero); } public static void Reduire(IntPtr w) { PostMessageW(w, 0x8001, IntPtr.Zero, IntPtr.Zero); } }
'@
Get-Process WWAHost, wsl -ErrorAction SilentlyContinue | Stop-Process -Force   # fenêtres d'accueil de la machine d'essai, qui passent devant tout
$T = "$env:RUNNER_TEMP\mj"; Remove-Item $T -Recurse -Force -ErrorAction SilentlyContinue; $J = "$T\SteamLibrary\steamapps\common\Faux Jeu"; New-Item -ItemType Directory -Force $J, "$T\navigateur", "$T\ia", "$T\bureau", "$T\reglages" | Out-Null
Copy-Item "$Fabrique\fauxjeu.exe" "$J\fauxjeu.exe"; Copy-Item "$Fabrique\fauxjeu.exe" "$T\bureau\pasunjeu.exe"; Copy-Item "$Fabrique\charge.exe" "$T\navigateur\chrome.exe"; Copy-Item "$Fabrique\charge.exe" "$T\ia\llama-server.exe"; Copy-Item "$Fabrique\cyberos_jeu.exe" "$T\cyberos_jeu.exe"
$env:CYBEROS_DOSSIER = "$T\reglages"; $n = $env:NUMBER_OF_PROCESSORS; $plan = { ((& powercfg.exe /getactivescheme) -replace '^.*GUID[^:]*: *(\S+).*$', '$1').Trim() }
Dire "$((Get-CimInstance Win32_OperatingSystem).Caption), $n cœurs, $((Get-CimInstance Win32_Processor | Select-Object -First 1).Name.Trim())"
$jouer = { param($nom, $s, $exe = "$J\fauxjeu.exe") Start-Process $exe -ArgumentList $nom, $s, "`"$Sortie\images.txt`"" -PassThru }
function Chromes { @(Get-Process chrome -ErrorAction SilentlyContinue | Where-Object Path -like "$T*") }
function Etats { (Chromes | ForEach-Object { "$($_.PriorityClass)$(if ([W]::Efficace($_.Handle)) { '+efficacité' })$(if ([W]::Coeurs($_.Handle)) { "+rangé sur $([W]::Coeurs($_.Handle)) fils" })" }) -join ', ' }
function Calmes { @(Chromes | Where-Object { "$($_.PriorityClass)" -eq 'Idle' -and [W]::Efficace($_.Handle) }).Count }

# 1. Repères, sans le mode jeu : le faux jeu seul, puis avec les programmes de fond
foreach ($i in 1, 2) { (& $jouer "seul-$i" 20).WaitForExit() }
1..2 | ForEach-Object { Start-Process "$T\navigateur\chrome.exe" -ArgumentList ([math]::Ceiling($n / 2)), 200 -WindowStyle Hidden }; Start-Process "$T\ia\llama-server.exe" -ArgumentList 0, 1500, 'passage.txt' -WorkingDirectory "$T\ia" -WindowStyle Hidden; Start-Sleep 4; $av = Etats; Dire "  programmes de fond au départ : $av"
foreach ($i in 1, 2) { (& $jouer "fond-$i" 20).WaitForExit() }

# 2. Le mode jeu au repos : il ne fait rien et ne pèse rien
Start-Process "$T\cyberos_jeu.exe"; Start-Sleep 5; $m = Get-Process cyberos_jeu; Noter ([bool]$m) 'le mode jeu tourne'
$txt = "$T\reglages\jeu.txt"; Noter (Test-Path $txt) 'fichier de réglages créé'; (Get-Content $txt -Encoding UTF8) -replace '^# llama-server\.exe', 'llama-server.exe' -replace '^bavard=non', 'bavard=oui' | Set-Content $txt -Encoding UTF8
$p0 = & $plan; (& $jouer 'pas-un-jeu' 6 "$T\bureau\pasunjeu.exe").WaitForExit(); Noter ((Calmes) -eq 0 -and -not (Test-Path "$T\reglages\jeu_journal.txt")) 'un programme rangé ailleurs n''est pas pris pour un jeu'
$m.Refresh(); $c0 = $m.TotalProcessorTime.TotalMilliseconds; Start-Sleep 20; $m.Refresh(); Dire ("  au repos : {0:n1} ms de processeur en 20 s, {1:n1} Mo réservés, {2:n1} Mo présents" -f ($m.TotalProcessorTime.TotalMilliseconds - $c0), ($m.PrivateMemorySize64 / 1MB), ($m.WorkingSet64 / 1MB)); Noter (($m.TotalProcessorTime.TotalMilliseconds - $c0) -lt 20) 'aucun travail au repos'

# 3. Une partie : calmés, fermé, alimentation ; on sort du jeu, on y revient ; puis tout revient
$g = & $jouer 'mode-jeu-1' 40; Start-Sleep 11; Noter ((Calmes) -eq 2) "programmes de fond calmés : $(Etats)"; Noter (-not (Get-Process llama-server -ErrorAction SilentlyContinue)) 'serveur d''IA fermé'
$p1 = & $plan; Dire "  alimentation : $p0 puis $p1"; Noter ($p1 -eq '8c5e7fda-e8bf-4a96-9a85-a6e23a8c635c' -or $p1 -eq $p0) 'alimentation en performances élevées, si ce mode existe'
$g.WaitForExit(); Start-Sleep 9; $ap = Etats; Noter ($ap -eq $av) "après la partie, programmes de fond comme avant : $ap"
Noter ((& $plan) -eq $p0) 'alimentation comme avant'; $l = @(Get-Content "$T\ia\passage.txt"); Noter ($l.Count -eq 2 -and $l[0] -eq $l[1]) "serveur d'IA relancé, même dossier et mêmes options ($($l.Count) passages)"
if ($l.Count -ge 2 -and $l[0] -ne $l[1]) { $l | ForEach-Object { Dire "    $_" } }
(& $jouer 'mode-jeu-2' 20).WaitForExit(); Start-Sleep 8
# Deux écrans : le jeu reste visible et on se sert d'un autre programme, puis du navigateur, puis on réduit le jeu, puis on y revient
Copy-Item "$Fabrique\fauxjeu.exe" "$T\bureau\chrome.exe"; $g = & $jouer 'aller-retour' 60; Start-Sleep 8; $d = Calmes; $b = & $jouer 'bureau' 4 "$T\bureau\pasunjeu.exe"; Start-Sleep 3; $e = Calmes; $b.WaitForExit(); [W]::Devant($g.MainWindowHandle); Start-Sleep 2
$b = & $jouer 'bureau' 4 "$T\bureau\chrome.exe"; Start-Sleep 3; $f = Calmes; $vrai = [W]::QuiDevant() -eq $b.Id; $b.WaitForExit(); $g.Refresh(); [W]::Devant($g.MainWindowHandle); Start-Sleep 6; $h = Calmes; [W]::Reduire($g.MainWindowHandle); Start-Sleep 7; $k = Calmes; [W]::Devant($g.MainWindowHandle); Start-Sleep 6; $m2 = Calmes
Noter ($d -eq 2 -and $e -eq 2) "jeu visible, autre programme devant : toujours calmés ($d puis $e)"; if ($vrai) { Noter ($f -eq 0 -and $h -eq 2) "navigateur au premier plan : il redevient normal ($f calmés), puis se calme au retour dans le jeu ($h)" } else { Dire "  info navigateur au premier plan : pas vérifiable ici, $((Get-Process -Id ([W]::QuiDevant())).Name) passe devant tout sur cette machine d'essai" }; Noter ($k -eq 0 -and $m2 -eq 2) "jeu réduit : tout redevient normal ($k calmés), puis se calme au retour ($m2)"

# 4. Tué en pleine partie : le lancement suivant remet tout
Stop-Process -Name cyberos_jeu -Force; $g.WaitForExit(); Start-Sleep 2; $d = Calmes; Start-Process "$T\cyberos_jeu.exe"; Start-Sleep 4; Noter ($d -eq 2 -and (Calmes) -eq 0 -and (& $plan) -eq $p0) "tué en pleine partie : $d programmes restés calmés, $(Calmes) après le lancement suivant"
# 5. Arrêt propre en pleine partie
$g = & $jouer 'arret' 20; Start-Sleep 9; $d = Calmes; $a = Start-Process "$T\cyberos_jeu.exe" -ArgumentList '--arret' -PassThru -Wait; Noter ($d -eq 2 -and (Calmes) -eq 0 -and -not (Get-Process cyberos_jeu -ErrorAction SilentlyContinue) -and (& $plan) -eq $p0) "arrêt demandé en pleine partie : calmés $d, puis $(Calmes) ; code $($a.ExitCode)"; $g.WaitForExit()
Get-Process chrome, llama-server -ErrorAction SilentlyContinue | Where-Object Path -like "$T*" | Stop-Process -Force
# 6. Installer, puis enlever, comme avec un double-clic
$k = 'HKCU:\Software\Microsoft\Windows\CurrentVersion\Run'; $d = "$env:LOCALAPPDATA\CyberOS\programmes"; New-Item -ItemType Directory -Force "$T\don" | Out-Null; Copy-Item "$Fabrique\cyberos_jeu.exe", "$PSScriptRoot\..\Installer le mode jeu.cmd", "$PSScriptRoot\..\Enlever le mode jeu.cmd" "$T\don"; Set-Content "$T\don\cyberos_jeu.exe" "[ZoneTransfer]`r`nZoneId=3" -Stream Zone.Identifier   # comme un fichier venu du web
Start-Process "$T\don\Installer le mode jeu.cmd" -ArgumentList silence -WindowStyle Hidden; Start-Sleep 12; $v = (Get-ItemProperty $k).'CyberOS mode jeu'; Noter ($v -eq "`"$d\cyberos_jeu.exe`"" -and @(Get-Process cyberos_jeu -ErrorAction SilentlyContinue | Where-Object Path -eq "$d\cyberos_jeu.exe").Count -eq 1) "installé : lancé, et prévu à chaque session ($v)"; Noter (-not (Get-Item "$d\cyberos_jeu.exe" -Stream Zone.Identifier -ErrorAction SilentlyContinue)) 'la copie installée ne porte plus la marque du web'
Start-Process "$T\don\Enlever le mode jeu.cmd" -ArgumentList silence -WindowStyle Hidden; Start-Sleep 6; Noter (-not (Get-ItemProperty $k).'CyberOS mode jeu' -and -not (Test-Path $d) -and -not (Get-Process cyberos_jeu -ErrorAction SilentlyContinue)) 'enlevé : plus rien ne tourne ni ne se lance'
Dire '--- journal des parties'; Get-Content "$T\reglages\jeu_journal.txt" -Encoding UTF8 | ForEach-Object { Dire "  $_" }
Dire '--- images du faux jeu'; Get-Content "$Sortie\images.txt" | Where-Object { $_ -notmatch 'pas-un-jeu|bureau|arret|aller' } | ForEach-Object { Dire "  $_" }
Dire $(if ($rates) { "$rates contrôle(s) raté(s)" } else { 'tout est bon' }); if ($rates) { exit 1 }

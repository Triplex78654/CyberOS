# Fonctions communes aux essais. À lancer sur un Windows jetable (machine virtuelle ou GitHub Actions), jamais sur ton PC.
$ErrorActionPreference = 'Stop'
Add-Type -AssemblyName System.Windows.Forms, System.Drawing
Add-Type @'
using System; using System.Text; using System.Runtime.InteropServices;
public static class Ecran {
  [StructLayout(LayoutKind.Sequential, CharSet=CharSet.Unicode)] public struct DEVMODE {
    [MarshalAs(UnmanagedType.ByValTStr, SizeConst=32)] public string dmDeviceName; public short dmSpecVersion, dmDriverVersion, dmSize, dmDriverExtra;
    public int dmFields, dmPositionX, dmPositionY, dmDisplayOrientation, dmDisplayFixedOutput; public short dmColor, dmDuplex, dmYResolution, dmTTOption, dmCollate;
    [MarshalAs(UnmanagedType.ByValTStr, SizeConst=32)] public string dmFormName; public short dmLogPixels; public int dmBitsPerPel, dmPelsWidth, dmPelsHeight, dmDisplayFlags,
    dmDisplayFrequency, dmICMMethod, dmICMIntent, dmMediaType, dmDitherType, dmReserved1, dmReserved2, dmPanningWidth, dmPanningHeight; }
  [DllImport("user32.dll", CharSet=CharSet.Unicode)] static extern bool EnumDisplaySettings(string n, int m, ref DEVMODE d);
  [DllImport("user32.dll", CharSet=CharSet.Unicode)] static extern int ChangeDisplaySettings(ref DEVMODE d, int f);
  [DllImport("user32.dll")] public static extern bool SetProcessDPIAware();
  [DllImport("user32.dll")] static extern void mouse_event(uint f, int x, int y, uint d, UIntPtr e);
  public static void Bouger() { mouse_event(1, 1, 0, 0, UIntPtr.Zero); mouse_event(1, -1, 0, 0, UIntPtr.Zero); }
  delegate bool Rappel(IntPtr f, IntPtr p);
  [DllImport("user32.dll")] static extern bool EnumChildWindows(IntPtr p, Rappel r, IntPtr l);
  [DllImport("user32.dll", CharSet=CharSet.Unicode)] static extern int GetClassName(IntPtr f, StringBuilder s, int n);
  [DllImport("user32.dll", CharSet=CharSet.Unicode)] static extern IntPtr FindWindow(string c, string n);
  [DllImport("user32.dll")] static extern bool IsWindowVisible(IntPtr f);
  [DllImport("user32.dll")] static extern bool EnumWindows(Rappel r, IntPtr l);
  [DllImport("user32.dll", CharSet=CharSet.Unicode)] static extern int GetWindowText(IntPtr f, StringBuilder s, int n);
  [DllImport("user32.dll")] static extern bool GetWindowRect(IntPtr f, out RECT r);
  [DllImport("dwmapi.dll")] static extern int DwmGetWindowAttribute(IntPtr f, int a, out int v, int n);
  struct RECT { public int g, h, d, b; }
  [DllImport("user32.dll")] static extern bool PostMessage(IntPtr f, uint m, IntPtr w, IntPtr l);
  // Ferme un message de Windows posé par-dessus le bureau : « réduire toutes les fenêtres » ne touche pas aux messages
  public static int Fermer(string titre) { int n = 0; var t = new StringBuilder(256); EnumWindows((f, p) => { if (IsWindowVisible(f)) { GetWindowText(f, t, 256); if (t.ToString() == titre) { PostMessage(f, 0x10, IntPtr.Zero, IntPtr.Zero); n++; } } return true; }, IntPtr.Zero); return n; }
  // Le menu du moteur, sans souris ni fenêtre active : le clic sur l'icône, puis les touches, envoyés comme Windows les envoie
  [DllImport("user32.dll", CharSet=CharSet.Unicode)] static extern IntPtr SendMessage(IntPtr f, uint m, IntPtr w, string l);
  static IntPtr Moteur() { return FindWindow("CYBEROS Fond base", null); }
  public static bool Menu() { return PostMessage(Moteur(), 0x8001, IntPtr.Zero, (IntPtr)0x205); }
  public static void Touche(int k) { PostMessage(Moteur(), 0x100, (IntPtr)k, (IntPtr)1); PostMessage(Moteur(), 0x101, (IntPtr)k, (IntPtr)unchecked((int)0xC0000001)); }
  // La fenêtre de Windows pour choisir un fichier : on y écrit le chemin et on valide
  public static string Choisir(string titre, string chemin) { var d = FindWindow("#32770", titre); if (d == IntPtr.Zero) return "fenêtre absente"; var champ = IntPtr.Zero; var c = new StringBuilder(256);
    EnumChildWindows(d, (g, q) => { GetClassName(g, c, 256); if (champ == IntPtr.Zero && c.ToString() == "Edit" && IsWindowVisible(g)) champ = g; return true; }, IntPtr.Zero);
    if (champ == IntPtr.Zero) return "champ absent"; SendMessage(champ, 0xC, IntPtr.Zero, chemin); PostMessage(d, 0x111, (IntPtr)1, IntPtr.Zero); return "choisi"; }
  // Les grandes fenêtres visibles, pour savoir ce qui cache le bureau
  public static string Fenetres() { var s = new StringBuilder(); var t = new StringBuilder(256); var c = new StringBuilder(256);
    EnumWindows((f, p) => { RECT r; int cache; if (IsWindowVisible(f) && GetWindowRect(f, out r) && r.d - r.g > 200 && r.b - r.h > 100 && (DwmGetWindowAttribute(f, 14, out cache, 4) != 0 || cache == 0)) { GetWindowText(f, t, 256); GetClassName(f, c, 256); s.Append("[" + c + "] " + t + " " + (r.d - r.g) + "x" + (r.b - r.h) + " ; "); } return true; }, IntPtr.Zero); return s.ToString(); }
  public static string Regler(int l, int h) { var d = new DEVMODE(); d.dmSize = (short)Marshal.SizeOf(typeof(DEVMODE)); if (!EnumDisplaySettings(null, -1, ref d)) return "mode illisible";
    d.dmPelsWidth = l; d.dmPelsHeight = h; d.dmFields = 0x180000; return "code " + ChangeDisplaySettings(ref d, 0); }
  // Les couches du bureau, de haut en bas : on vérifie que le fond est bien sous les icônes
  public static string Couches() { var s = new StringBuilder(); var c = new StringBuilder(256);
    EnumWindows((f, p) => { GetClassName(f, c, 256); var n = c.ToString(); if (n == "Progman" || n == "WorkerW") { s.Append(n + (IsWindowVisible(f) ? "" : " (cachée)") + "\n");
      EnumChildWindows(f, (g, q) => { GetClassName(g, c, 256); s.Append("   " + c + (IsWindowVisible(g) ? "" : " (cachée)") + "\n"); return true; }, IntPtr.Zero); } return true; }, IntPtr.Zero); return s.ToString(); }
}
'@
[void][Ecran]::SetProcessDPIAware()
$JPEG = [System.Drawing.Imaging.ImageCodecInfo]::GetImageEncoders() | Where-Object MimeType -eq 'image/jpeg'
$QUALITE = New-Object System.Drawing.Imaging.EncoderParameters 1; $QUALITE.Param[0] = New-Object System.Drawing.Imaging.EncoderParameter ([System.Drawing.Imaging.Encoder]::Quality), 90L

function Dire($texte) { Write-Host $texte; Add-Content -Path "$Sortie/journal_essai.txt" -Value $texte -Encoding utf8 }
function Photo($nom) {
  $b = [System.Windows.Forms.SystemInformation]::VirtualScreen; $i = New-Object System.Drawing.Bitmap $b.Width, $b.Height; $g = [System.Drawing.Graphics]::FromImage($i)
  try { $g.CopyFromScreen($b.Location, [System.Drawing.Point]::Empty, $b.Size); $i.Save("$Sortie/$nom.jpg", $JPEG, $QUALITE); Dire "capture $nom ($($b.Width) x $($b.Height))" } catch { Dire "capture $nom impossible : $_" } finally { $g.Dispose(); $i.Dispose() }
}
# Part des points de l'écran qui diffèrent entre deux images, en %, sur 1 200 points (40 x 30). Une capture ou une image du projet.
function Ecart($a, $b, [int]$seuil = 30) {
  $x, $y = $a, $b | ForEach-Object { $c = if (Test-Path $_) { (Resolve-Path $_).Path } else { "$Sortie/$_.jpg" }; $i = [System.Drawing.Image]::FromFile($c); $m = New-Object System.Drawing.Bitmap $i, 480, 270; $i.Dispose(); $m }
  $n = 0; foreach ($u in 0..39) { foreach ($v in 0..29) { $p = $x.GetPixel(12 * $u + 6, 9 * $v + 4); $q = $y.GetPixel(12 * $u + 6, 9 * $v + 4); if ([math]::Abs($p.R - $q.R) + [math]::Abs($p.G - $q.G) + [math]::Abs($p.B - $q.B) -gt $seuil) { $n++ } } }
  $x.Dispose(); $y.Dispose(); [math]::Round($n / 12, 1)
}
# Simule une personne devant le PC : sans souris ni clavier, le fond se met en pause au bout de 2 minutes, et c'est voulu
function Presence { [Ecran]::Bouger(); Start-ThreadJob { while ($true) { [Ecran]::Bouger(); Start-Sleep 10 } } }
# Sur un Windows neuf, l'écran de confidentialité de Microsoft recouvre tout : on le ferme, sinon les captures ne montrent que lui
function Ouvrir-Bureau {
  $k = 'HKLM:\SOFTWARE\Policies\Microsoft\Windows\OOBE'; New-Item $k -Force | Out-Null; Set-ItemProperty $k 'DisablePrivacyExperience' 1 -Type DWord
  Stop-Process -Name WWAHost, UserOOBEBroker, CloudExperienceHostBroker, SystemSettings -Force -ErrorAction SilentlyContinue; Start-Sleep 6; [System.Windows.Forms.SendKeys]::SendWait('{ESC}'); Start-Sleep 1; [System.Windows.Forms.SendKeys]::SendWait('{ESC}'); Start-Sleep 2; Dire "fenêtres visibles : $([Ecran]::Fenetres())"
}
# La machine d'essai ouvre sans cesse, toute seule, une fenêtre « wsl.exe » qui demande une mise à jour : on la ferme dès qu'elle arrive, avec le terminal qui l'affiche
$CHASSER = { while ($true) { Stop-Process -Name wsl -Force -ErrorAction SilentlyContinue; Get-Process WindowsTerminal -ErrorAction SilentlyContinue | Where-Object { $_.MainWindowTitle -match 'wsl' } | Stop-Process -Force -ErrorAction SilentlyContinue; Start-Sleep -Milliseconds 700 } }
function Degager([int]$calme = 1) {
  # fermer un message peut en ouvrir un autre : on recommence jusqu'à ce que le bureau reste libre
  $libre = 0; foreach ($i in 1..12) { $n = 0; foreach ($t in 'Performance Options', 'Options de performances', 'System Properties', 'Propriétés système') { if ([Ecran]::Fermer($t)) { Dire "message de Windows fermé : $t"; $n++ } }; if ($n) { $libre = 0; Start-Sleep 2 } else { if (++$libre -ge $calme) { break }; Start-Sleep 2 } }
  try { (New-Object -ComObject Shell.Application).MinimizeAll(); Start-Sleep 2 } catch { Dire "réduire les fenêtres : $_" }
}
# Le texte visible sur une capture, et la carte de ce qui diffère entre deux captures : pour comprendre un essai raté sans voir l'image
function Lire($nom) { @(powershell.exe -NoProfile -ExecutionPolicy Bypass -File "$PSScriptRoot\lire_ecran.ps1" -Image "$Sortie\$nom.jpg" 2>&1 | ForEach-Object { "$_" }) -join ' | ' }
function Carte($a, $b, [int]$seuil = 30) {
  $x, $y = $a, $b | ForEach-Object { $c = if (Test-Path $_) { (Resolve-Path $_).Path } else { "$Sortie/$_.jpg" }; $i = [System.Drawing.Image]::FromFile($c); $m = New-Object System.Drawing.Bitmap $i, 480, 270; $i.Dispose(); $m }
  foreach ($v in 0..14) { Dire ('    ' + (-join (0..47 | ForEach-Object { $p = $x.GetPixel(10 * $_ + 5, 18 * $v + 9); $q = $y.GetPixel(10 * $_ + 5, 18 * $v + 9); if ([math]::Abs($p.R - $q.R) + [math]::Abs($p.G - $q.G) + [math]::Abs($p.B - $q.B) -gt $seuil) { '#' } else { '.' } }))) }
  $x.Dispose(); $y.Dispose()
}
# Temps de processeur dépensé par des programmes pendant quelques secondes, en % d'un cœur, et mémoire privée
function Cout([string[]]$noms, [int]$secondes) {
  $lire = { param($n) $p = @(Get-Process -Name $n -ErrorAction SilentlyContinue); [pscustomobject]@{ t = ($p | ForEach-Object { $_.TotalProcessorTime.TotalSeconds } | Measure-Object -Sum).Sum; m = ($p | Measure-Object PrivateMemorySize64 -Sum).Sum; n = $p.Count } }
  $avant = @{}; foreach ($n in $noms) { $avant[$n] = & $lire $n }; $h = [Diagnostics.Stopwatch]::StartNew(); Start-Sleep $secondes; $d = $h.Elapsed.TotalSeconds
  foreach ($n in $noms) { $a = & $lire $n; [pscustomobject]@{ programme = $n; instances = $a.n; processeur = [math]::Round(100 * ($a.t - $avant[$n].t) / $d, 2); memoireMo = [math]::Round($a.m / 1MB, 1) } }
}
function Systeme {
  $o = Get-CimInstance Win32_OperatingSystem; $v = Get-ItemProperty 'HKLM:\SOFTWARE\Microsoft\Windows NT\CurrentVersion'
  Dire "$($o.Caption), version $($v.DisplayVersion), build $($v.CurrentBuild).$($v.UBR), $($o.OSArchitecture)"
  Dire "Processeur : $((Get-CimInstance Win32_Processor | Select-Object -First 1).Name), $($env:NUMBER_OF_PROCESSORS) cœurs ; mémoire : $([math]::Round($o.TotalVisibleMemorySize / 1MB, 1)) Go"
  Dire "Carte graphique : $((Get-CimInstance Win32_VideoController | ForEach-Object Name) -join ', ')"
  Dire "Bureau : $(@(Get-Process explorer -ErrorAction SilentlyContinue).Count) explorateur(s), écran $([System.Windows.Forms.Screen]::PrimaryScreen.Bounds.Size)"
}
function Tableau($lignes) { ($lignes | Format-Table -AutoSize | Out-String).Trim() -split "`r?`n" | ForEach-Object { Dire $_ } }

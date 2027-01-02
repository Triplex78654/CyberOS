# Les fenêtres de l'écran et la souris, pour les essais de l'interface
Add-Type @'
using System; using System.Text; using System.Collections.Generic; using System.Runtime.InteropServices;
public static class Bureau {
  delegate bool Rappel(IntPtr f, IntPtr p); public struct RECT { public int g, h, d, b; }
  [DllImport("user32.dll")] static extern bool EnumWindows(Rappel r, IntPtr l); [DllImport("user32.dll")] static extern bool EnumChildWindows(IntPtr p, Rappel r, IntPtr l);
  [DllImport("user32.dll", CharSet=CharSet.Unicode)] static extern int GetClassName(IntPtr f, StringBuilder s, int n); [DllImport("user32.dll", CharSet=CharSet.Unicode)] static extern int GetWindowText(IntPtr f, StringBuilder s, int n);
  [DllImport("user32.dll")] static extern bool IsWindowVisible(IntPtr f); [DllImport("user32.dll")] static extern bool IsIconic(IntPtr f); [DllImport("user32.dll")] static extern bool GetWindowRect(IntPtr f, out RECT r);
  [DllImport("user32.dll")] static extern bool SystemParametersInfo(int a, int b, out RECT r, int c); [DllImport("user32.dll")] static extern bool SetCursorPos(int x, int y); [DllImport("user32.dll")] static extern void mouse_event(uint f, int x, int y, uint d, UIntPtr e);
  [DllImport("user32.dll")] static extern IntPtr GetForegroundWindow(); [DllImport("user32.dll")] static extern IntPtr WindowFromPoint(POINT p); struct POINT { public int x, y; } [DllImport("dwmapi.dll")] static extern int DwmGetWindowAttribute(IntPtr f, int a, out int v, int n);
  static string Nom(IntPtr f) { var c = new StringBuilder(256); GetClassName(f, c, 256); return c.ToString(); }
  // Toutes les fenêtres d'une classe, même dans une autre : « visible gauche haut largeur hauteur titre »
  public static string[] Trouver(string classe) { var l = new List<string>(); Rappel voir = (f, p) => { if (Nom(f) == classe) { RECT r; GetWindowRect(f, out r); var t = new StringBuilder(256); GetWindowText(f, t, 256); int c = 0; DwmGetWindowAttribute(f, 14, out c, 4);
      l.Add((IsWindowVisible(f) && !IsIconic(f) && c == 0 ? 1 : 0) + " " + r.g + " " + r.h + " " + (r.d - r.g) + " " + (r.b - r.h) + " " + t); } return true; }; EnumWindows((f, p) => { voir(f, p); EnumChildWindows(f, voir, IntPtr.Zero); return true; }, IntPtr.Zero); return l.ToArray(); }
  public static int Visibles(string classe) { int n = 0; foreach (var s in Trouver(classe)) if (s[0] == '1') n++; return n; }
  public static string Place() { RECT r; SystemParametersInfo(0x30, 0, out r, 0); return r.g + " " + r.h + " " + (r.d - r.g) + " " + (r.b - r.h); }
  public static string Devant() { var f = GetForegroundWindow(); var t = new StringBuilder(256); GetWindowText(f, t, 256); return Nom(f) + " « " + t + " »"; }
  public static string Sous(int x, int y) { POINT p; p.x = x; p.y = y; return Nom(WindowFromPoint(p)); }
  public static void Aller(int x, int y) { SetCursorPos(x, y); mouse_event(1, 1, 0, 0, UIntPtr.Zero); mouse_event(1, -1, 0, 0, UIntPtr.Zero); }
  public static void Cliquer(int x, int y) { Aller(x, y); System.Threading.Thread.Sleep(450); mouse_event(2, 0, 0, 0, UIntPtr.Zero); System.Threading.Thread.Sleep(90); mouse_event(4, 0, 0, 0, UIntPtr.Zero); }
  public static void CliquerDroit(int x, int y) { Aller(x, y); System.Threading.Thread.Sleep(300); mouse_event(8, 0, 0, 0, UIntPtr.Zero); System.Threading.Thread.Sleep(60); mouse_event(16, 0, 0, 0, UIntPtr.Zero); }
  public static void Roulette(int x, int y, int crans) { Aller(x, y); System.Threading.Thread.Sleep(200); mouse_event(0x800, 0, 0, (uint)(crans * 120), UIntPtr.Zero); }
  // Objets graphiques (0) ou fenêtres et menus (1) qu'un programme garde : un nombre qui monte sans arrêt est une fuite
  [DllImport("user32.dll")] static extern uint GetGuiResources(IntPtr p, uint quoi); public static int Objets(IntPtr p, int quoi) { return (int)GetGuiResources(p, (uint)quoi); }
  public static void Glisser(int x, int y, int a, int b) { Aller(x, y); System.Threading.Thread.Sleep(300); mouse_event(2, 0, 0, 0, UIntPtr.Zero); for (int i = 1; i <= 12; i++) { System.Threading.Thread.Sleep(40); SetCursorPos(x + (a - x) * i / 12, y + (b - y) * i / 12); } System.Threading.Thread.Sleep(200); mouse_event(4, 0, 0, 0, UIntPtr.Zero); }
}
'@

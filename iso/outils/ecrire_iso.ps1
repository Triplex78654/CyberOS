# Écrit une ISO d'installation avec ce que Windows sait déjà faire (IMAPI), sans rien télécharger ni demander de droits.
#   Ecrire-Iso -Dossiers 'E:\', 'C:\ajouts\' -AmorceBios E:\boot\etfsboot.com -AmorceUefi E:\efi\microsoft\boot\efisys.bin -Sortie CyberOS.iso -Nom CYBEROS
if (-not ('CyberOS.Flux' -as [type])) { Add-Type -TypeDefinition @'
using System; using System.IO; using System.Runtime.InteropServices; using System.Runtime.InteropServices.ComTypes;
namespace CyberOS { public static class Flux {
  public static void Vers(object flux, string sortie, int bloc, int blocs, Action<int> avance) {
    var s = (IStream)flux; long total = (long)bloc * blocs, fait = 0; var b = new byte[4 << 20]; IntPtr n = Marshal.AllocHGlobal(8); int dernier = -1;
    try { using (var o = new FileStream(sortie, FileMode.Create, FileAccess.Write, FileShare.None, 1 << 20)) while (fait < total) {
      s.Read(b, (int)Math.Min(b.Length, total - fait), n); int lu = Marshal.ReadInt32(n); if (lu == 0) throw new IOException("ISO incomplète"); o.Write(b, 0, lu); fait += lu;
      int p = (int)(fait * 100 / total); if (p != dernier) { dernier = p; if (avance != null) avance(p); } } }
    finally { Marshal.FreeHGlobal(n); }
  }
} }
'@ }
function Ecrire-Iso([string[]]$Dossiers, [string]$AmorceBios, [string]$AmorceUefi, [string]$Sortie, [string]$Nom) {
  $fs = New-Object -ComObject IMAPI2FS.MsftFileSystemImage; $fs.FileSystemsToCreate = 4; $fs.UDFRevision = 0x102; $fs.FreeMediaBlocks = 0; $fs.VolumeName = $Nom
  $amorces = New-Object Collections.ArrayList
  foreach ($q in @(@($AmorceBios, 0), @($AmorceUefi, 0xEF))) {
    $st = New-Object -ComObject ADODB.Stream; $st.Open(); $st.Type = 1; $st.LoadFromFile($q[0])
    $o = New-Object -ComObject IMAPI2FS.BootOptions; $o.AssignBootImage($st); $o.PlatformId = $q[1]; $o.Emulation = 0; $o.Manufacturer = 'Microsoft'; [void]$amorces.Add($o.PSObject.BaseObject)
  }
  $fs.BootImageOptionsArray = $amorces.ToArray(); foreach ($d in $Dossiers) { $fs.Root.AddTree($d, $false) }
  $res = $fs.CreateResultImage(); [CyberOS.Flux]::Vers($res.ImageStream, $Sortie, $res.BlockSize, $res.TotalBlocks, [Action[int]] { param($p) Write-Progress -Activity "Écriture de $Nom" -Status "$p %" -PercentComplete $p })
}

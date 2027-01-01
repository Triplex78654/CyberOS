# Annonce à Windows un morceau inventé, comme le ferait un lecteur de musique. Aucun son. À lancer avec Windows PowerShell 5.1.
param([int]$Duree = 120, [string]$Journal = "$env:TEMP\jouer.txt")
$ErrorActionPreference = 'Stop'
try {
  [void][Windows.Media.Playback.MediaPlayer, Windows.Media, ContentType = WindowsRuntime]
  [void][Windows.Media.SystemMediaTransportControlsTimelineProperties, Windows.Media, ContentType = WindowsRuntime]
  $l = New-Object Windows.Media.Playback.MediaPlayer; $l.CommandManager.IsEnabled = $false; $c = $l.SystemMediaTransportControls
  $c.IsEnabled = $true; $c.IsPlayEnabled = $true; $c.IsPauseEnabled = $true; $c.IsNextEnabled = $true; $c.IsPreviousEnabled = $true
  $d = $c.DisplayUpdater; $d.Type = [Windows.Media.MediaPlaybackType]::Music; $d.MusicProperties.Title = 'Néon lent'; $d.MusicProperties.Artist = 'Atelier 204'; $d.Update()
  $c.PlaybackStatus = [Windows.Media.MediaPlaybackStatus]::Playing; Set-Content $Journal 'annoncé' -Encoding UTF8
  for ($i = 0; $i -lt $Duree; $i++) {
    $t = New-Object Windows.Media.SystemMediaTransportControlsTimelineProperties; $t.StartTime = [TimeSpan]::Zero; $t.MinSeekTime = [TimeSpan]::Zero; $t.EndTime = [TimeSpan]::FromSeconds(96); $t.MaxSeekTime = $t.EndTime
    $t.Position = [TimeSpan]::FromSeconds($i % 96); $c.UpdateTimelineProperties($t); Start-Sleep 1
  }
} catch { Set-Content $Journal "échec : $_" -Encoding UTF8; exit 1 }

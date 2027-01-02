# CYBEROS : enlève la barre et les gadgets. La barre de Windows et les icônes reviennent, les fonds animés restent.
$racine = Split-Path $PSScriptRoot; $exe = Join-Path $racine 'cyberos_fond.exe'; $f = Join-Path $racine 'reglages.txt'
Start-Process -FilePath $exe -ArgumentList '--arret' -WorkingDirectory $racine -Wait; Start-Sleep 3
$l = @(Get-Content $f -Encoding UTF8 | Where-Object { $_ -notmatch '^(barre|gadgets|sans_icones)\s*=' }); [IO.File]::WriteAllLines($f, [string[]]($l + 'barre = 0' + 'gadgets = 0' + 'sans_icones = 0'))
Start-Process -FilePath $exe -WorkingDirectory $racine; Write-Host 'La barre de Windows est revenue. Les fonds animés continuent.'; Start-Sleep 3

# Affiche le journal d'un essai sur sa page GitHub : résumé lisible, puis annotations (3 800 caractères au plus chacune).
param([string]$Sortie = 'resultats', [string]$Titre = 'Essai')
$f = Join-Path $Sortie 'journal_essai.txt'; if (-not (Test-Path $f)) { Write-Host "::warning title=$Titre::aucun journal"; return }
$lignes = @(Get-Content $f -Encoding utf8)
if ($env:GITHUB_STEP_SUMMARY) { Add-Content $env:GITHUB_STEP_SUMMARY -Encoding utf8 -Value (@("## $Titre", '', '```text') + $lignes + '```') }
$bouts = @(); $b = ''; foreach ($l in $lignes) { if ($b.Length + $l.Length -gt 3800) { $bouts += $b; $b = '' }; $b += "$l`n" }; $bouts += $b
$n = 0; foreach ($t in ($bouts | Select-Object -First 10)) { $n++; Write-Host "::notice title=$Titre ($n/$($bouts.Count))::$($t.TrimEnd() -replace '%', '%25' -replace "`r", '' -replace "`n", '%0A')" }

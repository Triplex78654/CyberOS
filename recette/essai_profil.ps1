# Fait lire le profil par le code de Win11Debloat, sans rien modifier. Exemple : pwsh essai_profil.ps1 -Debloat C:\Win11Debloat
param([Parameter(Mandatory)][string]$Debloat)   # dossier de Win11Debloat
$ErrorActionPreference='Stop'
$R=$Debloat
Get-ChildItem "$R/Scripts" -Recurse -Filter *.ps1 | Where-Object { Select-String -Path $_.FullName -Pattern 'function (Test-ConfigConsistency|Test-FeatureSupportedOnBuild|Add-Parameter|Import-JsonFile|Import-ConfigToParams|Get-ValidatedAppList)\b' -Quiet } | ForEach-Object { . $_.FullName }
$f=(Get-Content "$R/Config/Features.json" -Raw | ConvertFrom-Json).Features
foreach($build in 22631,26100,26200,26300){
  $script:Params=@{}; $script:ModernStandbySupported=$false; $script:Features=@{}; foreach($x in $f){$script:Features[$x.FeatureId]=$x}
  $w=@(); try { Import-ConfigToParams -ConfigPath './CYBEROS_profil_nettoyage.json' -CurrentBuild $build -ExpectedVersion '1.0' -WarningVariable w -WarningAction SilentlyContinue } catch { "ECHEC $build : $_"; continue }
  $apps=@($script:Params['Apps'] -split ',').Count
  "build $build : $($script:Params.Count) parametres, $apps applis, avertissements : $($w -join ' / ')"
}
"parametres finaux : " + (($script:Params.Keys | Where-Object {$_ -ne 'Apps'} | Sort-Object) -join ', ')
# contre-essai : un profil abime doit etre refuse
'{"Version":"1.0","Apps":["Microsoft.BingNews"' | Set-Content /tmp/casse.json
try { Import-ConfigToParams -ConfigPath '/tmp/casse.json' -CurrentBuild 26200 -WarningAction SilentlyContinue; 'profil abime : ACCEPTE (pas normal)' } catch { 'profil abime : refuse' }

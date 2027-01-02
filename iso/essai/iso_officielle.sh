#!/bin/bash
# Trouve et télécharge la version d'évaluation officielle de Windows 11 Entreprise en français, chez Microsoft.  iso_officielle.sh <sortie>
set -euo pipefail; sortie=$1; A='Mozilla/5.0 (Windows NT 10.0; Win64; x64; rv:140.0) Gecko/20100101 Firefox/140.0'
page=$(curl -fsSL --retry 4 -A "$A" https://www.microsoft.com/en-us/evalcenter/download-windows-11-enterprise | sed 's/&amp;/\&/g; s/&#38;/\&/g')
for l in $(grep -Eio "https://go\.microsoft\.com/fwlink(/p)?/\?[^\"'<>[:space:]]+" <<< "$page" | awk '!v[$0]++'); do
  u=$(curl -fsS -A "$A" -o /dev/null -w '%{redirect_url}' --head "$l" || true); case "${u,,}" in *arm64*|*a64fre*) continue;; *fr-fr*.iso*) lien=$u; break;; esac
done
echo "ISO officielle : ${lien:?introuvable}"; curl -fSL --retry 4 -C - -A "$A" -o "$sortie" "$lien" --no-progress-meter; ls -la "$sortie"; sha256sum "$sortie"

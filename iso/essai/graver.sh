#!/bin/bash
# Même contenu que fabriquer.ps1, écrit sous Linux pour les essais : l'ISO officielle telle quelle, plus nos ajouts.  graver.sh <iso officielle> <ajouts> <sortie>
set -euo pipefail; iso=$(realpath "$1"); ajouts=$(realpath "$2"); sortie=$(realpath -m "$3"); t=$(mktemp -d -p "$(dirname "$sortie")"); mkdir "$t"/{off,haut,travail,tout}
sudo mount -o loop,ro "$iso" "$t/off"; cp -a "$ajouts/." "$t/haut/"; sudo mount -t overlay overlay -o "lowerdir=$t/off,upperdir=$t/haut,workdir=$t/travail" "$t/tout"
e=$(cd "$t/tout" && find . -ipath './efi/microsoft/boot/efisys.bin' | head -1 | cut -c3-); b=$(cd "$t/tout" && find . -ipath './boot/etfsboot.com' | head -1 | cut -c3-); echo "amorçage : $b et $e"; ls "$t/tout"; ls -la "$t/tout/sources/"install.*
sudo genisoimage -quiet -o "$sortie" -b "$b" -no-emul-boot -c amorce.cat -iso-level 4 -J -l -D -N -joliet-long -relaxed-filenames -V CYBEROS -udf -boot-info-table -eltorito-alt-boot -eltorito-boot "$e" -no-emul-boot -allow-limited-size "$t/tout" 2> "$t/log" || { cat "$t/log"; exit 1; }
sudo umount "$t/tout" "$t/off"; sudo chown "$(id -u)" "$sortie"; ls -la "$sortie"

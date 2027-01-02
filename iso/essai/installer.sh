#!/bin/bash
# Installe l'ISO dans une machine virtuelle jetable (QEMU) et suit l'essai par le port série.  installer.sh <iso> <nom> [deuxième iso]
# svm et vmx coupés : sinon Windows essaie de lancer son propre hyperviseur dans la machine virtuelle, et le premier démarrage tourne parfois en boucle
set -u; iso=$1; nom=$2; d=$PWD/vm_$nom; mkdir -p "$d/tpm"; serie=$d/serie.txt; : > "$serie"
qemu-img create -q -f qcow2 "$d/disque.qcow2" 140G; cp /usr/share/OVMF/OVMF_VARS_4M.ms.fd "$d/vars.fd"
swtpm socket --tpmstate dir="$d/tpm" --ctrl type=unixio,path="$d/tpm/sock" --tpm2 --daemon
qemu-system-x86_64 -name "$nom" -machine q35,smm=on,accel=kvm -cpu host,svm=off,vmx=off,hv_relaxed,hv_vapic,hv_spinlocks=0x1fff,hv_vpindex,hv_runtime,hv_synic,hv_time,hv_stimer,hv_reset,hv_frequencies -smp 4,sockets=1,cores=4 -m 8192 \
  -global driver=cfi.pflash01,property=secure,value=on -drive if=pflash,format=raw,unit=0,readonly=on,file=/usr/share/OVMF/OVMF_CODE_4M.ms.fd -drive if=pflash,format=raw,unit=1,file="$d/vars.fd" \
  -chardev socket,id=tpm,path="$d/tpm/sock" -tpmdev emulator,id=tpm0,chardev=tpm -device tpm-tis,tpmdev=tpm0 \
  -drive id=c,if=none,format=qcow2,file="$d/disque.qcow2",cache=unsafe,discard=unmap -device nvme,drive=c,serial=CYBEROS,bootindex=1 \
  -drive id=cd,if=none,media=cdrom,readonly=on,file="$iso" -device ide-cd,drive=cd,bus=ide.0,bootindex=2 \
  ${3:+-drive id=cd2,if=none,media=cdrom,readonly=on,file="$3" -device ide-cd,drive=cd2,bus=ide.1} \
  -netdev user,id=n -device e1000e,netdev=n -vga std -display none -device qemu-xhci -device usb-tablet -rtc base=localtime \
  -serial file:"$serie" -monitor unix:"$d/moniteur",server,nowait -daemonize -pidfile "$d/pid" || exit 1
mon() { printf '%s\n' "$1" | socat - UNIX-CONNECT:"$d/moniteur" >/dev/null 2>&1; }
voir() { rm -f "$d/e.ppm"; mon "screendump $d/e.ppm"; sleep 1; [ -f "$d/e.ppm" ] && convert "$d/e.ppm" -resize 200% "$d/e.png" && tesseract "$d/e.png" - -l fra --psm 11 2>/dev/null | grep -E '[[:alnum:]]{3}' | tr '\n' '|' | cut -c1-500; echo; }
# où en est l'essai, lisible pendant qu'il tourne (état du commit sur GitHub)
etat() { [ -n "${GITHUB_SHA:-}" ] && [ -n "${GH_TOKEN:-}" ] && curl -fsS -m 20 -X POST -H "Authorization: Bearer $GH_TOKEN" "https://api.github.com/repos/$GITHUB_REPOSITORY/statuses/$GITHUB_SHA" -d "$(python3 -c 'import json,sys; print(json.dumps(dict(state=sys.argv[1],context="ISO "+sys.argv[2],description=sys.argv[3][:138])))' "$1" "$nom" "$2")" >/dev/null 2>&1 || true; }
# « appuyez sur une touche pour démarrer depuis le CD » : la barre d'espace, seulement dans les secondes qui suivent l'ouverture du CD.
# Plus tard, elle appuierait sur le bouton « fermer » de l'installation, qui attendrait alors une réponse pour toujours
for i in $(seq 1 90); do grep -aq 'starting Boot.*DVD-ROM' "$serie" && break; sleep 1; done; for i in $(seq 1 8); do mon 'sendkey spc'; sleep 1; done
vu=0; debut=$(date +%s); limite=${LIMITE:-130}
while kill -0 "$(cat "$d/pid")" 2>/dev/null; do
  sleep 10; n=$(wc -l < "$serie"); [ "$n" -gt "$vu" ] && { sed -n "$((vu+1)),${n}p" "$serie" | tr -d '\r'; vu=$n; }
  m=$(( ($(date +%s) - debut) / 60 )); s=$(( ($(date +%s) - debut) % 180 ))
  # le micrologiciel annonce chaque démarrage : vingt d'affilée sans une seule de nos lignes, c'est une boucle
  [ "$(grep -c 'starting Boot.*Windows Boot Manager' "$serie")" -gt 20 ] && ! grep -q '^===' "$serie" && { echo "BOUCLE DE DÉMARRAGE après $m min : $(voir)"; kill "$(cat "$d/pid")"; etat failure "boucle de démarrage"; exit 3; }
  signe=$(grep -c '^===' "$serie")   # le micrologiciel écrit aussi sur le port série : seules nos lignes comptent
  [ "$s" -lt 10 ] && { if [ "$signe" = 0 ]; then e=$(voir); echo "--- $m min, à l'écran : $e"; echo "    travail de la machine virtuelle : $(ps -o cputimes= -p "$(cat "$d/pid")" | tr -d ' ') s de processeur, disque $(du -m "$d/disque.qcow2" | cut -f1) Mo"; else e=$(tail -1 "$serie" | tr -d '\r'); fi; etat pending "$m min : $e"; }
  [ "$signe" = 0 ] && [ "$m" -ge 30 ] && { echo "AUCUN SIGNE DE WINDOWS APRÈS $m MIN : $(voir)"; kill "$(cat "$d/pid")"; etat failure "aucun signe de Windows après $m min"; exit 3; }
  [ "$m" -ge "$limite" ] && { echo "TROP LONG, arrêt après $m min : $(voir)"; break; }
done
kill "$(cat "$d/pid")" 2>/dev/null; du -h "$d/disque.qcow2" | cut -f1
if grep -q '^FIN' <(tr -d '\r' < "$serie"); then etat success "fini en $m min"; else etat failure "arrêté après $m min"; exit 1; fi

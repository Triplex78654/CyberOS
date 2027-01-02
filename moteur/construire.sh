#!/bin/sh
# Fabrique cyberos_fond.exe (Windows 10 et 11, 64 bits) avec le compilateur libre MinGW-w64
set -e; cd "$(dirname "$0")"
x86_64-w64-mingw32-windres -I src src/ressources.rc -O coff -o /tmp/ressources.o
x86_64-w64-mingw32-gcc -std=c11 -O2 -s -municode -mwindows -Wall -Wextra -flarge-source-files -ffunction-sections -Wl,--gc-sections -Wl,--dynamicbase,--nxcompat,--high-entropy-va -static-libgcc src/cyberos_fond.c /tmp/ressources.o -o cyberos_fond.exe -ld3d11 -ldxgi -lole32 -luuid -lwindowscodecs -lshell32 -luser32 -lgdi32 -lpsapi -ldwmapi -lshlwapi
x86_64-w64-mingw32-gcc -std=c11 -O2 -s -Wall -Wextra -static-libgcc outils/watts.c -o watts.exe
# le moteur ouvre cet outil depuis son menu
if [ -f ../animateur/index.html ]; then mkdir -p animateur; cp ../animateur/index.html animateur/; fi
ls -la cyberos_fond.exe

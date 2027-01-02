#!/bin/sh
# Fabrique cyberos_lanceur.exe (Windows 11, 64 bits) avec le compilateur libre MinGW-w64
set -e; cd "$(dirname "$0")"
x86_64-w64-mingw32-windres lanceur.rc -O coff -o /tmp/lanceur_res.o
x86_64-w64-mingw32-gcc -std=c11 -O2 -s -municode -mwindows -Wall -Wextra -Wno-misleading-indentation -ffunction-sections -Wl,--gc-sections -Wl,--dynamicbase,--nxcompat,--high-entropy-va -static-libgcc -o cyberos_lanceur.exe lanceur.c /tmp/lanceur_res.o -lole32 -luuid -lshell32 -lshlwapi -lgdi32 -lmsimg32 -ldwmapi -lpowrprof
ls -la cyberos_lanceur.exe

#!/bin/sh
# Fabrique cyberos_jeu.exe (Windows 10 et 11, 64 bits) avec le compilateur libre MinGW-w64
set -e; cd "$(dirname "$0")"
x86_64-w64-mingw32-gcc -std=c11 -O2 -s -municode -mwindows -Wall -Wextra -ffunction-sections -Wl,--gc-sections -Wl,--dynamicbase,--nxcompat,--high-entropy-va -static-libgcc -o cyberos_jeu.exe jeu.c -lpowrprof -lshlwapi -lntdll -ladvapi32 -lole32 -luuid -lshell32
ls -la cyberos_jeu.exe

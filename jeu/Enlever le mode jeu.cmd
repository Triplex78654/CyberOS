@echo off
rem Arrete le mode jeu, remet tout comme avant, puis efface ses programmes. Tes listes et ton journal restent.
setlocal
set "D=%LOCALAPPDATA%\CyberOS\programmes"
if exist "%D%\cyberos_jeu.exe" "%D%\cyberos_jeu.exe" --arret
reg delete "HKCU\Software\Microsoft\Windows\CurrentVersion\Run" /v "CyberOS mode jeu" /f >nul 2>nul
set N=0
:efface
del /q "%D%\cyberos_*.exe" 2>nul
if not exist "%D%\cyberos_*.exe" goto efface_ok
set /a N+=1
if %N% geq 10 goto efface_ok
ping -n 2 127.0.0.1 >nul
goto efface
:efface_ok
rmdir "%D%" 2>nul
echo Le mode jeu est enleve.
if not "%1"=="silence" pause

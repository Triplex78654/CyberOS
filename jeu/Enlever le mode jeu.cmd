@echo off
rem Arrete le mode jeu, remet tout comme avant, puis efface ses programmes. Tes listes et ton journal restent.
setlocal
set "D=%LOCALAPPDATA%\CyberOS\programmes"
if exist "%D%\cyberos_jeu.exe" "%D%\cyberos_jeu.exe" --arret
reg delete "HKCU\Software\Microsoft\Windows\CurrentVersion\Run" /v "CyberOS mode jeu" /f >nul 2>nul
del /q "%D%\cyberos_jeu.exe" "%D%\cyberos_lanceur.exe" 2>nul
rmdir "%D%" 2>nul
echo Le mode jeu est enleve.
if not "%1"=="silence" pause

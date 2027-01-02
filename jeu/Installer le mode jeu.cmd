@echo off
rem Met le mode jeu et la recherche de CyberOS sur ce Windows, pour ton compte seulement. Aucun droit d'administrateur, rien dans Windows ni dans les jeux.
setlocal
set "D=%LOCALAPPDATA%\CyberOS\programmes"
if exist "%D%\cyberos_jeu.exe" "%D%\cyberos_jeu.exe" --arret
mkdir "%D%" 2>nul
copy /y "%~dp0cyberos_jeu.exe" "%D%\" >nul || goto rate
if exist "%~dp0cyberos_lanceur.exe" copy /y "%~dp0cyberos_lanceur.exe" "%D%\" >nul
if not exist "%LOCALAPPDATA%\CyberOS\jeu.txt" if exist "%~dp0jeu.txt" copy "%~dp0jeu.txt" "%LOCALAPPDATA%\CyberOS\jeu.txt" >nul
reg add "HKCU\Software\Microsoft\Windows\CurrentVersion\Run" /v "CyberOS mode jeu" /t REG_SZ /d "\"%D%\cyberos_jeu.exe\"" /f >nul || goto rate
start "" "%D%\cyberos_jeu.exe"
echo Le mode jeu est en place. Il se lance avec ta session.
echo Ses listes : %LOCALAPPDATA%\CyberOS\jeu.txt    La recherche : Alt + Espace
echo Pour l'enlever : double-clic sur "Enlever le mode jeu.cmd"
goto fin
:rate
echo Rien n'a pu etre installe.
:fin
if not "%1"=="silence" pause

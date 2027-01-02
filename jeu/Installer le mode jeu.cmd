@echo off
rem Met le mode jeu et la recherche de CyberOS sur ce Windows, pour ton compte seulement. Aucun droit d'administrateur, rien dans Windows ni dans les jeux.
setlocal
set "D=%LOCALAPPDATA%\CyberOS\programmes"
if exist "%D%\cyberos_jeu.exe" "%D%\cyberos_jeu.exe" --arret
mkdir "%D%" 2>nul
rem L'ancien programme peut rester verrouille un instant apres son arret : dix essais, une seconde entre deux
set N=0
:copie
copy /y "%~dp0cyberos_*.exe" "%D%\" >nul 2>nul && goto copiee
set /a N+=1
if %N% geq 10 goto rate
ping -n 2 127.0.0.1 >nul
goto copie
:copiee
if not exist "%LOCALAPPDATA%\CyberOS\jeu.txt" if exist "%~dp0jeu.txt" copy "%~dp0jeu.txt" "%LOCALAPPDATA%\CyberOS\jeu.txt" >nul
rem Enleve la marque "venu du web" de ces deux copies, sinon Windows demanderait une confirmation a chaque session
powershell.exe -NoProfile -Command "Get-ChildItem -LiteralPath $env:D -Filter cyberos_*.exe | Unblock-File" >nul 2>nul
reg add "HKCU\Software\Microsoft\Windows\CurrentVersion\Run" /v "CyberOS mode jeu" /t REG_SZ /d "\"%D%\cyberos_jeu.exe\"" /f >nul || goto rate
start "" "%D%\cyberos_jeu.exe"
ping -n 3 127.0.0.1 >nul
tasklist /fi "imagename eq cyberos_jeu.exe" 2>nul | find /i "cyberos_jeu" >nul || goto bloque
echo Le mode jeu est en place. Il se lance avec ta session.
echo Ses listes : %LOCALAPPDATA%\CyberOS\jeu.txt    La recherche : Alt + Espace
echo Pour l'enlever : double-clic sur "Enlever le mode jeu.cmd"
goto fin
:bloque
reg delete "HKCU\Software\Microsoft\Windows\CurrentVersion\Run" /v "CyberOS mode jeu" /f >nul 2>nul
echo Windows a bloque le mode jeu : ce programme n'est pas signe. Rien ne se lancera tout seul.
echo A regarder : Securite Windows, Controle des applications et du navigateur.
goto fin
:rate
echo Rien n'a pu etre installe.
:fin
if not "%1"=="silence" pause

@echo off
rem Derniere etape de l'installation : programme l'essai a chaque ouverture de session, puis redemarre
schtasks /create /tn "CYBEROS essai" /tr "powershell.exe -NoProfile -ExecutionPolicy Bypass -WindowStyle Hidden -File C:\OEM\etapes.ps1" /sc onlogon /rl highest /f
shutdown /r /t 20

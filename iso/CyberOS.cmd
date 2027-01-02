@echo off
rem Ouvre le menu de CyberOS. Windows demande les droits d'administrateur : ils servent au choix de demarrage et aux mesures.
powershell.exe -NoProfile -ExecutionPolicy Bypass -File "%~dp0guide.ps1"

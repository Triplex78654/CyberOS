@echo off
rem Windows demande les droits d'administrateur : sans eux, il ne montre pas ses notes sur les images.
powershell.exe -NoProfile -ExecutionPolicy Bypass -File "%~dp0menu.ps1"

@echo off
powershell.exe -NoProfile -ExecutionPolicy Bypass -File "%~dp0convert-netpbm-to-png.ps1" %*

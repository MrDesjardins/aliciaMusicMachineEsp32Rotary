@echo off
rem Double-click this file to compile + upload to COM4.
powershell -NoProfile -ExecutionPolicy Bypass -File "%~dp0upload.ps1" %*
pause

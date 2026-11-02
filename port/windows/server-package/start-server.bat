@echo off
rem Starts the dedicated server with its folder "data" next to this file (README-SERVER.md).
cd /d "%~dp0"
halo-server.exe -path data
if errorlevel 1 pause

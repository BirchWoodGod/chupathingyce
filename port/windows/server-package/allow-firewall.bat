@echo off
rem Lets Windows' firewall take the server's UDP port (2302, sv_port). Run as administrator.
set PORT=%1
if "%PORT%"=="" set PORT=2302
netsh advfirewall firewall add rule name="Halo CE Vita server %PORT%" dir=in action=allow protocol=UDP localport=%PORT% program="%~dp0halo-server.exe"
pause

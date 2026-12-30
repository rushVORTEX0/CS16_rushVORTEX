@echo off
cd /d "%~dp0"
xash3d.exe -dedicated -game cstrike -port 27015 +maxplayers 16 +map de_dust2 +sv_lan 1 +hostname "CS 1.6 Xash3D LAN"
echo.
echo Cikis kodu: %ERRORLEVEL%
pause

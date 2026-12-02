@echo off
rem Mega Man Legends PC port: your first look on Windows (docs/pc-windows.md, "Your first look on Windows").
rem Double-click this file in the folder tools/pc/win/win_window.py prepared (it holds bin\, disks\ and this file).
rem The launcher opens first; press Start there. The game's messages go to first_look.log beside this file.
cd /d "%~dp0"
if not exist home mkdir home
rem the player settings stay in this folder (home\.config\mml-pc\config.ini) until the Windows paths task lands
set HOME=%~dp0home
rem memory cards are off: the Windows card host is not on master yet (docs/pc-windows.md, dependency 17)
echo Mega Man Legends is starting; this window closes when the game ends.
bin\pc_game.exe --launcher --no-card1 --no-card2 --chd disks\MEGAMAN_LEGENDS.chd 2> first_look.log
echo pc_game exit code %ERRORLEVEL% >> first_look.log

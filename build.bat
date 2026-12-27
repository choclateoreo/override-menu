@echo off
rem Builds build\share\Override.asi and build\test.exe, plus build\Override.asi when there is an extra page of your own
setlocal
call "C:\Program Files (x86)\Microsoft Visual Studio\18\BuildTools\VC\Auxiliary\Build\vcvars64.bat" >nul 2>nul || exit /b 1
cd /d "%~dp0"
for %%d in (obj sobj) do if not exist build\%%d mkdir build\%%d
if not exist build\tobj mkdir build\tobj
cl /nologo /std:c++20 /utf-8 /W4 /EHsc /O1 /MT /DOVERRIDE_TEST /Fobuild\tobj\ test\updater_game.cpp src\platform.cpp /Fe:build\updater_game.exe /link user32.lib || exit /b 1
lib /nologo /machine:x64 /def:src\hook.def /out:build\hook.lib >nul || exit /b 1
set M=src\main.cpp src\menu.cpp src\player.cpp src\body.cpp src\cars.cpp src\garage.cpp src\guns.cpp src\people.cpp src\teleport.cpp src\world.cpp src\build.cpp src\chaos.cpp src\crash.cpp src\life.cpp src\fires.cpp src\keys.cpp src\six.cpp src\breakin.cpp src\stores.cpp src\mods.cpp src\mod_jobs.cpp src\mod_races.cpp src\mod_heists.cpp src\mod_cops.cpp src\mod_empire.cpp src\mod_games.cpp src\mod_powers.cpp src\mod_stunts.cpp src\mod_gadgets.cpp src\mod_storms.cpp src\mod_camera.cpp src\mod_social.cpp src\mod_wildlife.cpp src\mod_streetlife.cpp src\mod_partner.cpp src\mod_daily.cpp src\mod_moves.cpp src\mod_hud.cpp src\mod_chatter.cpp src\mod_police.cpp src\mod_beach.cpp src\mod_phone.cpp src\mod_driving.cpp src\mod_night.cpp src\mod_services.cpp src\mod_looks.cpp src\mod_alive.cpp src\mod_story.cpp src\mod_loot.cpp
set P=
if exist private\extra.cpp set P=private\extra.cpp
set F=/nologo /std:c++20 /utf-8 /W4 /MP
if exist build\test.log del build\test.log
start /b "" cmd /c "cl %F% /EHsc /O1 /MD /DOVERRIDE_TEST /Itest\mods /Fobuild\tobj\ test\fake_game.cpp %M% %P% /Fe:build\test.exe > build\test.log 2>&1 & echo done>> build\test.log"
if not exist build\share mkdir build\share
set C=%M% src\platform.cpp
cl %F% /EHsc /O2 /MT /LD %C% /Fobuild\sobj\ /Fe:build\share\Override.asi /link build\hook.lib user32.lib || exit /b 1
if not defined P goto wait
cl %F% /EHsc /O2 /MT /LD %C% %P% /Fobuild\obj\ /Fe:build\Override.asi /link build\hook.lib user32.lib || exit /b 1
:wait
findstr /x done build\test.log >nul 2>nul || (ping -n 2 127.0.0.1 >nul & goto wait)
type build\test.log

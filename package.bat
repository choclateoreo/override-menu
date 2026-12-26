@echo off
rem Makes dist\OVERRIDE - DOUBLE CLICK ME.exe. Run build.bat first. private\package.bat, if you have one, runs after it.
setlocal
cd /d "%~dp0"
if not exist dist mkdir dist
set CSC="%SystemRoot%\Microsoft.NET\Framework64\v4.0.30319\csc.exe" /nologo /optimize /target:winexe /platform:x64 /win32manifest:switch\app.manifest /r:Microsoft.CSharp.dll /res:build\hook\ScriptHookV.dll,ScriptHookV.dll /res:build\hook\dinput8.dll,dinput8.dll /res:vendor\shv-ce\enhanced\game-root\NativeTranslation_CE_enhanced-1.0.1158.16.shce.bin,NativeTranslation_CE_enhanced-1.0.1158.16.shce.bin /res:switch\licenses.txt,licenses.txt
%CSC% /res:build\share\Override.asi,Override.asi /res:switch\update.txt,update.txt "/out:dist\OVERRIDE - DOUBLE CLICK ME.exe" switch\Switch.cs || exit /b 1
if exist private\package.bat call private\package.bat

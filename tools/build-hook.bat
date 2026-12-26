@echo off
rem Compiles ScriptHookV-CE from the source in vendor, with the same flags as its CMakeLists.txt.
setlocal
call "C:\Program Files (x86)\Microsoft Visual Studio\18\BuildTools\VC\Auxiliary\Build\vcvars64.bat" >nul || exit /b 1
set S=%~dp0..\vendor\shv-ce\source
set O=%~dp0..\build\hook
if not exist "%O%\obj" mkdir "%O%\obj"
set F=/nologo /std:c++20 /EHsc /MT /O2 /GL /W4 /permissive- /sdl /guard:cf /Zc:__cplusplus /MP /DNDEBUG /DUNICODE /D_UNICODE /DWIN32_LEAN_AND_MEAN /DNOMINMAX /D_CRT_SECURE_NO_WARNINGS /DSCRIPTHOOKV_CE_INDEPENDENT_SHCE /DSCRIPTHOOKV_CE_RC5 /I"%S%\include" /I"%S%\src"
set L=/link /LTCG /DLL /guard:cf /DYNAMICBASE /NXCOMPAT /SUBSYSTEM:WINDOWS version.lib psapi.lib bcrypt.lib user32.lib ole32.lib
cd /d "%S%\src"
if "%1"=="loader" goto loader
cl %F% /FI"%S%\src\ProductionBuild.h" /DSCRIPTHOOKV_CE_BUILD /DSCRIPTHOOKV_CE_RUNTIME_DLL /DSCRIPTHOOKV_CE_PRODUCTION_GRAPHICS /DSCRIPTHOOKV_CE_GRAPHICS_DEVELOPMENT /DSCRIPTHOOKV_CE_GRAPHICS_ACTIVATION /DSCRIPTHOOKV_CE_PRODUCTION_ENTITY_POOLS /Fo"%O%\obj\\" Core\Core.cpp Compatibility\ScriptHookVAbi.cpp Engine\PatternScanner.cpp Engine\BuildFingerprint.cpp Engine\StartupSignatureAudit.cpp Engine\GameBuildContextWin.cpp Engine\GameBuildResolver.cpp Runtime\PluginManager.cpp Runtime\BuildBackend.cpp Runtime\Backends\Legacy3889Backend.cpp Runtime\Backends\Enhanced1158Backend.cpp Runtime\ScriptScheduler.cpp Runtime\SchedulerHook.cpp Runtime\DispatchBootstrap.cpp Runtime\SchedulerHook3889.cpp Runtime\NativeRuntime.cpp Runtime\ShceRuntimeResolver.cpp Runtime\NativeTranslation.cpp Runtime\Enhanced1158NativeResolver.cpp Runtime\EnhancedEntityPools.cpp Runtime\ScriptThreadContext3889.cpp Runtime\Registration3889.cpp Runtime\Registration3889Win.cpp Runtime\GlobalRuntime.cpp Runtime\GamePools.cpp Runtime\EntityPoolRuntime.cpp Loader\AsiLoader.cpp Diagnostics\Logger.cpp Graphics\ProcessTermination.cpp Graphics\GraphicsRuntime.cpp Graphics\D3D12Renderer.cpp Graphics\EnhancedGraphics.cpp Graphics\Compositor.cpp Graphics\PresentAdapter.cpp Graphics\PresentBoundaryBridge.cpp Graphics\PresentBoundaryTransaction.cpp Graphics\SwapChainHook.cpp Graphics\DxgiAbi.cpp Graphics\DevelopmentGraphics.cpp Graphics\GraphicsExports.cpp Graphics\CreationCapture.cpp Graphics\PresentCapture.cpp Graphics\DxgiPresentTarget.cpp Graphics\GraphicsActivation3889.cpp %L% d3d11.lib d3d12.lib dxgi.lib windowscodecs.lib d3dcompiler.lib /DEF:Compatibility\ScriptHookV.def /OUT:"%O%\ScriptHookV.dll" /IMPLIB:"%O%\ScriptHookV.lib" || exit /b 1
:loader
cl %F% /Fo"%O%\obj\\" /I"%S%\src\Loader" "%~dp0..\loader\DInput8Proxy.cpp" %L% dxguid.lib /DEF:Loader\dinput8.def /OUT:"%O%\dinput8.dll" /IMPLIB:"%O%\dinput8.lib" || exit /b 1

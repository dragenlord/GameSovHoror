@echo off
setlocal
set "UE=D:\UE_5.9\Engine"
set "PROJECT=%~dp0SovCemping.uproject"
if not exist "%UE%\Build\BatchFiles\Build.bat" goto fail
call "%UE%\Build\BatchFiles\Build.bat" SovCempingEditor Win64 Development -Project="%PROJECT%" -WaitMutex -MaxParallelActions=2 -NoHotReloadFromIDE
if errorlevel 1 goto fail
start "" "%UE%\Binaries\Win64\UnrealEditor.exe" "%PROJECT%" -game -windowed -ResX=1280 -ResY=720 -NoSplash
exit /b 0
:fail
echo Close Unreal Editor and try again. Check the UE 5.9 path and build log above.
pause
exit /b 1